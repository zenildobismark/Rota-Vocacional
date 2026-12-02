#include "repositories/QuestionnaireRepository.h"
#include <map>

namespace rota {
namespace {
const char* kResponseSelect =
    "SELECT r.id, r.user_id, r.questionnaire_id, r.status, r.started_at, r.updated_at, r.completed_at, "
    "(SELECT COUNT(*) FROM answers a WHERE a.response_id = r.id) AS answered_count, "
    "(SELECT vr.id FROM vocational_results vr WHERE vr.response_id = r.id) AS result_id "
    "FROM questionnaire_responses r ";

QuestionnaireResponse mapResponse(const Row& r) {
    QuestionnaireResponse q;
    q.id = r.i64("id");
    q.userId = r.i64("user_id");
    q.questionnaireId = r.i32("questionnaire_id");
    q.status = r.str("status");
    q.startedAt = r.str("started_at");
    q.updatedAt = r.str("updated_at");
    q.completedAt = r.str("completed_at");
    q.answeredCount = r.i32("answered_count");
    q.resultId = r.isNull("result_id") ? 0 : r.i64("result_id");
    return q;
}
} // namespace

std::optional<Questionnaire> QuestionnaireRepository::findActive(Connection& c) const {
    auto rs = c.query("SELECT id, code, title, description, version FROM questionnaires WHERE is_active = 1 "
                      "ORDER BY version DESC, id DESC LIMIT 1");
    if (rs.rows.empty()) return std::nullopt;
    const Row& r = rs.rows[0];
    return Questionnaire{r.i32("id"), r.str("code"), r.str("title"), r.str("description"), r.i32("version")};
}

std::vector<Question> QuestionnaireRepository::listQuestions(Connection& c, int questionnaireId) const {
    auto qs = c.query("SELECT id, code, step_number, step_title, step_description, text, is_required FROM questions "
                      "WHERE questionnaire_id = ? AND is_active = 1 ORDER BY step_number, display_order, id", {questionnaireId});
    std::vector<Question> out;
    std::map<int, std::size_t> index;
    for (const Row& r : qs.rows) {
        Question q;
        q.id = r.i32("id");
        q.code = r.str("code");
        q.stepNumber = r.i32("step_number");
        q.stepTitle = r.str("step_title");
        q.stepDescription = r.str("step_description");
        q.text = r.str("text");
        q.required = r.i32("is_required") != 0;
        index[q.id] = out.size();
        out.push_back(std::move(q));
    }
    auto os = c.query("SELECT o.id, o.question_id, o.code, o.label FROM question_options o "
                      "JOIN questions q ON q.id = o.question_id WHERE q.questionnaire_id = ? AND q.is_active = 1 "
                      "ORDER BY o.question_id, o.display_order, o.id", {questionnaireId});
    for (const Row& r : os.rows) {
        auto it = index.find(r.i32("question_id"));
        if (it != index.end()) out[it->second].options.push_back({r.i32("id"), r.str("code"), r.str("label")});
    }
    return out;
}

std::optional<QuestionnaireResponse> QuestionnaireRepository::findResponse(Connection& c, long long responseId, long long userId) const {
    // O filtro por user_id garante que cada usuario so acessa as proprias tentativas.
    auto rs = c.query(std::string(kResponseSelect) + "WHERE r.id = ? AND r.user_id = ?", {responseId, userId});
    if (rs.rows.empty()) return std::nullopt;
    return mapResponse(rs.rows[0]);
}

std::optional<QuestionnaireResponse> QuestionnaireRepository::findInProgress(Connection& c, long long userId, int questionnaireId) const {
    auto rs = c.query(std::string(kResponseSelect) +
                      "WHERE r.user_id = ? AND r.questionnaire_id = ? AND r.status = 'in_progress' ORDER BY r.id DESC LIMIT 1",
                      {userId, questionnaireId});
    if (rs.rows.empty()) return std::nullopt;
    return mapResponse(rs.rows[0]);
}

std::vector<QuestionnaireResponse> QuestionnaireRepository::listResponses(Connection& c, long long userId) const {
    auto rs = c.query(std::string(kResponseSelect) + "WHERE r.user_id = ? ORDER BY r.started_at DESC, r.id DESC", {userId});
    std::vector<QuestionnaireResponse> out;
    for (const Row& r : rs.rows) out.push_back(mapResponse(r));
    return out;
}

long long QuestionnaireRepository::createResponse(Connection& c, long long userId, int questionnaireId) const {
    return static_cast<long long>(
        c.query("INSERT INTO questionnaire_responses (user_id, questionnaire_id) VALUES (?, ?)", {userId, questionnaireId}).insertId);
}

void QuestionnaireRepository::touchResponse(Connection& c, long long responseId) const {
    c.query("UPDATE questionnaire_responses SET updated_at = UTC_TIMESTAMP() WHERE id = ?", {responseId});
}

bool QuestionnaireRepository::markCompleted(Connection& c, long long responseId) const {
    return c.query("UPDATE questionnaire_responses SET status = 'completed', completed_at = UTC_TIMESTAMP() "
                   "WHERE id = ? AND status = 'in_progress'", {responseId}).affectedRows == 1;
}
} // namespace rota
