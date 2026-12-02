#pragma once
#include "config/database.h"
#include "models/Profession.h"

namespace rota {
struct ProfessionFilter {
    std::optional<std::string> search;     // trecho do nome
    std::optional<int> areaId;
    int limit = 100;
    int offset = 0;
};

class ProfessionRepository {
public:
    std::vector<ProfessionalArea> listAreas(Connection& c) const;
    std::vector<Profession> list(Connection& c, const ProfessionFilter& filter) const;
    int count(Connection& c, const ProfessionFilter& filter) const;
    std::optional<Profession> findById(Connection& c, int id) const;
    std::vector<Profession> listAll(Connection& c) const;     // usado pelo calculo de afinidade
private:
    void loadRelatedAreas(Connection& c, std::vector<Profession>& professions) const;
};
} // namespace rota
