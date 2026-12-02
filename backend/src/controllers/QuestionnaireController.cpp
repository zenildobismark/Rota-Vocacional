#include "controllers/QuestionnaireController.h"
#include "dtos/ResponseDtos.h"
#include "utils/Responses.h"

namespace rota {
namespace {
json detailJson(const QuestionnaireDetail& d) {
    json answers = json::array();
    for (const auto& a : d.answers) answers.push_back({{"questionId", a.questionId}, {"optionId", a.optionId}});
    json j = dto::toJson(d.response);
    j["answers"] = answers;
    return j;
}
} // namespace

void QuestionnaireController::registerRoutes(App& app) {
    // Perguntas do questionario ativo (nao expoe os pesos do algoritmo).
    CROW_ROUTE(app, "/api/questions").methods(crow::HTTPMethod::GET)([this](const crow::request& req) {
        return http::safe([&] {
            guard_.require(req);
            auto active = service_.getActive();
            json qs = json::array();
            for (const auto& q : active.questions) qs.push_back(dto::toJson(q));
            return http::ok({{"questionnaire", dto::toJson(active.questionnaire)}, {"questions", qs}});
        });
    });

    CROW_ROUTE(app, "/api/questionnaires").methods(crow::HTTPMethod::GET)([this](const crow::request& req) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            json items = json::array();
            for (const auto& r : service_.list(ctx.userId)) items.push_back(dto::toJson(r));
            return http::ok({{"items", items}});
        });
    });

    // Inicia uma nova tentativa (ou retoma a que esta em andamento).
    CROW_ROUTE(app, "/api/questionnaires").methods(crow::HTTPMethod::POST)([this](const crow::request& req) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok(detailJson(service_.start(ctx.userId)), 201);
        });
    });

    CROW_ROUTE(app, "/api/questionnaires/<int>").methods(crow::HTTPMethod::GET)([this](const crow::request& req, int id) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok(detailJson(service_.get(ctx.userId, id)));
        });
    });

    // Salva (parcialmente) as respostas: permite "salvar progresso".
    CROW_ROUTE(app, "/api/questionnaires/<int>/answers").methods(crow::HTTPMethod::POST)([this](const crow::request& req, int id) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            auto body = SaveAnswersRequest::from(http::parseBody(req));
            return http::ok(detailJson(service_.saveAnswers(ctx.userId, id, body.answers)));
        });
    });

    // Finaliza: valida as obrigatorias, calcula a afinidade e grava o resultado.
    CROW_ROUTE(app, "/api/questionnaires/<int>/complete").methods(crow::HTTPMethod::POST)([this](const crow::request& req, int id) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok({{"result", dto::toJson(service_.complete(ctx.userId, id))}});
        });
    });

    CROW_ROUTE(app, "/api/questionnaires/<int>/results").methods(crow::HTTPMethod::GET)([this](const crow::request& req, int id) {
        return http::safe([&] {
            auto ctx = guard_.require(req);
            return http::ok({{"result", dto::toJson(results_.getByResponse(ctx.userId, id))}});
        });
    });
}
} // namespace rota
