#pragma once
#include "middlewares/AuthGuard.h"
#include "routes/AppTypes.h"
#include "services/ResultService.h"

namespace rota {
class ResultController {
public:
    ResultController(ResultService& results, AuthGuard& guard) : results_(results), guard_(guard) {}
    void registerRoutes(App& app);
private:
    ResultService& results_;
    AuthGuard& guard_;
};
} // namespace rota
