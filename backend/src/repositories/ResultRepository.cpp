#include "repositories/ResultRepository.h"
#include <cstdio>
#include <map>

namespace rota {
namespace {
std::string fmt1(double v) {   // DECIMAL(5,1)
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", v);
    return buf;
}
} // namespace

long long ResultRepository::save(Connection& c, long long userId, long long responseId, const AffinityOutcome& o) const {
    long long id = static_cast<long long>(
        c.query("INSERT INTO vocational_results (response_id, user_id) VALUES (?, ?)", {responseId, userId}).insertId);
    for (const auto& a : o.areas)
        c.query("INSERT INTO result_areas (result_id, area_id, rank_position, score_percent, explanation) VALUES (?, ?, ?, ?, ?)",
                {id, a.area.id, a.rank, fmt1(a.percent), a.explanation});
    for (const auto& t : o.traits)
        c.query("INSERT INTO result_traits (result_id, trait_id, rank_position, score_percent) VALUES (?, ?, ?, ?)",
                {id, t.trait.id, t.rank, fmt1(t.percent)});
    for (const auto& p : o.professions)
        c.query("INSERT INTO result_professions (result_id, profession_id, rank_position, score_percent) VALUES (?, ?, ?, ?)",
                {id, p.professionId, p.rank, fmt1(p.percent)});
    return id;
}

std::optional<VocationalResult> ResultRepository::load(Connection& c, const std::string& whereClause, long long key, long long userId) const {
    auto head = c.query("SELECT id, response_id, user_id, created_at FROM vocational_results WHERE " + whereClause + " AND user_id = ?",
                        {key, userId});
    if (head.rows.empty()) return std::nullopt;
    VocationalResult res;
    res.id = head.rows[0].i64("id");
    res.responseId = head.rows[0].i64("response_id");
    res.userId = head.rows[0].i64("user_id");
    res.createdAt = head.rows[0].str("created_at");

    for (const Row& r : c.query("SELECT a.id, a.slug, a.name, a.description, a.icon, a.color, ra.rank_position, ra.score_percent, ra.explanation "
                                "FROM result_areas ra JOIN professional_areas a ON a.id = ra.area_id "
                                "WHERE ra.result_id = ? ORDER BY ra.rank_position", {res.id}).rows) {
        AreaScore s;
        s.area = {r.i32("id"), r.str("slug"), r.str("name"), r.str("description"), r.str("icon"), r.str("color")};
        s.rank = r.i32("rank_position");
        s.percent = r.dbl("score_percent");
        s.explanation = r.str("explanation");
        res.outcome.areas.push_back(std::move(s));
    }
    for (const Row& r : c.query("SELECT t.id, t.slug, t.name, t.kind, t.description, rt.rank_position, rt.score_percent "
                                "FROM result_traits rt JOIN traits t ON t.id = rt.trait_id "
                                "WHERE rt.result_id = ? ORDER BY rt.rank_position", {res.id}).rows) {
        TraitScore s;
        s.trait = {r.i32("id"), r.str("slug"), r.str("name"), r.str("kind"), r.str("description")};
        s.rank = r.i32("rank_position");
        s.percent = r.dbl("score_percent");
        res.outcome.traits.push_back(std::move(s));
    }
    for (const Row& r : c.query("SELECT p.id, p.name, a.name AS area_name, rp.rank_position, rp.score_percent "
                                "FROM result_professions rp JOIN professions p ON p.id = rp.profession_id "
                                "JOIN professional_areas a ON a.id = p.area_id "
                                "WHERE rp.result_id = ? ORDER BY rp.rank_position", {res.id}).rows) {
        ProfessionMatch m;
        m.professionId = r.i32("id");
        m.name = r.str("name");
        m.areaName = r.str("area_name");
        m.rank = r.i32("rank_position");
        m.percent = r.dbl("score_percent");
        res.outcome.professions.push_back(std::move(m));
    }
    return res;
}

std::optional<VocationalResult> ResultRepository::findById(Connection& c, long long resultId, long long userId) const {
    return load(c, "id = ?", resultId, userId);
}

std::optional<VocationalResult> ResultRepository::findByResponseId(Connection& c, long long responseId, long long userId) const {
    return load(c, "response_id = ?", responseId, userId);
}

std::vector<ResultSummary> ResultRepository::history(Connection& c, long long userId) const {
    std::vector<ResultSummary> out;
    std::map<long long, std::size_t> index;
    for (const Row& r : c.query("SELECT id, response_id, created_at FROM vocational_results WHERE user_id = ? "
                                "ORDER BY created_at DESC, id DESC", {userId}).rows) {
        ResultSummary s;
        s.resultId = r.i64("id");
        s.responseId = r.i64("response_id");
        s.createdAt = r.str("created_at");
        index[s.resultId] = out.size();
        out.push_back(std::move(s));
    }
    for (const Row& r : c.query("SELECT ra.result_id, a.id, a.slug, a.name, a.description, a.icon, a.color, ra.rank_position, "
                                "ra.score_percent, ra.explanation FROM result_areas ra "
                                "JOIN professional_areas a ON a.id = ra.area_id "
                                "JOIN vocational_results vr ON vr.id = ra.result_id "
                                "WHERE vr.user_id = ? AND ra.rank_position <= 3 ORDER BY ra.result_id, ra.rank_position", {userId}).rows) {
        auto it = index.find(r.i64("result_id"));
        if (it == index.end()) continue;
        AreaScore s;
        s.area = {r.i32("id"), r.str("slug"), r.str("name"), r.str("description"), r.str("icon"), r.str("color")};
        s.rank = r.i32("rank_position");
        s.percent = r.dbl("score_percent");
        s.explanation = r.str("explanation");
        out[it->second].topAreas.push_back(std::move(s));
    }
    return out;
}
} // namespace rota
