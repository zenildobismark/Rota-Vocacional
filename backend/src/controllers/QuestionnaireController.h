#pragma once
#include "middlewares/AuthGuard.h"
#include "routes/AppTypes.h"
#include "services/QuestionnaireService.h"
#include "services/ResultService.h"

namespace rota {
class QuestionnaireController {
public:
    QuestionnaireController(QuestionnaireService& service, ResultService& results, AuthGuard& guard)
        : service_(service), results_(results), guard_(guard) {}
    void registerRoutes(App& app);
private:
    QuestionnaireService& service_;
    ResultService& results_;
    AuthGuard& guard_;
};
} // namespace rota
