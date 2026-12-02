// Padroniza as respostas JSON: {"success":true,"data":...} ou {"success":false,"error":{...}}.
#pragma once
#include "utils/HttpError.h"
#include <crow.h>
#include <exception>
#include <functional>

namespace rota::http {
crow::response ok(const json& data, int status = 200);
crow::response noContentOk(const std::string& message);          // {"success":true,"data":{"message":...}}
crow::response error(int status, const std::string& code, const std::string& message, const json& details = nullptr);
crow::response fromException(const std::exception_ptr& ex);

// Tratamento centralizado de erros: executa o handler e converte qualquer excecao em resposta JSON.
crow::response safe(const std::function<crow::response()>& handler);

// Le o corpo como objeto JSON; lanca 400 se for invalido.
json parseBody(const crow::request& req);
} // namespace rota::http
