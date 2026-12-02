#include "services/ResultService.h"
#include "utils/HttpError.h"

namespace rota {
VocationalResult ResultService::getById(long long userId, long long resultId) {
    auto c = db_.acquire();
    auto r = results_.findById(c, resultId, userId);
    if (!r) throw HttpError::notFound("Resultado não encontrado.");   // 404 tambem para resultados de outros usuarios
    return *r;
}

VocationalResult ResultService::getByResponse(long long userId, long long responseId) {
    auto c = db_.acquire();
    auto r = results_.findByResponseId(c, responseId, userId);
    if (!r) throw HttpError::notFound("Este questionário ainda não possui resultado.");
    return *r;
}

std::vector<ResultSummary> ResultService::history(long long userId) {
    auto c = db_.acquire();
    return results_.history(c, userId);
}
} // namespace rota
