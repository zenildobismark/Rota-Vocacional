// DTOs de ENTRADA: convertem o JSON recebido em structs ja validadas.
// Cada metodo from() lanca HttpError 400 com os erros por campo.
#pragma once
#include "models/Answer.h"
#include "utils/HttpError.h"
#include <optional>
#include <string>
#include <vector>

namespace rota {
struct RegisterRequest {
    std::string name, email, password;
    static RegisterRequest from(const json& body);
};

struct LoginRequest {
    std::string email, password;
    static LoginRequest from(const json& body);
};

struct ForgotPasswordRequest {
    std::string email;
    static ForgotPasswordRequest from(const json& body);
};

struct ResetPasswordRequest {
    std::string token, newPassword;
    static ResetPasswordRequest from(const json& body);
};

struct UpdateProfileRequest {
    std::string name;
    std::optional<std::string> birthDate, city, educationLevel;   // nullopt = limpar o campo
    std::optional<std::string> currentPassword, newPassword;      // troca de senha (opcional)
    static UpdateProfileRequest from(const json& body);
};

struct SaveAnswersRequest {
    std::vector<Answer> answers;
    static SaveAnswersRequest from(const json& body);
};
} // namespace rota
