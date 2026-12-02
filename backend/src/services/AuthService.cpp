#include "services/AuthService.h"
#include "utils/HttpError.h"
#include "utils/Crypto.h"
#include <ctime>

namespace rota {
namespace {
constexpr int kMaxFailures = 8;            // tentativas de login falhas...
constexpr long long kWindowSeconds = 600;  // ...dentro de 10 minutos bloqueiam novas tentativas
} // namespace

AuthService::AuthService(Database& db, UserRepository& users, JwtService& jwt, IEmailSender& mailer, const AppConfig& cfg)
    : db_(db), users_(users), jwt_(jwt), mailer_(mailer), cfg_(cfg), dummyHash_(crypto::hashPassword("senha-ficticia-123")) {
    auto c = db_.acquire();
    users_.purgeExpiredTokens(c);
}

AuthResult AuthService::issueFor(const User& u) const {
    long long now = std::time(nullptr);
    return {u, jwt_.issue(u.id, now), now + static_cast<long long>(cfg_.jwtExpiresMinutes) * 60};
}

AuthResult AuthService::registerUser(const RegisterRequest& req) {
    std::string hash = crypto::hashPassword(req.password);
    auto c = db_.acquire();
    long long id = users_.create(c, req.name, req.email, hash);   // 409 se o e-mail ja existir
    auto user = users_.findById(c, id);
    return issueFor(*user);
}

void AuthService::checkThrottle(const std::string& email) {
    std::lock_guard<std::mutex> lock(throttleMu_);
    auto it = attempts_.find(email);
    if (it == attempts_.end()) return;
    long long now = std::time(nullptr);
    if (now - it->second.windowStart > kWindowSeconds) { attempts_.erase(it); return; }
    if (it->second.count >= kMaxFailures)
        throw HttpError::tooMany("Muitas tentativas de login. Aguarde alguns minutos e tente novamente.");
}

void AuthService::registerFailure(const std::string& email) {
    std::lock_guard<std::mutex> lock(throttleMu_);
    long long now = std::time(nullptr);
    auto& a = attempts_[email];
    if (a.count == 0 || now - a.windowStart > kWindowSeconds) { a.count = 0; a.windowStart = now; }
    ++a.count;
}

void AuthService::clearFailures(const std::string& email) {
    std::lock_guard<std::mutex> lock(throttleMu_);
    attempts_.erase(email);
}

AuthResult AuthService::login(const LoginRequest& req) {
    checkThrottle(req.email);
    std::optional<User> user;
    {
        auto c = db_.acquire();
        user = users_.findByEmail(c, req.email);
    }
    // Sempre calcula um hash, exista ou nao o usuario, para manter tempo de resposta parecido.
    bool ok = crypto::verifyPassword(user ? user->passwordHash : dummyHash_, req.password) && user.has_value();
    if (!ok) {
        registerFailure(req.email);
        throw HttpError(401, "INVALID_CREDENTIALS", "E-mail ou senha inválidos.");
    }
    clearFailures(req.email);
    return issueFor(*user);
}

void AuthService::logout(const AuthContext& ctx) {
    auto c = db_.acquire();
    users_.revokeToken(c, ctx.jti, ctx.exp);
}

AuthContext AuthService::authenticate(const std::string& token) {
    auto claims = jwt_.verify(token);
    if (!claims) throw HttpError::unauthorized("Sessão inválida ou expirada. Faça login novamente.");
    auto c = db_.acquire();
    if (users_.isRevoked(c, claims->jti)) throw HttpError::unauthorized("Sessão encerrada. Faça login novamente.");
    return {claims->userId, claims->jti, claims->exp};
}

void AuthService::forgotPassword(const ForgotPasswordRequest& req) {
    auto c = db_.acquire();
    auto user = users_.findByEmail(c, req.email);
    if (!user) return;   // nao revela se o e-mail existe
    std::string token = crypto::randomHex(32);
    users_.createPasswordReset(c, user->id, crypto::sha256Hex(token), cfg_.passwordResetMinutes);   // so o hash e guardado
    std::string link = cfg_.frontendUrl + "/pages/recuperar-senha/recuperar-senha.html?token=" + token;
    mailer_.sendPasswordReset(user->email, user->name, link);
}

void AuthService::resetPassword(const ResetPasswordRequest& req) {
    std::string hash = crypto::hashPassword(req.newPassword);
    auto c = db_.acquire();
    auto userId = users_.consumePasswordReset(c, crypto::sha256Hex(req.token));
    if (!userId) throw HttpError::badRequest("Link de recuperação inválido ou expirado. Solicite um novo.", "INVALID_RESET_TOKEN");
    users_.updatePassword(c, *userId, hash);
}
} // namespace rota
