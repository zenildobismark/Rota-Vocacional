// Configuracao da aplicacao: le o arquivo .env e as variaveis de ambiente.
#pragma once
#include <string>

namespace rota {
struct AppConfig {
    std::string dbHost = "127.0.0.1";
    unsigned dbPort = 3306;
    std::string dbUser = "root";
    std::string dbPassword;
    std::string dbName = "rota_vocacional";
    int dbPoolSize = 4;

    std::string bindAddress = "127.0.0.1";
    unsigned short serverPort = 8080;
    std::string corsOrigin = "http://localhost:5500";
    std::string frontendDir;           // se preenchido, o servidor C++ tambem serve o frontend
    std::string frontendUrl = "http://localhost:8080";

    std::string jwtSecret;
    int jwtExpiresMinutes = 120;
    int passwordResetMinutes = 30;
};

// Ordem de prioridade: variavel de ambiente > arquivo .env > valor padrao.
// Lanca std::runtime_error se uma configuracao obrigatoria estiver invalida.
AppConfig loadConfig(const std::string& envFilePath);
} // namespace rota
