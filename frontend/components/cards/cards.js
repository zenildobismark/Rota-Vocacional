/* Fabrica de cartoes reutilizaveis (constroi DOM sem innerHTML). */
(function (RV) {
  "use strict";
  const h = RV.h, fmt = RV.util.formatPercent;

  function meter(percent, color) {
    const fill = h("span", { style: color ? { background: color } : {} });
    const m = h("div", { class: "meter", role: "progressbar", "aria-valuemin": 0, "aria-valuemax": 100, "aria-valuenow": Math.round(percent) }, fill);
    requestAnimationFrame(() => requestAnimationFrame(() => { fill.style.width = Math.max(percent, 2) + "%"; }));
    return m;
  }

  RV.cards = {
    meter,

    // Area profissional (home) ou area do resultado (com percentual e explicacao)
    area(area, opts) {
      const o = opts || {};
      const card = h("article", { class: "card area-card card-hover rise", style: { "--area-color": area.color } },
        o.rank ? h("span", { class: "rank", "aria-hidden": "true" }, "#" + o.rank) : null,
        h("div", { class: "icon-bubble", "aria-hidden": "true" }, area.icon),
        h("h3", null, area.name),
        o.percent != null ? h("div", { class: "score-row" }, h("span", { class: "muted" }, "Compatibilidade"), h("span", { class: "score" }, fmt(o.percent))) : null,
        o.percent != null ? meter(o.percent, area.color) : null,
        o.explanation ? h("p", { class: "explain" }, o.explanation) : h("p", null, area.description),
        o.href ? h("a", { class: "btn btn-secondary btn-sm", href: o.href }, o.cta || "Ver profissões") : null);
      return card;
    },

    // Linha compacta para "outras areas"
    areaCompact(a) {
      return h("div", { class: "card rise", style: { "--area-color": a.color, padding: "1rem 1.2rem" } },
        h("div", { class: "score-row" }, h("strong", null, a.icon + " " + a.name), h("span", { class: "pill" }, fmt(a.percent))),
        meter(a.percent, a.color),
        h("p", { class: "muted", style: { fontSize: ".9rem", marginTop: ".5rem" } }, a.explanation));
    },

    profession(p, onOpen) {
      const btn = h("button", { class: "card card-hover profession-card", type: "button", "aria-label": "Ver detalhes de " + p.name },
        h("span", { class: "pill" }, p.area.name),
        h("h3", null, p.name),
        h("p", null, p.description),
        h("span", { class: "more" }, "Ver detalhes →"));
      btn.addEventListener("click", () => onOpen(p));
      return btn;
    },

    history(item) {
      return h("article", { class: "card history-item" },
        h("div", { class: "history-head" },
          h("div", null, h("strong", null, "Avaliação de " + RV.util.formatDate(item.createdAt))),
          h("a", { class: "btn btn-secondary btn-sm", href: "/pages/resultado/resultado.html?id=" + item.resultId }, "Ver resultado completo")),
        h("div", { class: "history-areas" },
          item.topAreas.map((a) => h("span", { class: "pill", style: { "--area-color": a.color } }, a.icon + " " + a.name + " · " + fmt(a.percent)))));
    },

    trait(t) {
      return h("div", { class: "trait-row" },
        h("div", { class: "trait-top" }, h("span", null, t.name), h("span", null, fmt(t.percent))),
        meter(t.percent),
        t.description ? h("span", { class: "trait-desc" }, t.description) : null);
    },
  };
})((window.RV = window.RV || {}));
