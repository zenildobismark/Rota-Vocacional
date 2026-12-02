#pragma once
#include "config/database.h"
#include "models/Answer.h"

namespace rota {
class AnswerRepository {
public:
    std::vector<Answer> listByResponse(Connection& c, long long responseId) const;
    // Insere ou atualiza a resposta de uma pergunta (a pessoa pode voltar e mudar de ideia).
    void upsert(Connection& c, long long responseId, int questionId, int optionId) const;
};
} // namespace rota
