#pragma once
#include "middlewares/AuthGuard.h"
#include "routes/AppTypes.h"
#include "services/ProfessionService.h"

namespace rota {
class ProfessionController {
public:
    explicit ProfessionController(ProfessionService& service) : service_(service) {}
    void registerRoutes(App& app);
private:
    ProfessionService& service_;
};
} // namespace rota
