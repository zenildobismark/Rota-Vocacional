#include "repositories/AnswerRepository.h"

namespace rota {
std::vector<Answer> AnswerRepository::listByResponse(Connection& c, long long responseId) const {
    auto rs = c.query("SELECT question_id, option_id FROM answers WHERE response_id = ? ORDER BY question_id", {responseId});
    std::vector<Answer> out;
    for (const Row& r : rs.rows) out.push_back({r.i32("question_id"), r.i32("option_id")});
    return out;
}

void AnswerRepository::upsert(Connection& c, long long responseId, int questionId, int optionId) const {
    c.query("INSERT INTO answers (response_id, question_id, option_id) VALUES (?, ?, ?) "
            "ON DUPLICATE KEY UPDATE option_id = VALUES(option_id), answered_at = UTC_TIMESTAMP()",
            {responseId, questionId, optionId});
}
} // namespace rota
