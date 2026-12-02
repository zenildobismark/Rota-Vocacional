#include "controllers/UserController.h"
#include "dtos/ResponseDtos.h"
#include "utils/Responses.h"

namespace rota {
void UserController::registerRoutes(App& app) {
    CROW_ROUTE(app, "/api/users/me").methods(crow::HTTPMethod::GET)([this](const crow::request& req) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok({{"user", dto::toJson(users_.getProfile(ctx.userId))}});
        });
    });

    CROW_ROUTE(app, "/api/users/me").methods(crow::HTTPMethod::PUT)([this](const crow::request& req) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            auto dtoReq = UpdateProfileRequest::from(http::parseBody(req));
            return http::ok({{"user", dto::toJson(users_.updateProfile(ctx.userId, dtoReq))}});
        });
    });
}
} // namespace rota
