(function (RV) {
  "use strict";
  const h = RV.h;
  const state = { q: "", areaId: "" };
  let areas = [], seq = 0;

  function syncUrl() {
    const p = new URLSearchParams();
    if (state.q) p.set("q", state.q);
    if (state.areaId) p.set("areaId", state.areaId);
    history.replaceState(null, "", window.location.pathname + (p.toString() ? "?" + p : ""));
  }

  function renderChips() {
    const box = document.getElementById("area-chips");
    RV.util.clear(box);
    const mk = (id, label) => {
      const b = h("button", { class: "chip", type: "button", "aria-pressed": String(String(state.areaId) === String(id)) }, label);
      b.addEventListener("click", () => { state.areaId = id; renderChips(); load(); });
      return b;
    };
    box.appendChild(mk("", "Todas as áreas"));
    areas.forEach((a) => box.appendChild(mk(String(a.id), a.icon + " " + a.name)));
  }

  function section(title, content) { return h("div", { class: "dlg-section" }, h("h3", null, title), content); }

  function openDetails(p) {
    const dlg = document.getElementById("profession-dialog"), body = document.getElementById("dlg-body");
    RV.util.clear(body);
    const close = h("button", { class: "dlg-close", type: "button", "aria-label": "Fechar" }, "✕");
    close.addEventListener("click", () => dlg.close());
    body.append(
      h("div", { class: "dlg-head" }, h("div", null, h("span", { class: "pill" }, p.area.name), h("h2", { id: "dlg-title", style: { marginTop: ".5rem" } }, p.name)), close),
      h("p", null, p.description),
      section("Principais atividades", h("ul", null, p.activities.map((x) => h("li", null, x)))),
      section("Habilidades necessárias", h("div", { class: "tags" }, p.skills.map((x) => h("span", { class: "pill" }, x)))),
      section("Formação geralmente relacionada", h("p", null, p.education)),
      section("Possibilidades de atuação", h("ul", null, p.workPossibilities.map((x) => h("li", null, x)))),
      p.relatedAreas.length ? section("Áreas de afinidade relacionadas", h("div", { class: "tags" },
        [p.area].concat(p.relatedAreas).map((a) => h("a", { class: "pill", href: "/pages/profissoes/profissoes.html?areaId=" + a.id }, a.name)))) : null,
      h("a", { class: "btn btn-primary", href: "/pages/questionario/questionario.html" }, "Descobrir minha afinidade com esta área"));
    if (!dlg.open) dlg.showModal();
  }

  async function load() {
    const list = document.getElementById("list"), count = document.getElementById("count");
    const mine = ++seq;                               // ignora respostas antigas (busca digitada rapidamente)
    syncUrl();
    RV.util.clear(list); list.appendChild(RV.util.loadingBlock("Buscando profissões…"));
    try {
      const data = await RV.dataApi.professions({ q: state.q, areaId: state.areaId, pageSize: 100 });
      if (mine !== seq) return;
      RV.util.clear(list);
      count.textContent = data.total === 0 ? "" : data.total + (data.total === 1 ? " profissão encontrada" : " profissões encontradas");
      if (!data.items.length) {
        list.appendChild(h("div", { class: "empty-state", style: { gridColumn: "1 / -1" } }, h("p", { class: "big" }, "🔍"),
          h("p", null, "Nenhuma profissão encontrada. Tente outro nome ou remova o filtro de área.")));
        return;
      }
      data.items.forEach((p) => list.appendChild(RV.cards.profession(p, openDetails)));
    } catch (e) {
      if (mine !== seq) return;
      RV.util.showAlert(list, e.message, "error");
    }
  }

  RV.initPage({ active: "profissoes" }).then(async () => {
    state.q = RV.util.queryParam("q") || "";
    state.areaId = RV.util.queryParam("areaId") || "";
    const search = document.getElementById("search");
    search.value = state.q;
    document.getElementById("search-form").addEventListener("submit", (e) => e.preventDefault());
    search.addEventListener("input", RV.util.debounce(() => { state.q = search.value.trim(); load(); }, 300));
    const dlg = document.getElementById("profession-dialog");
    dlg.addEventListener("click", (e) => { if (e.target === dlg) dlg.close(); });      // clique no fundo fecha

    try { areas = (await RV.dataApi.areas()).items; renderChips(); } catch (e) { /* filtros indisponiveis; a lista ainda funciona */ }
    await load();

    const id = RV.util.queryParam("id");               // link direto: ?id=7 (usado pelo resultado)
    if (id) { try { openDetails((await RV.dataApi.profession(id)).profession); } catch (e) { RV.util.toast("Profissão não encontrada.", "error"); } }
  });
})(window.RV);
