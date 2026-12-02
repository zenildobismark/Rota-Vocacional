// CORS minimalista: devolve os cabecalhos de CORS apenas para a origem configurada em CORS_ORIGIN.
//
// ATENCAO (limitacao conhecida): nos testes feitos com o Crow 1.2.0 e com o Crow master, a resposta
// de pre-voo (OPTIONS) gerada pelo proprio roteador do Crow sai incompleta. Por isso o modo
// recomendado e servir o frontend pelo proprio backend (FRONTEND_DIR no .env): mesma origem, sem CORS.
// Veja a secao "Limitacoes" do README.
#pragma once
#include <crow.h>
#include <string>

namespace rota {
struct CorsMiddleware {
    struct context {};
    std::string origin = "http://localhost:5500";    // definido em routes/Routes.cpp a partir do .env

    void before_handle(crow::request&, crow::response&, context&) {}

    void after_handle(crow::request&, crow::response& res, context&) {
        res.set_header("Access-Control-Allow-Origin", origin);
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
        res.set_header("Vary", "Origin");
    }
};
} // namespace rota
