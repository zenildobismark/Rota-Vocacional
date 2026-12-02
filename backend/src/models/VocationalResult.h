#pragma once
#include "models/Profession.h"
#include <string>
#include <vector>

namespace rota {
struct AreaScore {
    ProfessionalArea area;
    int rank = 0;                 // 1 = maior afinidade
    double percent = 0;           // 0-100, uma casa decimal
    std::string explanation;      // por que esta area foi sugerida
};

struct TraitScore {
    Trait trait;
    int rank = 0;
    double percent = 0;           // 0-100
};

struct ProfessionMatch {
    int professionId = 0;
    std::string name;
    std::string areaName;
    int rank = 0;
    double percent = 0;
};

// Resultado do calculo (ainda sem identificador de banco).
struct AffinityOutcome {
    std::vector<AreaScore> areas;               // todas as areas, da maior para a menor afinidade
    std::vector<TraitScore> traits;             // caracteristicas medidas, da maior para a menor
    std::vector<ProfessionMatch> professions;   // profissoes sugeridas
};

struct VocationalResult {
    long long id = 0;
    long long responseId = 0;
    long long userId = 0;
    std::string createdAt;
    AffinityOutcome outcome;
};

struct ResultSummary {          // item do historico
    long long resultId = 0;
    long long responseId = 0;
    std::string createdAt;
    std::vector<AreaScore> topAreas;
};
} // namespace rota
