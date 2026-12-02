#include "dtos/RequestDtos.h"
#include "utils/Validation.h"
#include <algorithm>
#include <set>

namespace rota {
namespace {
// Le um campo de texto; registra erro se existir com tipo errado.
std::string readString(const json& b, const std::string& key, Validator& v) {
    if (!b.contains(key) || b[key].is_null()) return "";
    if (!b[key].is_string()) { v.add(key, "Deve ser um texto."); return ""; }
    return b[key].get<std::string>();
}

std::optional<std::string> readOptionalString(const json& b, const std::string& key, Validator& v) {
    std::string s = trim(readString(b, key, v));
    if (s.empty()) return std::nullopt;
    return s;
}

const std::set<std::string> kEducationLevels = {"fundamental", "medio", "tecnico", "superior-incompleto", "superior", "pos-graduacao"};
} // namespace

RegisterRequest RegisterRequest::from(const json& b) {
    Validator v;
    RegisterRequest r;
    r.name = trim(readString(b, "name", v));
    r.email = normalizeEmail(readString(b, "email", v));
    r.password = readString(b, "password", v);
    if (utf8Length(r.name) < 2 || utf8Length(r.name) > 120) v.add("name", "Informe seu nome (2 a 120 caracteres).");
    if (!isValidEmail(r.email)) v.add("email", "Informe um e-mail válido.");
    if (!isStrongPassword(r.password)) v.add("password", "A senha deve ter de 8 a 72 caracteres, com ao menos uma letra e um número.");
    v.throwIfInvalid();
    return r;
}

LoginRequest LoginRequest::from(const json& b) {
    Validator v;
    LoginRequest r;
    r.email = normalizeEmail(readString(b, "email", v));
    r.password = readString(b, "password", v);
    if (r.email.empty()) v.add("email", "Informe seu e-mail.");
    if (r.password.empty()) v.add("password", "Informe sua senha.");
    v.throwIfInvalid();
    return r;
}

ForgotPasswordRequest ForgotPasswordRequest::from(const json& b) {
    Validator v;
    ForgotPasswordRequest r;
    r.email = normalizeEmail(readString(b, "email", v));
    if (!isValidEmail(r.email)) v.add("email", "Informe um e-mail válido.");
    v.throwIfInvalid();
    return r;
}

ResetPasswordRequest ResetPasswordRequest::from(const json& b) {
    Validator v;
    ResetPasswordRequest r;
    r.token = trim(readString(b, "token", v));
    r.newPassword = readString(b, "newPassword", v);
    if (r.token.size() < 20 || r.token.size() > 200) v.add("token", "Token de recuperação inválido.");
    if (!isStrongPassword(r.newPassword)) v.add("newPassword", "A senha deve ter de 8 a 72 caracteres, com ao menos uma letra e um número.");
    v.throwIfInvalid();
    return r;
}

UpdateProfileRequest UpdateProfileRequest::from(const json& b) {
    Validator v;
    UpdateProfileRequest r;
    r.name = trim(readString(b, "name", v));
    r.birthDate = readOptionalString(b, "birthDate", v);
    r.city = readOptionalString(b, "city", v);
    r.educationLevel = readOptionalString(b, "educationLevel", v);
    std::string cur = readString(b, "currentPassword", v), nw = readString(b, "newPassword", v);
    if (!cur.empty()) r.currentPassword = cur;
    if (!nw.empty()) r.newPassword = nw;

    if (utf8Length(r.name) < 2 || utf8Length(r.name) > 120) v.add("name", "Informe seu nome (2 a 120 caracteres).");
    if (r.birthDate && !isValidDate(*r.birthDate)) v.add("birthDate", "Data inválida. Use o formato AAAA-MM-DD, sem datas futuras.");
    if (r.city && utf8Length(*r.city) > 120) v.add("city", "A cidade deve ter no máximo 120 caracteres.");
    if (r.educationLevel && !kEducationLevels.count(*r.educationLevel)) v.add("educationLevel", "Nível de escolaridade inválido.");
    if (r.newPassword) {
        if (!r.currentPassword) v.add("currentPassword", "Informe a senha atual para definir uma nova.");
        if (!isStrongPassword(*r.newPassword)) v.add("newPassword", "A nova senha deve ter de 8 a 72 caracteres, com ao menos uma letra e um número.");
    }
    v.throwIfInvalid();
    return r;
}

SaveAnswersRequest SaveAnswersRequest::from(const json& b) {
    Validator v;
    SaveAnswersRequest r;
    if (!b.contains("answers") || !b["answers"].is_array() || b["answers"].empty() || b["answers"].size() > 200) {
        v.add("answers", "Envie uma lista 'answers' com ao menos uma resposta.");
        v.throwIfInvalid();
    }
    std::set<int> seen;
    for (const auto& item : b["answers"]) {
        if (!item.is_object() || !item.contains("questionId") || !item.contains("optionId") ||
            !item["questionId"].is_number_integer() || !item["optionId"].is_number_integer()) {
            v.add("answers", "Cada resposta deve conter 'questionId' e 'optionId' numéricos.");
            break;
        }
        Answer a{item["questionId"].get<int>(), item["optionId"].get<int>()};
        if (!seen.insert(a.questionId).second) { v.add("answers", "Pergunta repetida na lista de respostas."); break; }
        r.answers.push_back(a);
    }
    v.throwIfInvalid();
    return r;
}
} // namespace rota
