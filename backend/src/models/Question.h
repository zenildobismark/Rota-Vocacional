#pragma once
#include <string>
#include <vector>

namespace rota {
struct QuestionOption {
    int id = 0;
    std::string code;
    std::string label;
};

struct Question {
    int id = 0;
    std::string code;
    int stepNumber = 0;
    std::string stepTitle;
    std::string stepDescription;
    std::string text;
    bool required = true;
    std::vector<QuestionOption> options;
};

struct Questionnaire {
    int id = 0;
    std::string code;
    std::string title;
    std::string description;
    int version = 1;
};

// Uma tentativa de um usuario ("questionnaire_responses").
struct QuestionnaireResponse {
    long long id = 0;
    long long userId = 0;
    int questionnaireId = 0;
    std::string status;                       // in_progress | completed
    std::string startedAt;
    std::string updatedAt;
    std::string completedAt;                  // vazio se nao concluido
    int answeredCount = 0;
    long long resultId = 0;                   // 0 se nao houver resultado
};
} // namespace rota
