#include "controllers/SystemController.h"
#include "utils/Responses.h"
#include <filesystem>

namespace rota {
namespace fs = std::filesystem;

void SystemController::registerRoutes(App& app) {
    CROW_ROUTE(app, "/api/health").methods(crow::HTTPMethod::GET)([this](const crow::request&) {
        return http::safe([&] {
            db_.ping();
            return http::ok({{"status", "ok"}, {"database", "ok"}});
        });
    });

    if (cfg_.frontendDir.empty()) return;

    // Frontend estatico servido pelo proprio servidor C++ (modo "tudo em um so endereco").
    fs::path root = fs::weakly_canonical(fs::path(cfg_.frontendDir));
    auto serve = [root](crow::response& res, const std::string& relative) {
        fs::path target = fs::weakly_canonical(root / fs::path(relative));
        auto rel = target.lexically_relative(root);
        bool inside = !rel.empty() && *rel.begin() != "..";
        if (!inside || !fs::is_regular_file(target)) {
            res = http::error(404, "NOT_FOUND", "Arquivo não encontrado.");
            res.end();
            return;
        }
        res.set_static_file_info_unsafe(target.string());
        res.end();
    };

    CROW_ROUTE(app, "/")([serve](const crow::request&, crow::response& res) { serve(res, "index.html"); });
    CROW_ROUTE(app, "/<path>")([serve](const crow::request&, crow::response& res, const std::string& path) {
        if (path.rfind("api/", 0) == 0) { res = http::error(404, "NOT_FOUND", "Rota não encontrada."); res.end(); return; }
        serve(res, path);
    });
}
} // namespace rota
