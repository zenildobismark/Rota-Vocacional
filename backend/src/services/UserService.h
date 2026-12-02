#pragma once
#include "config/database.h"
#include "dtos/RequestDtos.h"
#include "repositories/UserRepository.h"

namespace rota {
class UserService {
public:
    UserService(Database& db, UserRepository& users) : db_(db), users_(users) {}
    User getProfile(long long userId);
    User updateProfile(long long userId, const UpdateProfileRequest& req);
private:
    Database& db_;
    UserRepository& users_;
};
} // namespace rota
