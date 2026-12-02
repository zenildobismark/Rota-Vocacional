#pragma once
#include "config/database.h"
#include "routes/AppTypes.h"
#include "utils/Env.h"

namespace rota {
// Rotas de sistema: /api/health e (opcional) entrega dos arquivos do frontend.
class SystemController {
public:
    SystemController(Database& db, const AppConfig& cfg) : db_(db), cfg_(cfg) {}
    void registerRoutes(App& app);
private:
    Database& db_;
    AppConfig cfg_;
};
} // namespace rota
