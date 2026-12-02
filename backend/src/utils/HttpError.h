// Excecao de dominio que carrega o status HTTP e um codigo de erro estavel.
// Lancada por services/controllers e convertida em JSON por utils/Responses.
#pragma once
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

namespace rota {
using json = nlohmann::json;

class HttpError : public std::runtime_error {
public:
    HttpError(int status, std::string code, const std::string& message, json details = nullptr)
        : std::runtime_error(message), status_(status), code_(std::move(code)), details_(std::move(details)) {}

    int status() const { return status_; }
    const std::string& code() const { return code_; }
    const json& details() const { return details_; }

    static HttpError badRequest(const std::string& m, const std::string& code = "BAD_REQUEST") { return {400, code, m}; }
    static HttpError unauthorized(const std::string& m = "Autenticação necessária.") { return {401, "UNAUTHORIZED", m}; }
    static HttpError forbidden(const std::string& m = "Acesso negado.") { return {403, "FORBIDDEN", m}; }
    static HttpError notFound(const std::string& m = "Recurso não encontrado.") { return {404, "NOT_FOUND", m}; }
    static HttpError conflict(const std::string& m, const std::string& code = "CONFLICT") { return {409, code, m}; }
    static HttpError tooMany(const std::string& m) { return {429, "TOO_MANY_REQUESTS", m}; }
    static HttpError validation(json details) {
        return {400, "VALIDATION_ERROR", "Há campos inválidos na requisição.", std::move(details)};
    }

private:
    int status_;
    std::string code_;
    json details_;
};
} // namespace rota
