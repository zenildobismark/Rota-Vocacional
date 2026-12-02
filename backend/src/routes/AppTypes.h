#pragma once
#include <crow.h>
#include "middlewares/CorsMiddleware.h"

namespace rota {
// Aplicacao Crow com o middleware de CORS proprio.
using App = crow::App<CorsMiddleware>;
} // namespace rota
