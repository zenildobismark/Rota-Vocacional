#include "utils/Responses.h"
#include "config/database.h"
#include <iostream>

namespace rota::http {
namespace {
crow::response build(int status, const json& body) {
    crow::response res(status, body.dump(-1, ' ', false, json::error_handler_t::replace));
    res.set_header("Content-Type", "application/json; charset=utf-8");
    res.set_header("Cache-Control", "no-store");
    return res;
}
} // namespace

crow::response ok(const json& data, int status) { return build(status, {{"success", true}, {"data", data}}); }

crow::response noContentOk(const std::string& message) { return ok({{"message", message}}); }

crow::response error(int status, const std::string& code, const std::string& message, const json& details) {
    json err = {{"code", code}, {"message", message}};
    if (!details.is_null()) err["details"] = details;
    return build(status, {{"success", false}, {"error", err}});
}

crow::response fromException(const std::exception_ptr& ex) {
    try {
        std::rethrow_exception(ex);
    } catch (const HttpError& e) {
        return error(e.status(), e.code(), e.what(), e.details());
    } catch (const DbError& e) {
        std::cerr << "[erro-bd] (" << e.code() << ") " << e.what() << std::endl;   // detalhe so no log
        return error(500, "DATABASE_ERROR", "Erro ao acessar o banco de dados.");
    } catch (const std::exception& e) {
        std::cerr << "[erro] " << e.what() << std::endl;
        return error(500, "INTERNAL_ERROR", "Erro interno do servidor.");
    } catch (...) {
        return error(500, "INTERNAL_ERROR", "Erro interno do servidor.");
    }
}

crow::response safe(const std::function<crow::response()>& handler) {
    try {
        return handler();
    } catch (...) {
        return fromException(std::current_exception());
    }
}

json parseBody(const crow::request& req) {
    json body = json::parse(req.body, nullptr, false);
    if (body.is_discarded() || !body.is_object())
        throw HttpError::badRequest("O corpo da requisição deve ser um objeto JSON válido.", "INVALID_JSON");
    return body;
}
} // namespace rota::http
