(function (RV) {
  "use strict";
  RV.initPage({ active: "login" }).then(() => {
    if (RV.auth.isLoggedIn()) { window.location.href = RV.auth.safeNext("/pages/perfil/perfil.html"); return; }
    const form = document.getElementById("login-form"), alertBox = document.getElementById("form-alert");
    const next = new URLSearchParams(window.location.search).get("next");
    if (next) document.getElementById("goto-register").href += "?next=" + encodeURIComponent(next);
    RV.validation.enablePasswordToggles(form);

    form.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(alertBox, "");
      if (!RV.validation.validateForm(form, { email: "email", password: "required" })) return;
      const btn = form.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Entrando…");
      try {
        await RV.auth.login(form.elements.namedItem("email").value.trim(), form.elements.namedItem("password").value);
        window.location.href = RV.auth.safeNext("/pages/questionario/questionario.html");
      } catch (e) {
        RV.util.showAlert(alertBox, e.message, "error");
        RV.util.setLoading(btn, false);
      }
    });
  });
})(window.RV);
