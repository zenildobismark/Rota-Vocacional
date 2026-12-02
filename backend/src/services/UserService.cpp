#include "services/UserService.h"
#include "utils/HttpError.h"
#include "utils/Crypto.h"

namespace rota {
User UserService::getProfile(long long userId) {
    auto c = db_.acquire();
    auto u = users_.findById(c, userId);
    if (!u) throw HttpError::notFound("Usuário não encontrado.");
    return *u;
}

User UserService::updateProfile(long long userId, const UpdateProfileRequest& req) {
    std::string newHash;
    {
        auto c = db_.acquire();
        auto u = users_.findById(c, userId);
        if (!u) throw HttpError::notFound("Usuário não encontrado.");
        if (req.newPassword) {
            if (!crypto::verifyPassword(u->passwordHash, *req.currentPassword))
                throw HttpError::validation({{"currentPassword", "Senha atual incorreta."}});
            newHash = crypto::hashPassword(*req.newPassword);
        }
    }
    auto c = db_.acquire();
    c.begin();
    users_.updateProfile(c, userId, req.name, req.birthDate, req.city, req.educationLevel);
    if (req.newPassword) users_.updatePassword(c, userId, newHash);
    c.commit();
    return *users_.findById(c, userId);
}
} // namespace rota
