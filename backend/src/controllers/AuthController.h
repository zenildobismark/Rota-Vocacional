#pragma once
#include "middlewares/AuthGuard.h"
#include "routes/AppTypes.h"
#include "services/AuthService.h"

namespace rota {
class AuthController {
public:
    AuthController(AuthService& auth, AuthGuard& guard) : auth_(auth), guard_(guard) {}
    void registerRoutes(App& app);
private:
    AuthService& auth_;
    AuthGuard& guard_;
};
} // namespace rota
