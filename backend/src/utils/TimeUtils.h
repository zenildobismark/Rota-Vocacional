#pragma once
#include <string>

namespace rota {
// "2026-11-24 10:30:00" (MySQL, em UTC) -> "2026-11-24T10:30:00Z"
inline std::string toIsoUtc(const std::string& mysqlDateTime) {
    if (mysqlDateTime.size() < 19) return mysqlDateTime;
    std::string s = mysqlDateTime.substr(0, 19);
    s[10] = 'T';
    return s + "Z";
}
} // namespace rota
