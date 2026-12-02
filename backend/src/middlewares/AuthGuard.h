// Protecao de rotas privadas: exige "Authorization: Bearer <token>" valido e nao revogado.
// Uso nos controllers:  auto ctx = guard_.require(req);   // lanca 401 se nao autenticado
#pragma once
#include "services/AuthService.h"
#include <crow.h>

namespace rota {
class AuthGuard {
public:
    explicit AuthGuard(AuthService& auth) : auth_(auth) {}
    AuthContext require(const crow::request& req) const;
private:
    AuthService& auth_;
};
} // namespace rota
