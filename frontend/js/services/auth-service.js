/* Sessao do usuario no navegador (token + dados basicos) e protecao de paginas. */
(function (RV) {
  "use strict";
  const TOKEN_KEY = "rv_token", USER_KEY = "rv_user", EXP_KEY = "rv_exp";

  const auth = {
    getToken() {
      const exp = Number(localStorage.getItem(EXP_KEY) || 0);
      if (exp && Date.now() / 1000 > exp) { auth.clearSession(); return null; }
      return localStorage.getItem(TOKEN_KEY);
    },
    getUser() {
      try { return JSON.parse(localStorage.getItem(USER_KEY) || "null"); } catch (e) { return null; }
    },
    isLoggedIn() { return !!auth.getToken(); },
    saveSession(data) {
      localStorage.setItem(TOKEN_KEY, data.token);
      localStorage.setItem(EXP_KEY, String(data.expiresAt));
      localStorage.setItem(USER_KEY, JSON.stringify({ id: data.user.id, name: data.user.name, email: data.user.email }));
    },
    updateUser(user) { localStorage.setItem(USER_KEY, JSON.stringify({ id: user.id, name: user.name, email: user.email })); },
    clearSession() { [TOKEN_KEY, USER_KEY, EXP_KEY].forEach((k) => localStorage.removeItem(k)); },
    redirectToLogin() {
      const next = encodeURIComponent(window.location.pathname + window.location.search);
      window.location.href = "/pages/login/login.html?next=" + next;
    },
    // Apenas caminhos internos sao aceitos (evita redirecionamento para sites externos).
    safeNext(fallback) {
      const next = new URLSearchParams(window.location.search).get("next");
      return next && next.startsWith("/") && !next.startsWith("//") ? next : fallback;
    },
    async login(email, password) {
      auth.saveSession(await RV.authApi.login({ email, password }));
    },
    async register(name, email, password) {
      auth.saveSession(await RV.authApi.register({ name, email, password }));
    },
    async logout() {
      try { await RV.authApi.logout(); } catch (e) { /* mesmo com falha, encerra localmente */ }
      auth.clearSession();
      window.location.href = "/index.html";
    },
  };
  RV.auth = auth;
})((window.RV = window.RV || {}));
