/*
 * Validacao de formularios no navegador (apenas para dar retorno rapido ao usuario).
 * A validacao OFICIAL acontece no backend; estas regras espelham as de la.
 */
(function (RV) {
  "use strict";

  const rules = {
    name: (v) => (v.trim().length >= 2 && v.trim().length <= 120 ? "" : "Informe seu nome (2 a 120 caracteres)."),
    email: (v) => (/^[^\s@]+@[^\s@]+\.[^\s@]{2,}$/.test(v.trim()) ? "" : "Informe um e-mail válido."),
    password: (v) => (v.length >= 8 && v.length <= 72 && /[A-Za-z]/.test(v) && /\d/.test(v)
      ? "" : "A senha deve ter de 8 a 72 caracteres, com ao menos uma letra e um número."),
    required: (v) => (v.trim() ? "" : "Este campo é obrigatório."),
  };

  function setFieldError(input, message) {
    const field = input.closest(".field");
    if (!field) return;
    field.classList.toggle("has-error", !!message);
    let err = field.querySelector(".field-error");
    if (!err) { err = document.createElement("div"); err.className = "field-error"; err.setAttribute("role", "alert"); field.appendChild(err); }
    err.textContent = message || "";
    input.setAttribute("aria-invalid", message ? "true" : "false");
  }

  // schema: { nomeDoCampo: regra | funcao(valor) -> mensagem }. Retorna true se tudo valido.
  function validateForm(form, schema) {
    let ok = true, first = null;
    Object.keys(schema).forEach((name) => {
      const input = form.elements.namedItem(name);
      if (!input) return;
      const rule = typeof schema[name] === "string" ? rules[schema[name]] : schema[name];
      const msg = rule(input.value);
      setFieldError(input, msg);
      if (msg) { ok = false; first = first || input; }
    });
    if (first) first.focus();
    return ok;
  }

  // Mostra erros de campo vindos do backend ({campo: mensagem}).
  function applyServerErrors(form, details) {
    if (!details) return false;
    let any = false;
    Object.keys(details).forEach((name) => {
      const input = form.elements.namedItem(name);
      if (input) { setFieldError(input, details[name]); any = true; }
    });
    return any;
  }

  function clearErrors(form) { form.querySelectorAll(".field").forEach((f) => { f.classList.remove("has-error"); const e = f.querySelector(".field-error"); if (e) e.textContent = ""; }); }

  // Botao "Mostrar/Ocultar" para campos de senha.
  function enablePasswordToggles(root) {
    (root || document).querySelectorAll(".password-wrap").forEach((wrap) => {
      const input = wrap.querySelector("input"), btn = wrap.querySelector(".password-toggle");
      if (!btn) return;
      btn.addEventListener("click", () => {
        const show = input.type === "password";
        input.type = show ? "text" : "password";
        btn.textContent = show ? "Ocultar" : "Mostrar";
        btn.setAttribute("aria-pressed", String(show));
      });
    });
  }

  RV.validation = { rules, validateForm, applyServerErrors, setFieldError, clearErrors, enablePasswordToggles };
})((window.RV = window.RV || {}));
