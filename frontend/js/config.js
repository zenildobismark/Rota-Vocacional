/*
 * Configuracao do frontend.
 *  - Frontend e API no MESMO endereco (servidor C++ em :8080, ou Nginx/dominio em producao): a API fica em "/api".
 *  - Apenas quando o frontend e aberto em OUTRA porta de localhost (ex.: Live Server em :5500) a API fica em
 *    http://localhost:8080/api (nesse caso o CORS_ORIGIN do backend/.env precisa ser igual ao endereco do frontend).
 * Para apontar para outro servidor, defina API_BASE_URL manualmente abaixo.
 */
window.RV = window.RV || {};
(function () {
  var loc = window.location;
  var isLocalhost = loc.hostname === "localhost" || loc.hostname === "127.0.0.1";
  var separateLocalDev = isLocalhost && loc.port !== "" && loc.port !== "8080";
  window.RV.config = {
    API_BASE_URL: separateLocalDev ? "http://localhost:8080/api" : "/api",
  };
})();
