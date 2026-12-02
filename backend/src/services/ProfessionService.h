#pragma once
#include "config/database.h"
#include "repositories/ProfessionRepository.h"

namespace rota {
struct ProfessionPage {
    std::vector<Profession> items;
    int total = 0, page = 1, pageSize = 0;
};

class ProfessionService {
public:
    ProfessionService(Database& db, ProfessionRepository& repo) : db_(db), repo_(repo) {}
    ProfessionPage search(const std::optional<std::string>& query, const std::optional<int>& areaId, int page, int pageSize);
    Profession get(int id);
    std::vector<ProfessionalArea> areas();
private:
    Database& db_;
    ProfessionRepository& repo_;
};
} // namespace rota
