// Questionarios, perguntas/alternativas e tentativas (questionnaire_responses) dos usuarios.
#pragma once
#include "config/database.h"
#include "models/Question.h"

namespace rota {
class QuestionnaireRepository {
public:
    std::optional<Questionnaire> findActive(Connection& c) const;
    std::vector<Question> listQuestions(Connection& c, int questionnaireId) const;

    std::optional<QuestionnaireResponse> findResponse(Connection& c, long long responseId, long long userId) const;
    std::optional<QuestionnaireResponse> findInProgress(Connection& c, long long userId, int questionnaireId) const;
    std::vector<QuestionnaireResponse> listResponses(Connection& c, long long userId) const;
    long long createResponse(Connection& c, long long userId, int questionnaireId) const;
    void touchResponse(Connection& c, long long responseId) const;
    // true se esta chamada concluiu a tentativa (false se ja estava concluida): serve como trava contra envio duplo.
    bool markCompleted(Connection& c, long long responseId) const;
};
} // namespace rota
