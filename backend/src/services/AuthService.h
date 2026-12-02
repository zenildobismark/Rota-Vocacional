#pragma once
#include "config/database.h"
#include "dtos/RequestDtos.h"
#include "models/User.h"
#include "repositories/UserRepository.h"
#include "services/EmailSender.h"
#include "utils/Env.h"
#include "utils/Jwt.h"
#include <mutex>
#include <unordered_map>

namespace rota {
struct AuthContext {            // identidade do usuario autenticado na requisicao
    long long userId = 0;
    std::string jti;
    long long exp = 0;
};

struct AuthResult {
    User user;
    std::string token;
    long long expiresAt = 0;    // epoch (segundos)
};

class AuthService {
public:
    AuthService(Database& db, UserRepository& users, JwtService& jwt, IEmailSender& mailer, const AppConfig& cfg);

    AuthResult registerUser(const RegisterRequest& req);
    AuthResult login(const LoginRequest& req);
    void logout(const AuthContext& ctx);
    AuthContext authenticate(const std::string& token);         // lanca 401 se invalido/expirado/revogado
    void forgotPassword(const ForgotPasswordRequest& req);     // resposta identica exista ou nao o e-mail
    void resetPassword(const ResetPasswordRequest& req);

private:
    AuthResult issueFor(const User& u) const;
    void checkThrottle(const std::string& email);
    void registerFailure(const std::string& email);
    void clearFailures(const std::string& email);

    Database& db_;
    UserRepository& users_;
    JwtService& jwt_;
    IEmailSender& mailer_;
    AppConfig cfg_;
    std::string dummyHash_;                 // evita revelar, pelo tempo de resposta, se o e-mail existe

    struct Attempts { int count = 0; long long windowStart = 0; };
    std::mutex throttleMu_;
    std::unordered_map<std::string, Attempts> attempts_;
};
} // namespace rota
