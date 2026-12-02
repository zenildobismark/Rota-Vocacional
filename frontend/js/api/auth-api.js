/* Endpoints de autenticacao e perfil do usuario. */
(function (RV) {
  "use strict";
  RV.authApi = {
    register: (data) => RV.api.post("/auth/register", data, { auth: false }),
    login: (data) => RV.api.post("/auth/login", data, { auth: false }),
    logout: () => RV.api.post("/auth/logout", {}, { noRedirect: true }),
    forgotPassword: (email) => RV.api.post("/auth/forgot-password", { email }, { auth: false }),
    resetPassword: (token, newPassword) => RV.api.post("/auth/reset-password", { token, newPassword }, { auth: false }),
    me: () => RV.api.get("/users/me"),
    updateMe: (data) => RV.api.put("/users/me", data),
  };
})((window.RV = window.RV || {}));
