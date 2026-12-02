#pragma once
#include "config/database.h"
#include "models/VocationalResult.h"

namespace rota {
class ResultRepository {
public:
    // Grava o resultado completo (areas, caracteristicas e profissoes). Use dentro de uma transacao.
    long long save(Connection& c, long long userId, long long responseId, const AffinityOutcome& outcome) const;
    // Todas as consultas filtram por userId: ninguem le o resultado de outra pessoa.
    std::optional<VocationalResult> findById(Connection& c, long long resultId, long long userId) const;
    std::optional<VocationalResult> findByResponseId(Connection& c, long long responseId, long long userId) const;
    std::vector<ResultSummary> history(Connection& c, long long userId) const;
private:
    std::optional<VocationalResult> load(Connection& c, const std::string& whereClause, long long key, long long userId) const;
};
} // namespace rota
