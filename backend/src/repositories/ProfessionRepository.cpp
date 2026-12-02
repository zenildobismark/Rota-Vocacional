#include "repositories/ProfessionRepository.h"
#include <map>

namespace rota {
namespace {
const char* kSelect =
    "SELECT p.id, p.slug, p.name, p.description, p.area_id, a.name AS area_name, a.slug AS area_slug, "
    "p.activities, p.skills, p.education, p.work_possibilities "
    "FROM professions p JOIN professional_areas a ON a.id = p.area_id ";

nlohmann::json parseArray(const std::string& s) {
    auto j = nlohmann::json::parse(s, nullptr, false);
    return j.is_array() ? j : nlohmann::json::array();
}

Profession mapProfession(const Row& r) {
    Profession p;
    p.id = r.i32("id");
    p.slug = r.str("slug");
    p.name = r.str("name");
    p.description = r.str("description");
    p.areaId = r.i32("area_id");
    p.areaName = r.str("area_name");
    p.areaSlug = r.str("area_slug");
    p.activities = parseArray(r.str("activities"));
    p.skills = parseArray(r.str("skills"));
    p.education = r.str("education");
    p.workPossibilities = parseArray(r.str("work_possibilities"));
    return p;
}

// Monta WHERE a partir do filtro. Os valores SEMPRE vao como parametros.
std::string buildWhere(const ProfessionFilter& f, std::vector<Param>& params) {
    std::string where = "WHERE 1=1 ";
    if (f.search && !f.search->empty()) {
        std::string escaped;
        for (char ch : *f.search) {                    // escapa curingas do LIKE
            if (ch == '%' || ch == '_' || ch == '\\') escaped += '\\';
            escaped += ch;
        }
        where += "AND p.name LIKE ? ";
        params.push_back("%" + escaped + "%");
    }
    if (f.areaId) {
        where += "AND p.area_id = ? ";
        params.push_back(*f.areaId);
    }
    return where;
}
} // namespace

std::vector<ProfessionalArea> ProfessionRepository::listAreas(Connection& c) const {
    std::vector<ProfessionalArea> out;
    for (const Row& r : c.query("SELECT id, slug, name, description, icon, color FROM professional_areas ORDER BY display_order, id").rows)
        out.push_back({r.i32("id"), r.str("slug"), r.str("name"), r.str("description"), r.str("icon"), r.str("color")});
    return out;
}

void ProfessionRepository::loadRelatedAreas(Connection& c, std::vector<Profession>& professions) const {
    if (professions.empty()) return;
    std::string in;
    std::vector<Param> params;
    std::map<int, std::size_t> index;
    for (std::size_t i = 0; i < professions.size(); ++i) {
        in += (i ? ",?" : "?");
        params.push_back(professions[i].id);
        index[professions[i].id] = i;
    }
    auto rs = c.query("SELECT pra.profession_id, a.id, a.slug, a.name, a.description, a.icon, a.color "
                      "FROM profession_related_areas pra JOIN professional_areas a ON a.id = pra.area_id "
                      "WHERE pra.profession_id IN (" + in + ") ORDER BY a.display_order, a.id", params);
    for (const Row& r : rs.rows) {
        auto it = index.find(r.i32("profession_id"));
        if (it != index.end())
            professions[it->second].relatedAreas.push_back(
                {r.i32("id"), r.str("slug"), r.str("name"), r.str("description"), r.str("icon"), r.str("color")});
    }
}

std::vector<Profession> ProfessionRepository::list(Connection& c, const ProfessionFilter& f) const {
    std::vector<Param> params;
    std::string sql = std::string(kSelect) + buildWhere(f, params) + "ORDER BY p.name LIMIT ? OFFSET ?";
    params.push_back(f.limit);
    params.push_back(f.offset);
    std::vector<Profession> out;
    for (const Row& r : c.query(sql, params).rows) out.push_back(mapProfession(r));
    loadRelatedAreas(c, out);
    return out;
}

int ProfessionRepository::count(Connection& c, const ProfessionFilter& f) const {
    std::vector<Param> params;
    std::string sql = "SELECT COUNT(*) AS total FROM professions p " + buildWhere(f, params);
    return c.query(sql, params).rows.at(0).i32("total");
}

std::optional<Profession> ProfessionRepository::findById(Connection& c, int id) const {
    auto rs = c.query(std::string(kSelect) + "WHERE p.id = ?", {id});
    if (rs.rows.empty()) return std::nullopt;
    std::vector<Profession> v{mapProfession(rs.rows[0])};
    loadRelatedAreas(c, v);
    return v[0];
}

std::vector<Profession> ProfessionRepository::listAll(Connection& c) const {
    std::vector<Profession> out;
    for (const Row& r : c.query(std::string(kSelect) + "ORDER BY p.id").rows) out.push_back(mapProfession(r));
    loadRelatedAreas(c, out);
    return out;
}
} // namespace rota
