#pragma once
#include "config/database.h"
#include "models/Question.h"
#include "models/VocationalResult.h"
#include "repositories/AffinityRepository.h"
#include "repositories/AnswerRepository.h"
#include "repositories/ProfessionRepository.h"
#include "repositories/QuestionnaireRepository.h"
#include "repositories/ResultRepository.h"
#include "services/VocationalAffinityService.h"

namespace rota {
struct ActiveQuestionnaire {
    Questionnaire questionnaire;
    std::vector<Question> questions;
};

struct QuestionnaireDetail {
    QuestionnaireResponse response;
    std::vector<Answer> answers;
};

class QuestionnaireService {
public:
    QuestionnaireService(Database& db, QuestionnaireRepository& questionnaires, AnswerRepository& answers,
                         AffinityRepository& affinityRepo, ProfessionRepository& professions, ResultRepository& results,
                         VocationalAffinityService& affinity)
        : db_(db), questionnaires_(questionnaires), answers_(answers), affinityRepo_(affinityRepo),
          professions_(professions), results_(results), affinity_(affinity) {}

    ActiveQuestionnaire getActive();
    QuestionnaireDetail start(long long userId);                         // inicia ou retoma a tentativa em andamento
    std::vector<QuestionnaireResponse> list(long long userId);
    QuestionnaireDetail get(long long userId, long long responseId);
    QuestionnaireDetail saveAnswers(long long userId, long long responseId, const std::vector<Answer>& answers);
    VocationalResult complete(long long userId, long long responseId);  // valida, calcula (Service) e persiste

private:
    Database& db_;
    QuestionnaireRepository& questionnaires_;
    AnswerRepository& answers_;
    AffinityRepository& affinityRepo_;
    ProfessionRepository& professions_;
    ResultRepository& results_;
    VocationalAffinityService& affinity_;
};
} // namespace rota
