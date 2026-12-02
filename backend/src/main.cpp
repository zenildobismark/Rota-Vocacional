// Rota Vocacional - ponto de entrada do servidor.
// Monta as dependencias (repositories -> services -> controllers) e inicia a API REST (Crow).
#include "config/database.h"
#include "repositories/AffinityRepository.h"
#include "repositories/AnswerRepository.h"
#include "repositories/ProfessionRepository.h"
#include "repositories/QuestionnaireRepository.h"
#include "repositories/ResultRepository.h"
#include "repositories/UserRepository.h"
#include "routes/Routes.h"
#include "services/AuthService.h"
#include "services/EmailSender.h"
#include "services/ProfessionService.h"
#include "services/QuestionnaireService.h"
#include "services/ResultService.h"
#include "services/UserService.h"
#include "services/VocationalAffinityService.h"
#include "utils/Crypto.h"
#include "utils/Env.h"
#include <iostream>

int main(int argc, char** argv) {
    using namespace rota;
    try {
        std::string envPath = argc > 1 ? argv[1] : ".env";
        AppConfig cfg = loadConfig(envPath);
        crypto::init();

        Database db(cfg);
        db.ping();   // falha cedo se o MySQL/credenciais estiverem errados
        std::cout << "Conexão com o MySQL OK (" << cfg.dbHost << ":" << cfg.dbPort << "/" << cfg.dbName << ")" << std::endl;

        // Repositories (acesso ao banco)
        UserRepository userRepo;
        QuestionnaireRepository questionnaireRepo;
        AnswerRepository answerRepo;
        AffinityRepository affinityRepo;
        ProfessionRepository professionRepo;
        ResultRepository resultRepo;

        // Services (regras de negocio)
        JwtService jwt(cfg.jwtSecret, cfg.jwtExpiresMinutes);
        ConsoleEmailSender mailer;     // troque por uma implementacao real de IEmailSender para enviar e-mails
        VocationalAffinityService affinity;
        AuthService authService(db, userRepo, jwt, mailer, cfg);
        UserService userService(db, userRepo);
        QuestionnaireService questionnaireService(db, questionnaireRepo, answerRepo, affinityRepo, professionRepo, resultRepo, affinity);
        ResultService resultService(db, resultRepo);
        ProfessionService professionService(db, professionRepo);

        // Controllers + rotas
        App app;
        app.loglevel(crow::LogLevel::Warning);
        Services services{db, authService, userService, questionnaireService, resultService, professionService};
        registerRoutes(app, services, cfg);

        std::cout << "Rota Vocacional API em http://" << cfg.bindAddress << ":" << cfg.serverPort << "/api/health" << std::endl;
        if (!cfg.frontendDir.empty())
            std::cout << "Frontend em http://localhost:" << cfg.serverPort << "/ (pasta: " << cfg.frontendDir << ")" << std::endl;
        app.bindaddr(cfg.bindAddress).port(cfg.serverPort).multithreaded().run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Erro ao iniciar: " << e.what() << std::endl;
        return 1;
    }
}
