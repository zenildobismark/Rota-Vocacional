#include "repositories/AffinityRepository.h"

namespace rota {
AffinityModel AffinityRepository::loadModel(Connection& c, int questionnaireId) const {
    AffinityModel m;
    for (const Row& r : c.query("SELECT id, slug, name, kind, description FROM traits ORDER BY id").rows)
        m.traits.push_back({r.i32("id"), r.str("slug"), r.str("name"), r.str("kind"), r.str("description")});

    for (const Row& r : c.query("SELECT id, slug, name, description, icon, color FROM professional_areas ORDER BY display_order, id").rows)
        m.areas.push_back({r.i32("id"), r.str("slug"), r.str("name"), r.str("description"), r.str("icon"), r.str("color")});

    for (const Row& r : c.query("SELECT area_id, trait_id, weight FROM area_traits").rows)
        m.areaTraitWeights[r.i32("area_id")][r.i32("trait_id")] = r.i32("weight");

    for (const Row& r : c.query("SELECT o.id AS option_id, o.question_id FROM question_options o "
                                "JOIN questions q ON q.id = o.question_id WHERE q.questionnaire_id = ? AND q.is_active = 1",
                                {questionnaireId}).rows)
        m.questionOptions[r.i32("question_id")].push_back(r.i32("option_id"));

    for (const Row& r : c.query("SELECT ot.option_id, ot.trait_id, ot.weight FROM option_traits ot "
                                "JOIN question_options o ON o.id = ot.option_id JOIN questions q ON q.id = o.question_id "
                                "WHERE q.questionnaire_id = ?", {questionnaireId}).rows)
        m.optionTraitWeights[r.i32("option_id")][r.i32("trait_id")] = r.i32("weight");
    return m;
}
} // namespace rota
