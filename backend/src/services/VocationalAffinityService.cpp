#include "services/VocationalAffinityService.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

// ============================================================================
// COMO O CALCULO FUNCIONA (explicavel e deterministico)
//
// 1) Pontuacao por caracteristica (trait)
//    Cada alternativa de cada pergunta contribui com um peso (0..3) para uma ou
//    mais caracteristicas (ex.: "Programar" -> tecnologia 3, raciocinio logico 1).
//      ganho(t)     = soma dos pesos de t nas alternativas ESCOLHIDAS
//      possivel(t)  = soma, nas perguntas RESPONDIDAS, do maior peso de t entre
//                     as alternativas da pergunta
//      nivel(t)     = ganho(t) / possivel(t)           (0..1)
//    Caracteristicas com possivel(t) = 0 nao foram medidas e sao ignoradas.
//
// 2) Afinidade por area profissional
//    Cada area tem um perfil: peso (1..5) de cada caracteristica para aquela area.
//      afinidade(a) = soma(peso(a,t) * nivel(t)) / soma(peso(a,t))   (so t medidas)
//    Ou seja, e a media do seu nivel nas caracteristicas da area, ponderada pela
//    importancia de cada uma. Percentual = afinidade * 100, com 1 casa decimal.
//
// 3) Explicacao
//    As caracteristicas com maior contribuicao (peso * nivel) para a area, quando
//    o nivel e >= 50%, sao citadas no texto. Caracteristicas importantes para a
//    area (peso >= 4) com nivel baixo (< 34%) aparecem como pontos menos presentes.
//
// 4) Profissoes sugeridas
//    nota(p) = afinidade da area principal; areas relacionadas contam com fator 0.85.
// ============================================================================

namespace rota {
namespace {

double round1(double v) { return std::round(v * 1000.0) / 10.0; }   // 0.4567 -> 45.7

std::string lowerFirst(std::string s) {
    if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = static_cast<char>(s[0] - 'A' + 'a');
    return s;
}

std::string joinNames(const std::vector<std::string>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i > 0) out += (i + 1 == v.size()) ? " e " : ", ";
        out += v[i];
    }
    return out;
}

constexpr double kStrongLevel = 0.5;
constexpr double kWeakLevel = 0.34;
constexpr double kRelatedFactor = 0.85;
} // namespace

