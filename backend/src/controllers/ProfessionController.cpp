#include "controllers/ProfessionController.h"
#include "dtos/ResponseDtos.h"
#include "utils/Responses.h"
#include <cstdlib>

namespace rota {
namespace {
// Converte um parametro de query para inteiro; lanca 422 se nao for numerico.
std::optional<int> intParam(const crow::request& req, const char* name) {
    const char* v = req.url_params.get(name);
    if (!v || !*v) return std::nullopt;
    char* end = nullptr;
    long n = std::strtol(v, &end, 10);
    if (*end != '\0' || n < 0 || n > 1000000) throw HttpError::validation({{name, "Valor numérico inválido."}});
    return static_cast<int>(n);
}
} // namespace

// O catalogo de profissoes e publico (nao exige login).
void ProfessionController::registerRoutes(App& app) {
    CROW_ROUTE(app, "/api/professions").methods(crow::HTTPMethod::GET)([this](const crow::request& req) {
        return http::safe([&] {
            std::optional<std::string> q;
            if (const char* v = req.url_params.get("q")) q = std::string(v);
            auto areaId = intParam(req, "areaId");
            int page = intParam(req, "page").value_or(1);
            int pageSize = intParam(req, "pageSize").value_or(50);
            auto result = service_.search(q, areaId, page, pageSize);
            json items = json::array();
            for (const auto& p : result.items) items.push_back(dto::toJson(p));
            return http::ok({{"items", items}, {"total", result.total}, {"page", result.page}, {"pageSize", result.pageSize}});
        });
    });

    CROW_ROUTE(app, "/api/professions/<int>").methods(crow::HTTPMethod::GET)([this](const crow::request&, int id) {
        return http::safe([&] { return http::ok({{"profession", dto::toJson(service_.get(id))}}); });
    });

    CROW_ROUTE(app, "/api/professional-areas").methods(crow::HTTPMethod::GET)([this](const crow::request&) {
        return http::safe([&] {
            json items = json::array();
            for (const auto& a : service_.areas()) items.push_back(dto::toJson(a));
            return http::ok({{"items", items}});
        });
    });
}
} // namespace rota
