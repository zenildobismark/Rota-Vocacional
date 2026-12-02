#include "repositories/UserRepository.h"
#include "utils/HttpError.h"

namespace rota {
namespace {
const char* kUserColumns =
    "id, name, email, password_hash, DATE_FORMAT(birth_date, '%Y-%m-%d') AS birth_date, city, education_level, created_at";

User mapUser(const Row& r) {
    User u;
    u.id = r.i64("id");
    u.name = r.str("name");
    u.email = r.str("email");
    u.passwordHash = r.str("password_hash");
    u.birthDate = r.opt("birth_date");
    u.city = r.opt("city");
    u.educationLevel = r.opt("education_level");
    u.createdAt = r.str("created_at");
    return u;
}
} // namespace

std::optional<User> UserRepository::findById(Connection& c, long long id) const {
    auto rs = c.query(std::string("SELECT ") + kUserColumns + " FROM users WHERE id = ?", {id});
    if (rs.rows.empty()) return std::nullopt;
    return mapUser(rs.rows[0]);
}

std::optional<User> UserRepository::findByEmail(Connection& c, const std::string& email) const {
    auto rs = c.query(std::string("SELECT ") + kUserColumns + " FROM users WHERE email = ?", {email});
    if (rs.rows.empty()) return std::nullopt;
    return mapUser(rs.rows[0]);
}

long long UserRepository::create(Connection& c, const std::string& name, const std::string& email,
                                 const std::string& passwordHash) const {
    try {
        auto rs = c.query("INSERT INTO users (name, email, password_hash) VALUES (?, ?, ?)", {name, email, passwordHash});
        return static_cast<long long>(rs.insertId);
    } catch (const DbError& e) {
        if (e.isDuplicate()) throw HttpError::conflict("Este e-mail já está cadastrado.", "EMAIL_ALREADY_EXISTS");
        throw;
    }
}

void UserRepository::updateProfile(Connection& c, long long id, const std::string& name, const std::optional<std::string>& birthDate,
                                   const std::optional<std::string>& city, const std::optional<std::string>& educationLevel) const {
    c.query("UPDATE users SET name = ?, birth_date = ?, city = ?, education_level = ? WHERE id = ?",
            {name, birthDate, city, educationLevel, id});
}

void UserRepository::updatePassword(Connection& c, long long id, const std::string& passwordHash) const {
    c.query("UPDATE users SET password_hash = ? WHERE id = ?", {passwordHash, id});
}

void UserRepository::createPasswordReset(Connection& c, long long userId, const std::string& tokenHash, int validMinutes) const {
    // Invalida pedidos anteriores ainda pendentes do mesmo usuario.
    c.query("UPDATE password_resets SET used_at = UTC_TIMESTAMP() WHERE user_id = ? AND used_at IS NULL", {userId});
    c.query("INSERT INTO password_resets (user_id, token_hash, expires_at) VALUES (?, ?, DATE_ADD(UTC_TIMESTAMP(), INTERVAL ? MINUTE))",
            {userId, tokenHash, validMinutes});
}

std::optional<long long> UserRepository::consumePasswordReset(Connection& c, const std::string& tokenHash) const {
    c.begin();
    auto rs = c.query("SELECT id, user_id FROM password_resets WHERE token_hash = ? AND used_at IS NULL "
                      "AND expires_at > UTC_TIMESTAMP() FOR UPDATE", {tokenHash});
    if (rs.rows.empty()) { c.rollback(); return std::nullopt; }
    long long id = rs.rows[0].i64("id"), userId = rs.rows[0].i64("user_id");
    c.query("UPDATE password_resets SET used_at = UTC_TIMESTAMP() WHERE id = ?", {id});
    c.commit();
    return userId;
}

void UserRepository::revokeToken(Connection& c, const std::string& jti, long long expiresAtUnix) const {
    c.query("INSERT IGNORE INTO revoked_tokens (jti, expires_at) VALUES (?, FROM_UNIXTIME(?))", {jti, expiresAtUnix});
}

bool UserRepository::isRevoked(Connection& c, const std::string& jti) const {
    return !c.query("SELECT 1 AS x FROM revoked_tokens WHERE jti = ?", {jti}).rows.empty();
}

void UserRepository::purgeExpiredTokens(Connection& c) const {
    c.query("DELETE FROM revoked_tokens WHERE expires_at < UTC_TIMESTAMP()");
    c.query("DELETE FROM password_resets WHERE expires_at < DATE_SUB(UTC_TIMESTAMP(), INTERVAL 1 DAY)");
}
} // namespace rota
