#include "config/database.h"
#include <chrono>
#include <cstring>

namespace rota {

// ------------------------------------------------------------------ Row
const std::optional<std::string>& Row::at(const std::string& col) const {
    auto it = cols_.find(col);
    if (it == cols_.end()) throw std::logic_error("Coluna inexistente no resultado: " + col);
    return it->second;
}
bool Row::isNull(const std::string& col) const { return !at(col).has_value(); }
std::string Row::str(const std::string& col) const { return at(col).value_or(""); }
std::optional<std::string> Row::opt(const std::string& col) const { return at(col); }
long long Row::i64(const std::string& col) const { return std::stoll(at(col).value_or("0")); }
double Row::dbl(const std::string& col) const { return std::stod(at(col).value_or("0")); }

// ------------------------------------------------------------ Connection
Connection::~Connection() {
    if (!h_ || !owner_) return;
    if (inTx_) mysql_rollback(h_);
    owner_->release(h_);
}

void Connection::begin() {
    if (mysql_query(h_, "START TRANSACTION")) throw DbError(mysql_errno(h_), mysql_error(h_));
    inTx_ = true;
}
void Connection::commit() {
    if (mysql_commit(h_)) throw DbError(mysql_errno(h_), mysql_error(h_));
    inTx_ = false;
}
void Connection::rollback() {
    mysql_rollback(h_);
    inTx_ = false;
}

namespace {
struct StmtGuard {
    MYSQL_STMT* s;
    explicit StmtGuard(MYSQL* h) : s(mysql_stmt_init(h)) {}
    ~StmtGuard() { if (s) mysql_stmt_close(s); }
};
} // namespace

ResultSet Connection::query(const std::string& sql, const std::vector<Param>& params) {
    StmtGuard g(h_);
    if (!g.s) throw DbError(mysql_errno(h_), "mysql_stmt_init falhou");
    if (mysql_stmt_prepare(g.s, sql.c_str(), static_cast<unsigned long>(sql.size())))
        throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));

    const std::size_t n = mysql_stmt_param_count(g.s);
    if (n != params.size()) throw std::logic_error("Quantidade de parametros diferente dos '?' da consulta.");

    // IMPORTANTE: binds/lens precisam viver ate o fim de mysql_stmt_execute (a biblioteca guarda ponteiros para eles).
    std::vector<MYSQL_BIND> binds(n);
    std::vector<unsigned long> lens(n, 0);
    if (n > 0) {
        std::memset(binds.data(), 0, sizeof(MYSQL_BIND) * n);
        for (std::size_t i = 0; i < n; ++i) {
            const Param& p = params[i];
            switch (p.kind) {
            case Param::Kind::Null:
                binds[i].buffer_type = MYSQL_TYPE_NULL;
                break;
            case Param::Kind::Int:
                binds[i].buffer_type = MYSQL_TYPE_LONGLONG;
                binds[i].buffer = const_cast<long long*>(&p.i);
                break;
            case Param::Kind::Text:
                lens[i] = static_cast<unsigned long>(p.s.size());
                binds[i].buffer_type = MYSQL_TYPE_STRING;
                binds[i].buffer = const_cast<char*>(p.s.data());
                binds[i].buffer_length = lens[i];
                binds[i].length = &lens[i];
                break;
            }
        }
        if (mysql_stmt_bind_param(g.s, binds.data())) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));
    }

    if (mysql_stmt_execute(g.s)) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));

    ResultSet rs;
    MYSQL_RES* meta = mysql_stmt_result_metadata(g.s);
    if (!meta) {
        rs.insertId = mysql_stmt_insert_id(g.s);
        rs.affectedRows = mysql_stmt_affected_rows(g.s);
        return rs;
    }

    struct MetaGuard { MYSQL_RES* m; ~MetaGuard() { mysql_free_result(m); } } mg{meta};
    const unsigned cols = mysql_num_fields(meta);
    MYSQL_FIELD* fields = mysql_fetch_fields(meta);

    std::vector<MYSQL_BIND> out(cols);
    std::memset(out.data(), 0, sizeof(MYSQL_BIND) * cols);
    std::vector<unsigned long> lengths(cols, 0);
    std::unique_ptr<bool[]> isNull(new bool[cols]());
    std::unique_ptr<bool[]> errors(new bool[cols]());
    for (unsigned i = 0; i < cols; ++i) {
        out[i].buffer_type = MYSQL_TYPE_STRING;   // tudo vem como texto; os repositorios convertem
        out[i].length = &lengths[i];
        out[i].is_null = &isNull[i];
        out[i].error = &errors[i];
    }
    if (mysql_stmt_bind_result(g.s, out.data())) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));
    if (mysql_stmt_store_result(g.s)) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));

    while (true) {
        int rc = mysql_stmt_fetch(g.s);
        if (rc == MYSQL_NO_DATA) break;
        if (rc == 1) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));   // MYSQL_DATA_TRUNCATED e esperado

        Row row;
        for (unsigned i = 0; i < cols; ++i) {
            if (isNull[i]) { row.set(fields[i].name, std::nullopt); continue; }
            std::string value(lengths[i], '\0');
            if (lengths[i] > 0) {
                MYSQL_BIND b;
                std::memset(&b, 0, sizeof(b));
                unsigned long l = 0;
                b.buffer_type = MYSQL_TYPE_STRING;
                b.buffer = value.data();
                b.buffer_length = lengths[i];
                b.length = &l;
                if (mysql_stmt_fetch_column(g.s, &b, i, 0)) throw DbError(mysql_stmt_errno(g.s), mysql_stmt_error(g.s));
            }
            row.set(fields[i].name, std::move(value));
        }
        rs.rows.push_back(std::move(row));
    }
    return rs;
}

