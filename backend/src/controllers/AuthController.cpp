#include "controllers/AuthController.h"
#include "dtos/ResponseDtos.h"
#include "utils/Responses.h"

namespace rota {
namespace {
json authJson(const AuthResult& r) {
    return {{"user", dto::toJson(r.user)}, {"token", r.token}, {"tokenType", "Bearer"}, {"expiresAt", r.expiresAt}};
}
} // namespace

void AuthController::registerRoutes(App& app) {
    CROW_ROUTE(app, "/api/auth/register").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] { return http::ok(authJson(auth_.registerUser(RegisterRequest::from(http::parseBody(req)))), 201); });
    });

    CROW_ROUTE(app, "/api/auth/login").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] { return http::ok(authJson(auth_.login(LoginRequest::from(http::parseBody(req))))); });
    });

    CROW_ROUTE(app, "/api/auth/logout").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] {
            auth_.logout(guard_.require(req));
            return http::noContentOk("Sessão encerrada com sucesso.");
        });
    });

    // Resposta sempre igual, exista ou nao o e-mail (evita enumeracao de usuarios).
    CROW_ROUTE(app, "/api/auth/forgot-password").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] {
            auth_.forgotPassword(ForgotPasswordRequest::from(http::parseBody(req)));
            return http::noContentOk("Se o e-mail estiver cadastrado, enviaremos as instruções de recuperação.");
        });
    });

    CROW_ROUTE(app, "/api/auth/reset-password").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] {
            auth_.resetPassword(ResetPasswordRequest::from(http::parseBody(req)));
            return http::noContentOk("Senha redefinida com sucesso. Faça login com a nova senha.");
        });
    });
}
} // namespace rota
