#include "services/ProfessionService.h"
#include "utils/HttpError.h"
#include "utils/Validation.h"

namespace rota {
ProfessionPage ProfessionService::search(const std::optional<std::string>& query, const std::optional<int>& areaId, int page, int pageSize) {
    if (page < 1) throw HttpError::validation({{"page", "A página deve ser maior ou igual a 1."}});
    if (pageSize < 1 || pageSize > 100) throw HttpError::validation({{"pageSize", "O tamanho da página deve estar entre 1 e 100."}});
    ProfessionFilter f;
    if (query) {
        std::string q = trim(*query);
        if (utf8Length(q) > 100) throw HttpError::validation({{"q", "A busca deve ter no máximo 100 caracteres."}});
        if (!q.empty()) f.search = q;
    }
    f.areaId = areaId;
    f.limit = pageSize;
    f.offset = (page - 1) * pageSize;

    auto c = db_.acquire();
    ProfessionPage out;
    out.total = repo_.count(c, f);
    out.items = repo_.list(c, f);
    out.page = page;
    out.pageSize = pageSize;
    return out;
}

Profession ProfessionService::get(int id) {
    auto c = db_.acquire();
    auto p = repo_.findById(c, id);
    if (!p) throw HttpError::notFound("Profissão não encontrada.");
    return *p;
}

std::vector<ProfessionalArea> ProfessionService::areas() {
    auto c = db_.acquire();
    return repo_.listAreas(c);
}
} // namespace rota
