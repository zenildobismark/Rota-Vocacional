#include "routes/Routes.h"
#include "controllers/AuthController.h"
#include "controllers/ProfessionController.h"
#include "controllers/QuestionnaireController.h"
#include "controllers/ResultController.h"
#include "controllers/SystemController.h"
#include "controllers/UserController.h"
#include "middlewares/AuthGuard.h"
#include "utils/Responses.h"

namespace rota {
void registerRoutes(App& app, Services& s, const AppConfig& cfg) {
    // ---- CORS: so o endereco do frontend configurado em CORS_ORIGIN pode chamar a API pelo navegador ----
    app.get_middleware<CorsMiddleware>().origin = cfg.corsOrigin;

    // Objetos com tempo de vida igual ao do processo (as rotas guardam referencias a eles).
    static AuthGuard guard(s.auth);
    static AuthController authController(s.auth, guard);
    static UserController userController(s.users, guard);
    static QuestionnaireController questionnaireController(s.questionnaires, s.results, guard);
    static ResultController resultController(s.results, guard);
    static ProfessionController professionController(s.professions);
    static SystemController systemController(s.db, cfg);

    authController.registerRoutes(app);
    userController.registerRoutes(app);
    questionnaireController.registerRoutes(app);
    resultController.registerRoutes(app);
    professionController.registerRoutes(app);
    systemController.registerRoutes(app);

    // Rotas /api inexistentes devolvem JSON padronizado (em vez de HTML).
    CROW_CATCHALL_ROUTE(app)([](const crow::request&, crow::response& res) {
        res = http::error(404, "NOT_FOUND", "Rota não encontrada.");
        res.end();
    });
}
} // namespace rota
