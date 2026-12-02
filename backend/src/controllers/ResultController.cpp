#include "controllers/ResultController.h"
#include "dtos/ResponseDtos.h"
#include "utils/Responses.h"

namespace rota {
void ResultController::registerRoutes(App& app) {
    CROW_ROUTE(app, "/api/results/history").methods(crow::HTTPMethod::GET)([this](const crow::request& req) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            json items = json::array();
            for (const auto& s : results_.history(ctx.userId)) items.push_back(dto::toJson(s));
            return http::ok({{"items", items}});
        });
    });

    CROW_ROUTE(app, "/api/results/<int>").methods(crow::HTTPMethod::GET)([this](const crow::request& req, int id) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok({{"result", dto::toJson(results_.getById(ctx.userId, id))}});
        });
    });
}
} // namespace rota
