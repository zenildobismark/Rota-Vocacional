(function (RV) {
  "use strict";
  RV.initPage({}).then(() => {
    const token = RV.util.queryParam("token");
    const forgot = document.getElementById("forgot-form"), reset = document.getElementById("reset-form");
    const alertBox = document.getElementById("form-alert");
    RV.validation.enablePasswordToggles(reset);

    if (token) {
      forgot.hidden = true; reset.hidden = false;
      document.getElementById("title").textContent = "Criar nova senha";
      document.getElementById("subtitle").textContent = "Escolha uma nova senha para a sua conta.";
    }

    forgot.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(alertBox, "");
      if (!RV.validation.validateForm(forgot, { email: "email" })) return;
      const btn = forgot.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Enviando…");
      try {
        await RV.authApi.forgotPassword(forgot.elements.namedItem("email").value.trim());
        RV.util.showAlert(alertBox, "Se o e-mail estiver cadastrado, você receberá as instruções de recuperação. " +
          "(Nesta versão de desenvolvimento o envio de e-mail é simulado: o link aparece no console do servidor.)", "success");
        forgot.hidden = true;
      } catch (e) {
        RV.util.showAlert(alertBox, e.message, "error");
        RV.util.setLoading(btn, false);
      }
    });

    reset.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(alertBox, "");
      const ok = RV.validation.validateForm(reset, {
        newPassword: "password",
        confirm: (v) => (v === reset.elements.namedItem("newPassword").value ? "" : "As senhas não coincidem."),
      });
      if (!ok) return;
      const btn = reset.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Salvando…");
      try {
        await RV.authApi.resetPassword(token, reset.elements.namedItem("newPassword").value);
        RV.util.showAlert(alertBox, "Senha redefinida com sucesso! Você já pode entrar com a nova senha.", "success");
        reset.hidden = true;
        setTimeout(() => { window.location.href = "/pages/login/login.html"; }, 2500);
      } catch (e) {
        RV.util.showAlert(alertBox, e.message, "error");
        RV.util.setLoading(btn, false);
      }
    });
  });
})(window.RV);
