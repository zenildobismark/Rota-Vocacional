#include "dtos/ResponseDtos.h"
#include "services/VocationalAffinityService.h"
#include "utils/TimeUtils.h"

namespace rota::dto {

static json optionalString(const std::optional<std::string>& v) { return v ? json(*v) : json(nullptr); }

json toJson(const User& u) {
    return {{"id", u.id}, {"name", u.name}, {"email", u.email}, {"birthDate", optionalString(u.birthDate)},
            {"city", optionalString(u.city)}, {"educationLevel", optionalString(u.educationLevel)},
            {"createdAt", toIsoUtc(u.createdAt)}};
}

json toJson(const ProfessionalArea& a) {
    return {{"id", a.id}, {"slug", a.slug}, {"name", a.name}, {"description", a.description}, {"icon", a.icon}, {"color", a.color}};
}

json toJson(const Question& q) {
    json opts = json::array();
    for (const auto& o : q.options) opts.push_back({{"id", o.id}, {"code", o.code}, {"label", o.label}});
    return {{"id", q.id}, {"code", q.code}, {"step", q.stepNumber}, {"stepTitle", q.stepTitle},
            {"stepDescription", q.stepDescription}, {"text", q.text}, {"required", q.required}, {"options", opts}};
}

json toJson(const Questionnaire& q) {
    return {{"id", q.id}, {"code", q.code}, {"title", q.title}, {"description", q.description}, {"version", q.version}};
}

json toJson(const QuestionnaireResponse& r) {
    return {{"id", r.id}, {"questionnaireId", r.questionnaireId}, {"status", r.status},
            {"startedAt", toIsoUtc(r.startedAt)}, {"updatedAt", toIsoUtc(r.updatedAt)},
            {"completedAt", r.completedAt.empty() ? json(nullptr) : json(toIsoUtc(r.completedAt))},
            {"answeredCount", r.answeredCount}, {"resultId", r.resultId == 0 ? json(nullptr) : json(r.resultId)}};
}

json toProfessionSummary(const Profession& p) {
    return {{"id", p.id}, {"slug", p.slug}, {"name", p.name}, {"description", p.description},
            {"area", {{"id", p.areaId}, {"slug", p.areaSlug}, {"name", p.areaName}}}};
}

json toJson(const Profession& p) {
    json j = toProfessionSummary(p);
    j["activities"] = p.activities;
    j["skills"] = p.skills;
    j["education"] = p.education;
    j["workPossibilities"] = p.workPossibilities;
    json rel = json::array();
    for (const auto& a : p.relatedAreas) rel.push_back(toJson(a));
    j["relatedAreas"] = rel;
    return j;
}

json toJson(const AreaScore& a) {
    json j = toJson(a.area);
    j["rank"] = a.rank;
    j["percent"] = a.percent;
    j["explanation"] = a.explanation;
    return j;
}

json toJson(const VocationalResult& r) {
    json top = json::array(), others = json::array(), all = json::array();
    for (const auto& a : r.outcome.areas) {
        all.push_back(toJson(a));
        if (a.rank <= VocationalAffinityService::kTopAreas) top.push_back(toJson(a));
        else if (a.rank <= VocationalAffinityService::kTopAreas + 3) others.push_back(toJson(a));
    }
    json traits = json::array(), interests = json::array(), skills = json::array();
    for (const auto& t : r.outcome.traits) {
        json tj = {{"id", t.trait.id}, {"slug", t.trait.slug}, {"name", t.trait.name}, {"kind", t.trait.kind},
                   {"description", t.trait.description}, {"rank", t.rank}, {"percent", t.percent}};
        traits.push_back(tj);
        if (t.trait.kind == "interesse" && interests.size() < 3) interests.push_back(tj);
        if (t.trait.kind == "habilidade" && skills.size() < 3) skills.push_back(tj);
    }
    json profs = json::array();
    for (const auto& p : r.outcome.professions)
        profs.push_back({{"id", p.professionId}, {"name", p.name}, {"areaName", p.areaName}, {"rank", p.rank}, {"percent", p.percent}});

    return {{"id", r.id}, {"questionnaireResponseId", r.responseId}, {"createdAt", toIsoUtc(r.createdAt)},
            {"disclaimer", VocationalAffinityService::kDisclaimer},
            {"topAreas", top}, {"otherAreas", others}, {"allAreas", all},
            {"traits", traits}, {"dominantInterests", interests}, {"dominantSkills", skills},
            {"professions", profs}};
}

json toJson(const ResultSummary& s) {
    json top = json::array();
    for (const auto& a : s.topAreas) top.push_back(toJson(a));
    return {{"resultId", s.resultId}, {"questionnaireResponseId", s.responseId}, {"createdAt", toIsoUtc(s.createdAt)}, {"topAreas", top}};
}
} // namespace rota::dto