AffinityOutcome VocationalAffinityService::calculate(const AffinityModel& model, const std::map<int, int>& answers,
                                                      const std::vector<Profession>& catalog) const {
    // ---- 1) nivel por caracteristica ----
    std::unordered_map<int, double> earned, possible;
    auto weightOf = [&](int optionId, int traitId) {
        auto o = model.optionTraitWeights.find(optionId);
        if (o == model.optionTraitWeights.end()) return 0;
        auto t = o->second.find(traitId);
        return t == o->second.end() ? 0 : t->second;
    };
    for (const auto& [questionId, chosenOption] : answers) {
        auto q = model.questionOptions.find(questionId);
        if (q == model.questionOptions.end()) continue;        // pergunta desconhecida: ignorada
        for (const Trait& t : model.traits) {
            int best = 0;
            for (int opt : q->second) best = std::max(best, weightOf(opt, t.id));
            possible[t.id] += best;
            earned[t.id] += weightOf(chosenOption, t.id);
        }
    }

    std::unordered_map<int, double> level;           // so caracteristicas medidas
    for (const Trait& t : model.traits)
        if (possible[t.id] > 0) level[t.id] = earned[t.id] / possible[t.id];

    AffinityOutcome out;

    // ---- caracteristicas ordenadas ----
    for (const Trait& t : model.traits) {
        auto it = level.find(t.id);
        if (it == level.end()) continue;
        TraitScore ts;
        ts.trait = t;
        ts.percent = round1(it->second);
        out.traits.push_back(ts);
    }
    std::stable_sort(out.traits.begin(), out.traits.end(), [](const TraitScore& a, const TraitScore& b) {
        if (a.percent != b.percent) return a.percent > b.percent;
        return a.trait.id < b.trait.id;
    });
    for (std::size_t i = 0; i < out.traits.size(); ++i) out.traits[i].rank = static_cast<int>(i) + 1;

    // ---- 2) e 3) afinidade por area + explicacao ----
    std::unordered_map<int, const Trait*> traitById;
    for (const Trait& t : model.traits) traitById[t.id] = &t;

    for (const ProfessionalArea& area : model.areas) {
        auto prof = model.areaTraitWeights.find(area.id);
        double sumW = 0, sum = 0;
        struct Contribution { const Trait* trait; double weight; double level; };
        std::vector<Contribution> contribs;
        if (prof != model.areaTraitWeights.end()) {
            for (const auto& [traitId, w] : prof->second) {
                auto lv = level.find(traitId);
                if (lv == level.end()) continue;
                sumW += w;
                sum += w * lv->second;
                contribs.push_back({traitById[traitId], static_cast<double>(w), lv->second});
            }
        }
        AreaScore as;
        as.area = area;
        double affinity = sumW > 0 ? sum / sumW : 0.0;
        as.percent = round1(affinity);

        std::vector<Contribution> strong, weak;
        for (const auto& c : contribs) {
            if (c.level >= kStrongLevel) strong.push_back(c);
            if (c.weight >= 4 && c.level < kWeakLevel) weak.push_back(c);
        }
        auto byImportance = [](const Contribution& a, const Contribution& b) {
            double ca = a.weight * a.level, cb = b.weight * b.level;
            if (ca != cb) return ca > cb;
            return a.trait->id < b.trait->id;
        };
        std::sort(strong.begin(), strong.end(), byImportance);
        std::sort(weak.begin(), weak.end(), [](const Contribution& a, const Contribution& b) {
            if (a.weight != b.weight) return a.weight > b.weight;
            return a.trait->id < b.trait->id;
        });

        std::vector<std::string> names;
        for (std::size_t i = 0; i < strong.size() && i < 3; ++i) names.push_back(lowerFirst(strong[i].trait->name));
        if (!names.empty()) {
            as.explanation = "Suas respostas indicaram forte presença de " + joinNames(names) +
                             ", características muito valorizadas em " + area.name + ".";
        } else {
            as.explanation = "Nenhuma característica central de " + area.name +
                             " apareceu de forma muito forte nas suas respostas, então a compatibilidade é moderada ou baixa.";
        }
        std::vector<std::string> weakNames;
        for (std::size_t i = 0; i < weak.size() && i < 2; ++i) weakNames.push_back(lowerFirst(weak[i].trait->name));
        if (!weakNames.empty())
            as.explanation += " Aspectos importantes da área que apareceram menos: " + joinNames(weakNames) + ".";

        out.areas.push_back(std::move(as));
    }
    std::stable_sort(out.areas.begin(), out.areas.end(), [](const AreaScore& a, const AreaScore& b) {
        if (a.percent != b.percent) return a.percent > b.percent;
        return a.area.id < b.area.id;
    });
    for (std::size_t i = 0; i < out.areas.size(); ++i) out.areas[i].rank = static_cast<int>(i) + 1;

    // ---- 4) profissoes ----
    std::unordered_map<int, double> areaAffinity;
    for (const auto& a : out.areas) areaAffinity[a.area.id] = a.percent;

    for (const Profession& p : catalog) {
        double best = areaAffinity.count(p.areaId) ? areaAffinity[p.areaId] : 0.0;
        for (const auto& r : p.relatedAreas) {
            auto it = areaAffinity.find(r.id);
            if (it != areaAffinity.end()) best = std::max(best, it->second * kRelatedFactor);
        }
        ProfessionMatch m;
        m.professionId = p.id;
        m.name = p.name;
        m.areaName = p.areaName;
        m.percent = std::round(best * 10.0) / 10.0;
        out.professions.push_back(m);
    }
    std::stable_sort(out.professions.begin(), out.professions.end(), [](const ProfessionMatch& a, const ProfessionMatch& b) {
        if (a.percent != b.percent) return a.percent > b.percent;
        return a.professionId < b.professionId;
    });
    if (out.professions.size() > static_cast<std::size_t>(kMaxProfessions)) out.professions.resize(kMaxProfessions);
    for (std::size_t i = 0; i < out.professions.size(); ++i) out.professions[i].rank = static_cast<int>(i) + 1;

    return out;
}
} // namespace rota
