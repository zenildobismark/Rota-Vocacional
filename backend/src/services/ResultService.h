#pragma once
#include "config/database.h"
#include "repositories/ResultRepository.h"

namespace rota {
class ResultService {
public:
    ResultService(Database& db, ResultRepository& results) : db_(db), results_(results) {}
    VocationalResult getById(long long userId, long long resultId);
    VocationalResult getByResponse(long long userId, long long responseId);
    std::vector<ResultSummary> history(long long userId);
private:
    Database& db_;
    ResultRepository& results_;
};
} // namespace rota
