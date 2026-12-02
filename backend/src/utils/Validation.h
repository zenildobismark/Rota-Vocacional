// Validacoes de entrada reutilizaveis (backend e a fonte da verdade; o frontend repete apenas por usabilidade).
#pragma once
#include "utils/HttpError.h"
#include <string>

namespace rota {
std::string trim(const std::string& s);
std::string normalizeEmail(const std::string& s);          // trim + minusculas
std::size_t utf8Length(const std::string& s);              // numero de caracteres (nao de bytes)
bool isValidEmail(const std::string& email);
// Senha forte: 8 a 72 caracteres, ao menos uma letra e um numero.
bool isStrongPassword(const std::string& password);
bool isValidDate(const std::string& yyyyMmDd);             // AAAA-MM-DD, entre 1900-01-01 e hoje

// Acumula erros por campo e lanca HttpError::validation (400) ao final.
class Validator {
public:
    void add(const std::string& field, const std::string& message) { errors_[field] = message; }
    bool ok() const { return errors_.empty(); }
    void throwIfInvalid() const { if (!ok()) throw HttpError::validation(errors_); }
private:
    json errors_ = json::object();
};
} // namespace rota
