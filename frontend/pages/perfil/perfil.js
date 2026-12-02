(function (RV) {
  "use strict";
  const h = RV.h;
  let user = null, resultItems = null, attempts = null;

  const panel = (id) => document.querySelector('[data-panel="' + id + '"]');
  const emptyHistory = () => h("div", { class: "empty-state card" }, h("p", { class: "big" }, "🧭"),
    h("p", null, "Você ainda não concluiu nenhum questionário."),
    h("p", null, h("a", { class: "btn btn-primary", href: "/pages/questionario/questionario.html" }, "Fazer o questionário")));

  async function loadHistory() {
    if (!resultItems) resultItems = (await RV.dataApi.history()).items;
    if (!attempts) attempts = (await RV.dataApi.listQuestionnaires()).items;
  }

  function inProgressBanner() {
    const open = attempts.find((a) => a.status === "in_progress" && a.answeredCount > 0);
    if (!open) return null;
    return h("div", { class: "card attempt-banner" },
      h("div", null, h("strong", null, "Você tem um questionário em andamento"), h("p", { class: "muted" }, open.answeredCount + " perguntas respondidas. Continue de onde parou.")),
      h("a", { class: "btn btn-primary", href: "/pages/questionario/questionario.html" }, "Continuar"));
  }

  async function showResumo() {
    const body = document.getElementById("resumo-body");
    try {
      await loadHistory();
      RV.util.clear(body);
      const kids = [inProgressBanner()];
      if (!resultItems.length) kids.push(emptyHistory());
      else {
        const last = resultItems[0];
        kids.push(h("div", null,
          h("h2", null, "Suas áreas de maior afinidade"),
          h("p", { class: "muted", style: { margin: ".3rem 0 1rem" } }, "Baseado na avaliação de " + RV.util.formatDate(last.createdAt) + "."),
          h("div", { class: "grid grid-3" }, last.topAreas.map((a) => RV.cards.area(a, { rank: a.rank, percent: a.percent, href: "/pages/profissoes/profissoes.html?areaId=" + a.id }))),
          h("p", { style: { marginTop: "1.2rem" } }, h("a", { class: "btn btn-secondary", href: "/pages/resultado/resultado.html?id=" + last.resultId }, "Ver resultado completo"))));
      }
      body.append(...kids.filter(Boolean));
    } catch (e) { RV.util.showAlert(body, e.message, "error"); }
  }

  async function showHistorico() {
    const body = document.getElementById("historico-body");
    try {
      await loadHistory();
      RV.util.clear(body);
      if (!resultItems.length) { body.appendChild(emptyHistory()); return; }
      body.append(h("div", { class: "list-stack" }, resultItems.map(RV.cards.history)),
        h("p", { style: { marginTop: "1.2rem" } }, h("a", { class: "btn btn-primary", href: "/pages/questionario/questionario.html" }, "Fazer uma nova avaliação")));
    } catch (e) { RV.util.showAlert(body, e.message, "error"); }
  }

  function fillForm() {
    const f = document.getElementById("profile-form");
    f.elements.namedItem("name").value = user.name || "";
    f.elements.namedItem("email").value = user.email || "";
    f.elements.namedItem("birthDate").value = user.birthDate || "";
    f.elements.namedItem("city").value = user.city || "";
    f.elements.namedItem("educationLevel").value = user.educationLevel || "";
    f.elements.namedItem("birthDate").max = new Date().toISOString().slice(0, 10);
  }

  function profilePayload(extra) {
    const f = document.getElementById("profile-form");
    return Object.assign({
      name: f.elements.namedItem("name").value.trim(), birthDate: f.elements.namedItem("birthDate").value || null, city: f.elements.namedItem("city").value.trim() || null, educationLevel: f.elements.namedItem("educationLevel").value || null,
    }, extra || {});
  }

  function setupForms() {
    const f = document.getElementById("profile-form"), alertBox = document.getElementById("dados-alert");
    f.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(alertBox, ""); RV.validation.clearErrors(f);
      if (!RV.validation.validateForm(f, { name: "name" })) return;
      const btn = f.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Salvando…");
      try {
        user = (await RV.authApi.updateMe(profilePayload())).user;
        RV.auth.updateUser(user);
        RV.header.init("perfil");
        RV.util.showAlert(alertBox, "Dados atualizados com sucesso.", "success");
      } catch (e) {
        if (!(e.details && RV.validation.applyServerErrors(f, e.details))) RV.util.showAlert(alertBox, e.message, "error");
      } finally { RV.util.setLoading(btn, false); }
    });

    const p = document.getElementById("password-form"), pAlert = document.getElementById("seguranca-alert");
    RV.validation.enablePasswordToggles(p);
    p.addEventListener("submit", async (ev) => {
      ev.preventDefault();
      RV.util.showAlert(pAlert, ""); RV.validation.clearErrors(p);
      if (!RV.validation.validateForm(p, { currentPassword: "required", newPassword: "password" })) return;
      const btn = p.querySelector("button[type=submit]");
      RV.util.setLoading(btn, true, "Salvando…");
      try {
        await RV.authApi.updateMe(profilePayload({ currentPassword: p.elements.namedItem("currentPassword").value, newPassword: p.elements.namedItem("newPassword").value }));
        p.reset();
        RV.util.showAlert(pAlert, "Senha alterada com sucesso.", "success");
      } catch (e) {
        if (!(e.details && RV.validation.applyServerErrors(p, e.details))) RV.util.showAlert(pAlert, e.message, "error");
      } finally { RV.util.setLoading(btn, false); }
    });
  }

  RV.initPage({ active: "perfil", requireAuth: true }).then(async () => {
    try {
      await RV.loadComponent("app-sidebar", "sidebar");
      user = (await RV.authApi.me()).user;
      RV.auth.updateUser(user);
      fillForm();
      setupForms();
      const hash = window.location.hash.replace("#", "");
      const items = [{ id: "resumo", label: "Resumo" }, { id: "dados", label: "Dados pessoais" }, { id: "seguranca", label: "Segurança" }, { id: "historico", label: "Histórico" }];
      RV.sidebar.init(user, items, (id) => {
        document.querySelectorAll("[data-panel]").forEach((s) => { s.hidden = s.dataset.panel !== id; });
        history.replaceState(null, "", "#" + id);
        if (id === "resumo") showResumo();
        if (id === "historico") showHistorico();
      }, items.some((i) => i.id === hash) ? hash : "resumo");
    } catch (e) {
      document.querySelector(".profile-content").prepend(h("div", { class: "alert alert-error", role: "alert" }, e.message));
    }
  });
})(window.RV);
