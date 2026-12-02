// Carrega do banco os dados de configuracao usados pelo calculo de afinidade.
#pragma once
#include "config/database.h"
#include "services/VocationalAffinityService.h"

namespace rota {
class AffinityRepository {
public:
    AffinityModel loadModel(Connection& c, int questionnaireId) const;
};
} // namespace rota