// -------------------------------------------------------------- Database
Database::Database(AppConfig cfg) : cfg_(std::move(cfg)) {
    if (mysql_library_init(0, nullptr, nullptr)) throw std::runtime_error("Falha ao inicializar a biblioteca MySQL.");
}

Database::~Database() {
    for (MYSQL* h : idle_) mysql_close(h);
    mysql_library_end();
}

MYSQL* Database::connectNew() {
    MYSQL* h = mysql_init(nullptr);
    if (!h) throw DbError(0, "mysql_init falhou");
    mysql_options(h, MYSQL_SET_CHARSET_NAME, "utf8mb4");
    unsigned timeout = 5;
    mysql_options(h, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    if (!mysql_real_connect(h, cfg_.dbHost.c_str(), cfg_.dbUser.c_str(), cfg_.dbPassword.c_str(), cfg_.dbName.c_str(),
                            cfg_.dbPort, nullptr, 0)) {
        DbError err(mysql_errno(h), mysql_error(h));
        mysql_close(h);
        throw err;
    }
    // Datas sempre em UTC, independente do fuso do servidor MySQL.
    if (mysql_query(h, "SET time_zone = '+00:00'")) {
        DbError err(mysql_errno(h), mysql_error(h));
        mysql_close(h);
        throw err;
    }
    return h;
}

Connection Database::acquire() {
    std::unique_lock<std::mutex> lock(mu_);
    if (!cv_.wait_for(lock, std::chrono::seconds(5), [&] { return !idle_.empty() || created_ < cfg_.dbPoolSize; }))
        throw DbError(0, "Tempo esgotado aguardando uma conexao livre com o banco.");

    MYSQL* h = nullptr;
    if (!idle_.empty()) {
        h = idle_.back();
        idle_.pop_back();
        lock.unlock();
        if (mysql_ping(h) != 0) {                 // conexao caiu (ex.: wait_timeout) -> recria
            mysql_close(h);
            try { h = connectNew(); } catch (...) { std::lock_guard<std::mutex> l(mu_); --created_; cv_.notify_one(); throw; }
        }
    } else {
        ++created_;
        lock.unlock();
        try { h = connectNew(); } catch (...) { std::lock_guard<std::mutex> l(mu_); --created_; cv_.notify_one(); throw; }
    }
    return Connection(this, h);
}

void Database::release(MYSQL* h) {
    {
        std::lock_guard<std::mutex> lock(mu_);
        idle_.push_back(h);
    }
    cv_.notify_one();
}

void Database::ping() {
    Connection c = acquire();
    c.query("SELECT 1 AS ok");
}
} // namespace rota
