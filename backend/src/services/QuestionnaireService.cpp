#include "services/QuestionnaireService.h"
#include "utils/HttpError.h"
#include <map>
#include <set>

namespace rota {

ActiveQuestionnaire QuestionnaireService::getActive() {
    auto c = db_.acquire();
    auto q = questionnaires_.findActive(c);
    if (!q) throw HttpError::notFound("Nenhum questionário ativo foi encontrado.");
    return {*q, questionnaires_.listQuestions(c, q->id)};
}

QuestionnaireDetail QuestionnaireService::start(long long userId) {
    auto c = db_.acquire();
    auto q = questionnaires_.findActive(c);
    if (!q) throw HttpError::notFound("Nenhum questionário ativo foi encontrado.");
    auto existing = questionnaires_.findInProgress(c, userId, q->id);
    long long id = existing ? existing->id : questionnaires_.createResponse(c, userId, q->id);
    return {*questionnaires_.findResponse(c, id, userId), answers_.listByResponse(c, id)};
}

std::vector<QuestionnaireResponse> QuestionnaireService::list(long long userId) {
    auto c = db_.acquire();
    return questionnaires_.listResponses(c, userId);
}

QuestionnaireDetail QuestionnaireService::get(long long userId, long long responseId) {
    auto c = db_.acquire();
    auto r = questionnaires_.findResponse(c, responseId, userId);
    if (!r) throw HttpError::notFound("Questionário não encontrado.");
    return {*r, answers_.listByResponse(c, responseId)};
}

QuestionnaireDetail QuestionnaireService::saveAnswers(long long userId, long long responseId, const std::vector<Answer>& incoming) {
    auto c = db_.acquire();
    auto r = questionnaires_.findResponse(c, responseId, userId);
    if (!r) throw HttpError::notFound("Questionário não encontrado.");
    if (r->status != "in_progress")
        throw HttpError::conflict("Este questionário já foi concluído e não aceita novas respostas.", "QUESTIONNAIRE_COMPLETED");

    // question -> opcoes validas
    std::map<int, std::set<int>> valid;
    for (const auto& q : questionnaires_.listQuestions(c, r->questionnaireId))
        for (const auto& o : q.options) valid[q.id].insert(o.id);

    json errors = json::object();
    for (const auto& a : incoming) {
        auto it = valid.find(a.questionId);
        if (it == valid.end()) errors["q" + std::to_string(a.questionId)] = "Pergunta inexistente neste questionário.";
        else if (!it->second.count(a.optionId)) errors["q" + std::to_string(a.questionId)] = "Alternativa inválida para esta pergunta.";
    }
    if (!errors.empty()) throw HttpError::validation(errors);

    c.begin();
    for (const auto& a : incoming) answers_.upsert(c, responseId, a.questionId, a.optionId);
    questionnaires_.touchResponse(c, responseId);
    c.commit();
    return {*questionnaires_.findResponse(c, responseId, userId), answers_.listByResponse(c, responseId)};
}

VocationalResult QuestionnaireService::complete(long long userId, long long responseId) {
    auto c = db_.acquire();
    auto r = questionnaires_.findResponse(c, responseId, userId);
    if (!r) throw HttpError::notFound("Questionário não encontrado.");
    if (r->status == "completed") {                       // idempotente: devolve o resultado ja calculado
        auto existing = results_.findByResponseId(c, responseId, userId);
        if (existing) return *existing;
    }

    c.begin();
    // Trava: apenas uma chamada consegue concluir a tentativa (protege contra duplo clique/envio duplo).
    if (!questionnaires_.markCompleted(c, responseId)) {
        c.rollback();
        auto existing = results_.findByResponseId(c, responseId, userId);
        if (existing) return *existing;
        throw HttpError::conflict("Não foi possível concluir este questionário.", "CANNOT_COMPLETE");
    }

    auto questions = questionnaires_.listQuestions(c, r->questionnaireId);
    std::map<int, int> answered;
    for (const auto& a : answers_.listByResponse(c, responseId)) answered[a.questionId] = a.optionId;

    json missing = json::array();
    for (const auto& q : questions)
        if (q.required && !answered.count(q.id)) missing.push_back(q.id);
    if (!missing.empty())
        throw HttpError(400, "MISSING_ANSWERS", "Responda todas as perguntas obrigatórias antes de finalizar.", {{"missingQuestionIds", missing}});
    // (ao lancar, a transacao sofre rollback automatico e a tentativa continua "in_progress")

    AffinityModel model = affinityRepo_.loadModel(c, r->questionnaireId);
    std::vector<Profession> catalog = professions_.listAll(c);
    AffinityOutcome outcome = affinity_.calculate(model, answered, catalog);   // regra de negocio no Service
    long long resultId = results_.save(c, userId, responseId, outcome);
    c.commit();
    return *results_.findById(c, resultId, userId);
}
} // namespace rota
