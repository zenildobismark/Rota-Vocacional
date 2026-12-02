(function (RV) {
  "use strict";
  const h = RV.h, fmt = RV.util.formatPercent;

  function render(root, r) {
    RV.util.clear(root);
    const profHref = (areaId) => "/pages/profissoes/profissoes.html?areaId=" + areaId;

    root.append(
      h("section", { class: "card result-hero rise" },
        h("p", { class: "eyebrow", style: { color: "#f2b544" } }, "Seu mapa de afinidades"),
        h("h1", null, "Veja por onde sua rota pode seguir"),
        h("p", null, "Resultado gerado em " + RV.util.formatDate(r.createdAt) + ". Estas são as áreas que mais combinam com as respostas que você deu.")),
      h("div", { class: "alert alert-note", style: { marginTop: "1rem" }, role: "note" }, h("strong", null, "Importante: "), r.disclaimer),

      h("section", { class: "result-section" },
        h("h2", null, "Áreas com maior afinidade"),
        h("p", { class: "sub" }, "O percentual indica o quanto o seu perfil se aproxima das características mais valorizadas em cada área."),
        h("div", { class: "grid grid-3" }, r.topAreas.map((a) => RV.cards.area(a, { rank: a.rank, percent: a.percent, explanation: a.explanation, href: profHref(a.id) })))),

      h("section", { class: "result-section" },
        h("h2", null, "Seus interesses e habilidades em destaque"),
        h("p", { class: "sub" }, "Características que mais apareceram nas suas respostas."),
        h("div", { class: "two-col" },
          h("div", { class: "card" }, h("h3", null, "Interesses predominantes"), h("div", { class: "trait-list" }, r.dominantInterests.map(RV.cards.trait))),
          h("div", { class: "card" }, h("h3", null, "Habilidades predominantes"), h("div", { class: "trait-list" }, r.dominantSkills.map(RV.cards.trait))))),

      h("section", { class: "result-section" },
        h("h2", null, "Profissões para explorar"),
        h("p", { class: "sub" }, "Sugestões ligadas às suas áreas de maior afinidade. Clique para conhecer atividades, formação e possibilidades de atuação."),
        h("div", { class: "prof-list" }, r.professions.map((p) =>
          h("a", { class: "card card-hover prof-item", href: "/pages/profissoes/profissoes.html?id=" + p.id },
            h("span", null, h("strong", null, p.name), h("span", { class: "muted" }, p.areaName)),
            h("span", { class: "pill" }, fmt(p.percent)))))),

      r.otherAreas.length ? h("section", { class: "result-section" },
        h("h2", null, "Outras áreas que também podem interessar"),
        h("p", { class: "sub" }, "Não descarte estas possibilidades: elas também têm pontos de contato com o seu perfil."),
        h("div", { class: "grid grid-2" }, r.otherAreas.map(RV.cards.areaCompact))) : null,

      h("section", { class: "result-section" },
        h("details", { class: "card all-areas" },
          h("summary", null, "Ver a compatibilidade com todas as áreas e todas as características"),
          h("h3", { style: { margin: "1rem 0 .4rem" } }, "Áreas"),
          r.allAreas.map((a) => h("div", { class: "bar-row" }, h("span", null, a.icon + " " + a.name), RV.cards.meter(a.percent, a.color), h("span", { class: "val" }, fmt(a.percent)))),
          h("h3", { style: { margin: "1.2rem 0 .4rem" } }, "Características"),
          r.traits.map((t) => h("div", { class: "bar-row" }, h("span", null, t.name), RV.cards.meter(t.percent), h("span", { class: "val" }, fmt(t.percent)))))),

      h("div", { class: "result-actions" },
        h("a", { class: "btn btn-primary", href: "/pages/profissoes/profissoes.html" }, "Explorar o catálogo de profissões"),
        h("a", { class: "btn btn-secondary", href: "/pages/questionario/questionario.html" }, "Refazer o questionário"),
        h("button", { class: "btn btn-ghost", type: "button", onclick: () => window.print() }, "Imprimir ou salvar em PDF"),
        h("a", { class: "btn btn-ghost", href: "/pages/perfil/perfil.html" }, "Ver meu histórico")));
  }

  RV.initPage({ active: "perfil", requireAuth: true }).then(async () => {
    const root = document.getElementById("result-root");
    try {
      let id = RV.util.queryParam("id");
      if (!id) {                                   // sem id: abre o resultado mais recente
        const hist = await RV.dataApi.history();
        if (!hist.items.length) {
          RV.util.clear(root);
          root.appendChild(h("div", { class: "empty-state card" }, h("p", { class: "big" }, "🧭"), h("h2", null, "Você ainda não tem resultados"),
            h("p", null, "Responda ao questionário para descobrir suas áreas de maior afinidade."),
            h("p", null, h("a", { class: "btn btn-primary", href: "/pages/questionario/questionario.html" }, "Começar agora"))));
          return;
        }
        id = hist.items[0].resultId;
      }
      const data = await RV.dataApi.result(id);
      render(root, data.result);
    } catch (e) {
      RV.util.clear(root);
      root.appendChild(h("div", { class: "alert alert-error", role: "alert" }, e.status === 404 ? "Resultado não encontrado." : e.message));
    }
  });
})(window.RV);
