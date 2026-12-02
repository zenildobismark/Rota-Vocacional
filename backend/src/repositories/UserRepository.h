// Acesso a dados de usuarios, tokens de recuperacao de senha e tokens JWT revogados.
#pragma once
#include "config/database.h"
#include "models/User.h"

namespace rota {
class UserRepository {
public:
    std::optional<User> findById(Connection& c, long long id) const;
    std::optional<User> findByEmail(Connection& c, const std::string& email) const;
    long long create(Connection& c, const std::string& name, const std::string& email, const std::string& passwordHash) const;
    void updateProfile(Connection& c, long long id, const std::string& name, const std::optional<std::string>& birthDate,
                       const std::optional<std::string>& city, const std::optional<std::string>& educationLevel) const;
    void updatePassword(Connection& c, long long id, const std::string& passwordHash) const;

    void createPasswordReset(Connection& c, long long userId, const std::string& tokenHash, int validMinutes) const;
    // Marca o token como usado e devolve o id do usuario; nullopt se invalido/expirado/ja usado.
    std::optional<long long> consumePasswordReset(Connection& c, const std::string& tokenHash) const;

    void revokeToken(Connection& c, const std::string& jti, long long expiresAtUnix) const;
    bool isRevoked(Connection& c, const std::string& jti) const;
    void purgeExpiredTokens(Connection& c) const;
};
} // namespace rota
