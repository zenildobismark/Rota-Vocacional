// Calculo de afinidade vocacional (regra de negocio central).
// Esta classe e PURA: nao acessa banco nem rede; recebe os dados e devolve o resultado.
// Por isso pode ser testada isoladamente (backend/tests/test_affinity.cpp).
#pragma once
#include "models/Profession.h"
#include "models/VocationalResult.h"
#include <map>
#include <vector>

namespace rota {

// Dados de configuracao do questionario, carregados do banco.
struct AffinityModel {
    std::vector<Trait> traits;
    std::vector<ProfessionalArea> areas;
    std::map<int, std::map<int, int>> areaTraitWeights;     // areaId  -> (traitId  -> peso 1..5)
    std::map<int, std::vector<int>> questionOptions;        // questionId -> optionIds
    std::map<int, std::map<int, int>> optionTraitWeights;   // optionId -> (traitId -> peso 0..3)
};

class VocationalAffinityService {
public:
    static constexpr const char* kDisclaimer =
        "Os percentuais são indicadores orientativos baseados nas suas respostas. Não são uma avaliação científica "
        "nem garantem sucesso profissional: use o resultado como ponto de partida para explorar caminhos.";

    // answers: questionId -> optionId escolhido.
    AffinityOutcome calculate(const AffinityModel& model, const std::map<int, int>& answers,
                              const std::vector<Profession>& catalog) const;

    // Quantas areas aparecem como "maior afinidade" (as demais viram "outras areas de interesse").
    static constexpr int kTopAreas = 3;
    static constexpr int kMaxProfessions = 6;
};
} // namespace rota
