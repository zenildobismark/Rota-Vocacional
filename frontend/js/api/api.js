/* Cliente HTTP base (Fetch API). Todas as chamadas ao backend passam por aqui. */
(function (RV) {
  "use strict";

  class ApiError extends Error {
    constructor(status, code, message, details) {
      super(message);
      this.status = status;
      this.code = code;
      this.details = details || null;
    }
  }

  async function request(method, path, options) {
    const opts = options || {};
    const headers = { Accept: "application/json" };
    if (opts.body !== undefined) headers["Content-Type"] = "application/json";
    const token = RV.auth ? RV.auth.getToken() : null;
    if (token && opts.auth !== false) headers.Authorization = "Bearer " + token;

    let response;
    try {
      response = await fetch(RV.config.API_BASE_URL + path, {
        method,
        headers,
        body: opts.body !== undefined ? JSON.stringify(opts.body) : undefined,
      });
    } catch (e) {
      throw new ApiError(0, "NETWORK_ERROR", "Não foi possível conectar ao servidor. Verifique se o backend está em execução.");
    }

    let payload = null;
    try { payload = await response.json(); } catch (e) { /* resposta sem JSON */ }

    if (response.ok && payload && payload.success) return payload.data;

    const err = (payload && payload.error) || {};
    if (response.status === 401 && token && opts.auth !== false && RV.auth) {
      RV.auth.clearSession();                      // sessao expirada ou revogada
      if (!opts.noRedirect) RV.auth.redirectToLogin();
    }
    throw new ApiError(response.status, err.code || "HTTP_" + response.status,
      err.message || "Ocorreu um erro inesperado. Tente novamente.", err.details);
  }

  RV.ApiError = ApiError;
  RV.api = {
    get: (path, o) => request("GET", path, o),
    post: (path, body, o) => request("POST", path, Object.assign({ body: body === undefined ? {} : body }, o)),
    put: (path, body, o) => request("PUT", path, Object.assign({ body }, o)),
  };
})((window.RV = window.RV || {}));
