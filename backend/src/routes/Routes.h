#pragma once
#include "routes/AppTypes.h"
#include "services/AuthService.h"
#include "services/ProfessionService.h"
#include "services/QuestionnaireService.h"
#include "services/ResultService.h"
#include "services/UserService.h"
#include "config/database.h"
#include "utils/Env.h"

namespace rota {
// Conjunto de services usados para montar as rotas.
struct Services {
    Database& db;
    AuthService& auth;
    UserService& users;
    QuestionnaireService& questionnaires;
    ResultService& results;
    ProfessionService& professions;
};

// Registra TODAS as rotas da API (controllers) e configura o CORS.
void registerRoutes(App& app, Services& services, const AppConfig& cfg);
} // namespace rota
