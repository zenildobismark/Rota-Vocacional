#include "utils/Env.h"
#include <cstdlib>
#include <fstream>
#include <map>
#include <stdexcept>

namespace rota {
namespace {
std::string trimStr(const std::string& s) {
    const char* ws = " \t\r\n";
    auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

std::map<std::string, std::string> readEnvFile(const std::string& path) {
    std::map<std::string, std::string> out;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        line = trimStr(line);
        if (line.empty() || line[0] == '#') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = trimStr(line.substr(0, eq));
        std::string val = trimStr(line.substr(eq + 1));
        if (val.size() >= 2 && ((val.front() == '"' && val.back() == '"') || (val.front() == '\'' && val.back() == '\'')))
            val = val.substr(1, val.size() - 2);
        out[key] = val;
    }
    return out;
}
} // namespace

AppConfig loadConfig(const std::string& envFilePath) {
    auto file = readEnvFile(envFilePath);
    auto get = [&](const std::string& key, const std::string& def) {
        if (const char* v = std::getenv(key.c_str())) { if (*v) return std::string(v); }
        auto it = file.find(key);
        return (it != file.end() && !it->second.empty()) ? it->second : def;
    };
    auto toInt = [](const std::string& key, const std::string& v) {
        try { return std::stoi(v); } catch (...) { throw std::runtime_error("Valor numérico inválido em " + key + ": " + v); }
    };

    AppConfig c;
    c.dbHost = get("DB_HOST", c.dbHost);
    c.dbPort = static_cast<unsigned>(toInt("DB_PORT", get("DB_PORT", "3306")));
    c.dbUser = get("DB_USER", c.dbUser);
    c.dbPassword = get("DB_PASSWORD", "");
    c.dbName = get("DB_NAME", c.dbName);
    c.dbPoolSize = toInt("DB_POOL_SIZE", get("DB_POOL_SIZE", "4"));
    c.bindAddress = get("BIND_ADDRESS", c.bindAddress);
    c.serverPort = static_cast<unsigned short>(toInt("SERVER_PORT", get("SERVER_PORT", "8080")));
    c.corsOrigin = get("CORS_ORIGIN", c.corsOrigin);
    c.frontendDir = get("FRONTEND_DIR", "");
    c.frontendUrl = get("FRONTEND_URL", c.frontendUrl);
    c.jwtSecret = get("JWT_SECRET", "");
    c.jwtExpiresMinutes = toInt("JWT_EXPIRES_MINUTES", get("JWT_EXPIRES_MINUTES", "120"));
    c.passwordResetMinutes = toInt("PASSWORD_RESET_MINUTES", get("PASSWORD_RESET_MINUTES", "30"));

    if (c.jwtSecret.size() < 32)
        throw std::runtime_error("JWT_SECRET ausente ou curto demais (mínimo de 32 caracteres). Configure o arquivo .env.");
    if (c.dbPoolSize < 1 || c.dbPoolSize > 64) throw std::runtime_error("DB_POOL_SIZE deve estar entre 1 e 64.");
    return c;
}
} // namespace rota
