// Acesso ao MySQL: pool de conexoes + consultas SEMPRE parametrizadas (prepared statements).
#pragma once
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>
#endif
#include <mysql.h>

#include "utils/Env.h"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace rota {

class DbError : public std::runtime_error {
public:
    DbError(unsigned code, const std::string& msg) : std::runtime_error(msg), code_(code) {}
    unsigned code() const { return code_; }
    bool isDuplicate() const { return code_ == 1062; }        // ER_DUP_ENTRY
    bool isForeignKeyViolation() const { return code_ == 1452 || code_ == 1451; }
private:
    unsigned code_;
};

// Parametro de consulta: NULL, inteiro ou texto.
struct Param {
    enum class Kind { Null, Int, Text };
    Kind kind = Kind::Null;
    long long i = 0;
    std::string s;

    Param(std::nullptr_t) {}
    Param(const std::string& v) : kind(Kind::Text), s(v) {}
    Param(const char* v) : kind(Kind::Text), s(v) {}
    Param(const std::optional<std::string>& v) { if (v) { kind = Kind::Text; s = *v; } }
    template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    Param(T v) : kind(Kind::Int), i(static_cast<long long>(v)) {}
};

class Row {
public:
    void set(const std::string& col, std::optional<std::string> v) { cols_[col] = std::move(v); }
    bool isNull(const std::string& col) const;
    std::string str(const std::string& col) const;               // NULL -> ""
    std::optional<std::string> opt(const std::string& col) const;
    long long i64(const std::string& col) const;
    int i32(const std::string& col) const { return static_cast<int>(i64(col)); }
    double dbl(const std::string& col) const;
private:
    const std::optional<std::string>& at(const std::string& col) const;
    std::unordered_map<std::string, std::optional<std::string>> cols_;
};

struct ResultSet {
    std::vector<Row> rows;
    unsigned long long insertId = 0;
    unsigned long long affectedRows = 0;
};

class Database;

// Conexao emprestada do pool (RAII). Se uma transacao ficar aberta, sofre rollback ao destruir.
class Connection {
public:
    Connection(Database* owner, MYSQL* handle) : owner_(owner), h_(handle) {}
    Connection(Connection&& o) noexcept : owner_(o.owner_), h_(o.h_), inTx_(o.inTx_) { o.owner_ = nullptr; o.h_ = nullptr; }
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    ~Connection();

    ResultSet query(const std::string& sql, const std::vector<Param>& params = {});
    void begin();
    void commit();
    void rollback();

private:
    Database* owner_;
    MYSQL* h_;
    bool inTx_ = false;
};

class Database {
public:
    explicit Database(AppConfig cfg);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    Connection acquire();            // bloqueia ate 5 s esperando uma conexao livre
    void ping();                     // valida a conexao (usado na inicializacao)

private:
    friend class Connection;
    MYSQL* connectNew();
    void release(MYSQL* h);

    AppConfig cfg_;
    std::mutex mu_;
    std::condition_variable cv_;
    std::vector<MYSQL*> idle_;
    int created_ = 0;
};
} // namespace rota
