#pragma once
#include <optional>
#include <string>

namespace rota {
struct User {
    long long id = 0;
    std::string name;
    std::string email;
    std::string passwordHash;
    std::optional<std::string> birthDate;       // AAAA-MM-DD
    std::optional<std::string> city;
    std::optional<std::string> educationLevel;
    std::string createdAt;
};
} // namespace rota
