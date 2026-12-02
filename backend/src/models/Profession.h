#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace rota {
struct ProfessionalArea {
    int id = 0;
    std::string slug;
    std::string name;
    std::string description;
    std::string icon;
    std::string color;
};

struct Trait {
    int id = 0;
    std::string slug;
    std::string name;
    std::string kind;            // interesse | habilidade
    std::string description;
};

struct Profession {
    int id = 0;
    std::string slug;
    std::string name;
    std::string description;
    int areaId = 0;
    std::string areaName;
    std::string areaSlug;
    nlohmann::json activities = nlohmann::json::array();
    nlohmann::json skills = nlohmann::json::array();
    std::string education;
    nlohmann::json workPossibilities = nlohmann::json::array();
    std::vector<ProfessionalArea> relatedAreas;     // areas de afinidade secundarias
};
} // namespace rota
