(function (RV) {
  "use strict";
  RV.initPage({ active: "cadastro" }).then(() => {
    const form = document.getElementById("register-form"), alertBox = document.getElementById("form-alert");
    RV.validation.enablePasswordToggles(form);
    form.elements.namedItem("password").addEventListener("input", () => {
      document.getElementById("pw-hint").classList.toggle("ok", !RV.validation.rules.password(form.elements.namedItem("password").value));
    });

    form.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(alertBox, "");
      RV.validation.clearErrors(form);
      const ok = RV.validation.validateForm(form, {
        name: "name", email: "email", password: "password",
        confirm: (v) => (v === form.elements.namedItem("password").value ? "" : "As senhas não coincidem."),
      });
      if (!ok) return;
      const btn = form.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Criando conta…");
      try {
        await RV.auth.register(form.elements.namedItem("name").value.trim(), form.elements.namedItem("email").value.trim(), form.elements.namedItem("password").value);
        window.location.href = RV.auth.safeNext("/pages/questionario/questionario.html");
      } catch (e) {
        if (!(e.details && RV.validation.applyServerErrors(form, e.details))) RV.util.showAlert(alertBox, e.message, "error");
        RV.util.setLoading(btn, false);
      }
    });
  });
})(window.RV);
