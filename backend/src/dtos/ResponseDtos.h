// DTOs de SAIDA: transformam models em JSON (camelCase). Nunca expõem hash de senha nem pesos do algoritmo.
#pragma once
#include "models/Profession.h"
#include "models/Question.h"
#include "models/User.h"
#include "models/VocationalResult.h"
#include "utils/HttpError.h"

namespace rota::dto {
json toJson(const User& u);
json toJson(const ProfessionalArea& a);
json toJson(const Question& q);
json toJson(const Questionnaire& q);
json toJson(const QuestionnaireResponse& r);
json toJson(const Profession& p);
json toProfessionSummary(const Profession& p);
json toJson(const AreaScore& a);
json toJson(const VocationalResult& r);
json toJson(const ResultSummary& s);
} // namespace rota::dto
