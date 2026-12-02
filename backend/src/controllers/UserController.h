#pragma once
#include "middlewares/AuthGuard.h"
#include "routes/AppTypes.h"
#include "services/UserService.h"

namespace rota {
class UserController {
public:
    UserController(UserService& users, AuthGuard& guard) : users_(users), guard_(guard) {}
    void registerRoutes(App& app);
private:
    UserService& users_;
    AuthGuard& guard_;
};
} // namespace rota
