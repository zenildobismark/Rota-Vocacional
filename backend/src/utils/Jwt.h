// JWT (HS256) minimalista: emite e valida tokens de acesso.
#pragma once
#include <ctime>
#include <optional>
#include <string>

namespace rota {
struct JwtClaims {
    long long userId = 0;
    std::string jti;   // identificador unico do token (usado para revogar no logout)
    long long iat = 0;
    long long exp = 0;
};

class JwtService {
public:
    JwtService(std::string secret, int ttlMinutes) : secret_(std::move(secret)), ttlMinutes_(ttlMinutes) {}
    std::string issue(long long userId, long long now = std::time(nullptr)) const;
    // Retorna nullopt se a assinatura for invalida, o formato estiver errado ou o token expirou.
    std::optional<JwtClaims> verify(const std::string& token, long long now = std::time(nullptr)) const;

private:
    std::string secret_;
    int ttlMinutes_;
};
} // namespace rota
