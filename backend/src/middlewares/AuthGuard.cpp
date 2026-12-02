#include "middlewares/AuthGuard.h"

namespace rota {
AuthContext AuthGuard::require(const crow::request& req) const {
    std::string header = req.get_header_value("Authorization");
    static const std::string prefix = "Bearer ";
    if (header.size() <= prefix.size() || header.compare(0, prefix.size(), prefix) != 0)
        throw HttpError::unauthorized();
    return auth_.authenticate(header.substr(prefix.size()));
}
} // namespace rota
