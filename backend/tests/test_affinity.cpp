// Testes do calculo de afinidade vocacional (backend/src/services/VocationalAffinityService.cpp)
#include "services/VocationalAffinityService.h"
#include "test_framework.h"

using namespace rota;

namespace {
// Modelo minimo: 2 caracteristicas (1=tecnologia, 2=comunicacao), 3 areas, 2 perguntas.
//   Pergunta 10: opcao 101 -> tecnologia 3 | opcao 102 -> comunicacao 3
//   Pergunta 20: opcao 201 -> tecnologia 2 | opcao 202 -> comunicacao 2
AffinityModel makeModel() {
    AffinityModel m;
    m.traits = {{1, "tecnologia", "Afinidade com tecnologia", "interesse", ""},
                {2, "comunicacao", "Comunicação", "habilidade", ""},
                {3, "investigacao", "Investigação", "interesse", ""}};   // nunca medida
    m.areas = {{1, "tec", "Tecnologia", "", "", ""}, {2, "com", "Comunicação Social", "", "", ""}, {3, "mix", "Mista", "", "", ""}};
    m.areaTraitWeights = {{1, {{1, 5}, {2, 1}}}, {2, {{2, 5}, {1, 1}}}, {3, {{1, 3}, {2, 3}, {3, 5}}}};
    m.questionOptions = {{10, {101, 102}}, {20, {201, 202}}};
    m.optionTraitWeights = {{101, {{1, 3}}}, {102, {{2, 3}}}, {201, {{1, 2}}}, {202, {{2, 2}}}};
    return m;
}

std::vector<Profession> makeCatalog() {
    Profession a; a.id = 1; a.name = "Dev"; a.areaId = 1; a.areaName = "Tecnologia";
    Profession b; b.id = 2; b.name = "Jornalista"; b.areaId = 2; b.areaName = "Comunicação Social";
    b.relatedAreas = {{1, "tec", "Tecnologia", "", "", ""}};
    return {a, b};
}

const AreaScore& area(const AffinityOutcome& o, int id) {
    for (const auto& a : o.areas) if (a.area.id == id) return a;
    throw std::runtime_error("area ausente");
}
} // namespace

TEST(afinidade_perfil_tecnico_prioriza_tecnologia) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}, {20, 201}}, makeCatalog());
    CHECK(out.areas.size() == 3);
    CHECK(out.areas[0].area.id == 1);                 // Tecnologia no topo
    CHECK(out.areas[0].rank == 1);
    // tecnologia: ganho 5 / possivel 5 = 100%; comunicacao: 0 / 5 = 0%
    CHECK_NEAR(area(out, 1).percent, 100.0 * (5 * 1.0 + 1 * 0.0) / 6.0, 0.05);   // 83.3
    CHECK_NEAR(area(out, 2).percent, 100.0 * (5 * 0.0 + 1 * 1.0) / 6.0, 0.05);   // 16.7
}

TEST(afinidade_perfil_comunicacao_inverte_ranking) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 102}, {20, 202}}, makeCatalog());
    CHECK(out.areas[0].area.id == 2);
    CHECK(area(out, 2).percent > area(out, 1).percent);
}

TEST(afinidade_ignora_caracteristica_nao_medida) {
    // "investigacao" nao tem peso em nenhuma alternativa: nao deve puxar a area "Mista" para baixo.
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}, {20, 201}}, makeCatalog());
    // Mista: (3*1.0 + 3*0.0) / (3+3) = 50%  (peso 5 de "investigacao" nao entra)
    CHECK_NEAR(area(out, 3).percent, 50.0, 0.05);
    for (const auto& t : out.traits) CHECK(t.trait.id != 3);
}

TEST(afinidade_respostas_parciais_usam_apenas_perguntas_respondidas) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}}, makeCatalog());
    CHECK_NEAR(area(out, 1).percent, 100.0 * (5 * 1.0 + 1 * 0.0) / 6.0, 0.05);
}

TEST(afinidade_e_deterministica) {
    VocationalAffinityService svc;
    auto a = svc.calculate(makeModel(), {{10, 102}, {20, 201}}, makeCatalog());
    auto b = svc.calculate(makeModel(), {{10, 102}, {20, 201}}, makeCatalog());
    CHECK(a.areas.size() == b.areas.size());
    for (std::size_t i = 0; i < a.areas.size(); ++i) {
        CHECK(a.areas[i].area.id == b.areas[i].area.id);
        CHECK(a.areas[i].percent == b.areas[i].percent);
        CHECK(a.areas[i].explanation == b.areas[i].explanation);
    }
}

TEST(afinidade_percentuais_ficam_entre_0_e_100) {
    VocationalAffinityService svc;
    for (int o1 : {101, 102})
        for (int o2 : {201, 202}) {
            auto out = svc.calculate(makeModel(), {{10, o1}, {20, o2}}, makeCatalog());
            for (const auto& a : out.areas) { CHECK(a.percent >= 0.0); CHECK(a.percent <= 100.0); }
            for (const auto& t : out.traits) { CHECK(t.percent >= 0.0); CHECK(t.percent <= 100.0); }
        }
}

TEST(afinidade_explicacao_cita_caracteristica_forte) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}, {20, 201}}, makeCatalog());
    const std::string& e = area(out, 1).explanation;
    CHECK(e.find("afinidade com tecnologia") != std::string::npos);
    CHECK(e.find("Tecnologia") != std::string::npos);
}

TEST(afinidade_explicacao_destaca_aspecto_importante_pouco_presente) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}, {20, 201}}, makeCatalog());
    // "Comunicação Social" depende de comunicação (peso 5), que ficou em 0%.
    const std::string& e = area(out, 2).explanation;
    CHECK(e.find("Aspectos importantes da área que apareceram menos: comunicação") != std::string::npos);
}

TEST(afinidade_explicacao_quando_nada_se_destaca) {
    // Alternativas "neutras" (103/203) nao contribuem com nenhuma caracteristica.
    AffinityModel m = makeModel();
    m.questionOptions[10].push_back(103);
    m.questionOptions[20].push_back(203);
    VocationalAffinityService svc;
    auto out = svc.calculate(m, {{10, 103}, {20, 203}}, makeCatalog());
    for (const auto& a : out.areas) {
        CHECK(a.percent == 0.0);
        CHECK(a.explanation.find("compatibilidade é moderada ou baixa") != std::string::npos);
    }
}

TEST(afinidade_profissoes_usam_area_principal_e_relacionadas) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {{10, 101}, {20, 201}}, makeCatalog());
    // Dev (area 1): 83.3. Jornalista (area 2 = 16.7; relacionada tecnologia 83.3 * 0.85 = 70.8)
    CHECK(out.professions.size() == 2);
    CHECK(out.professions[0].name == "Dev");
    CHECK_NEAR(out.professions[0].percent, 83.3, 0.11);
    CHECK_NEAR(out.professions[1].percent, 70.8, 0.11);
    CHECK(out.professions[0].rank == 1);
}

TEST(afinidade_sem_respostas_nao_quebra) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {}, makeCatalog());
    CHECK(out.traits.empty());
    for (const auto& a : out.areas) CHECK(a.percent == 0.0);
}

TEST(afinidade_desempate_estavel_por_id) {
    VocationalAffinityService svc;
    auto out = svc.calculate(makeModel(), {}, makeCatalog());   // todas 0%
    CHECK(out.areas[0].area.id == 1);
    CHECK(out.areas[1].area.id == 2);
    CHECK(out.areas[2].area.id == 3);
}
