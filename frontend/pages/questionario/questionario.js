/*
 * Questionario em etapas. Toda a regra de pontuacao fica no backend:
 * aqui apenas exibimos perguntas, coletamos respostas, validamos obrigatoriedade e enviamos a API.
 */
(function (RV) {
  "use strict";
  const h = RV.h;
  const state = { responseId: null, steps: [], answers: new Map(), dirty: new Set(), current: 0, total: 0, busy: false };
  let root;

  function groupSteps(questions) {
    const map = new Map();
    questions.forEach((q) => {
      if (!map.has(q.step)) map.set(q.step, { number: q.step, title: q.stepTitle, description: q.stepDescription, questions: [] });
      map.get(q.step).questions.push(q);
    });
    return [...map.values()].sort((a, b) => a.number - b.number);
  }

  const answeredCount = () => state.answers.size;
  const stepComplete = (s) => s.questions.every((q) => !q.required || state.answers.has(q.id));

  function renderProgress() {
    const pct = state.total ? Math.round((answeredCount() / state.total) * 100) : 0;
    const stops = state.steps.map((s, i) => {
      const cls = "route-stop" + (i < state.current ? " done" : i === state.current ? " current" : "");
      const btn = h("button", { class: cls, type: "button", "aria-label": "Etapa " + (i + 1) + ": " + s.title + (i === state.current ? " (etapa atual)" : ""),
        "aria-current": i === state.current ? "step" : null },
        h("span", { class: "route-dot" }, i < state.current ? "✓" : String(i + 1)), h("span", { class: "route-name" }, s.title));
      // so permite voltar a etapas anteriores (ou ja liberadas); avancar exige validar a etapa atual
      btn.addEventListener("click", () => { if (i < state.current) { state.current = i; render(); } });
      return btn;
    });
    const fill = h("span", { class: "route-fill" });
    requestAnimationFrame(() => { fill.style.width = "calc((100% - 2.4rem) * " + (state.current / Math.max(state.steps.length - 1, 1)) + ")"; });
    return h("div", null,
      h("div", { class: "progress-text" }, h("span", null, "Etapa " + (state.current + 1) + " de " + state.steps.length),
        h("span", { "aria-live": "polite" }, answeredCount() + " de " + state.total + " perguntas respondidas (" + pct + "%)")),
      RV.cards.meter(pct),
      h("nav", { class: "route", "aria-label": "Etapas do questionário" }, fill, stops));
  }

  function renderQuestion(q, idx) {
    const name = "q" + q.id;
    const options = q.options.map((o) => {
      const input = h("input", { type: "radio", name, value: String(o.id), checked: state.answers.get(q.id) === o.id ? true : null });
      input.addEventListener("change", () => {
        state.answers.set(q.id, o.id);
        state.dirty.add(q.id);
        const fs = input.closest(".question");
        fs.classList.remove("missing");
        const err = fs.querySelector(".q-error"); if (err) err.remove();
        root.querySelector(".progress-text span[aria-live]").textContent =
          answeredCount() + " de " + state.total + " perguntas respondidas (" + Math.round((answeredCount() / state.total) * 100) + "%)";
        root.querySelector(".meter > span").style.width = Math.max((answeredCount() / state.total) * 100, 2) + "%";
      });
      return h("label", { class: "option" }, input, h("span", null, o.label));
    });
    return h("fieldset", { class: "question", dataset: { qid: q.id } },
      h("legend", null, h("span", { class: "q-num" }, idx + "."), q.text), h("div", { class: "options" }, options));
  }

  function validateCurrentStep() {
    const step = state.steps[state.current];
    let first = null;
    step.questions.forEach((q) => {
      const fs = root.querySelector('.question[data-qid="' + q.id + '"]');
      const missing = q.required && !state.answers.has(q.id);
      fs.classList.toggle("missing", missing);
      const old = fs.querySelector(".q-error"); if (old) old.remove();
      if (missing) { fs.appendChild(h("p", { class: "q-error", role: "alert" }, "Escolha uma alternativa para continuar.")); first = first || fs; }
    });
    if (first) first.scrollIntoView({ behavior: "smooth", block: "center" });
    return !first;
  }

  async function persist() {
    const payload = [...state.dirty].map((qid) => ({ questionId: qid, optionId: state.answers.get(qid) }));
    if (!payload.length) return;
    await RV.dataApi.saveAnswers(state.responseId, payload);
    state.dirty.clear();
  }

  async function run(button, label, fn) {
    if (state.busy) return;
    state.busy = true;
    RV.util.setLoading(button, true, label);
    try { await fn(); }
    catch (e) {
      RV.util.showAlert(document.getElementById("quiz-alert"), e.message, "error");
      const missing = e.details && e.details.missingQuestionIds;
      if (missing && missing.length) {
        const idx = state.steps.findIndex((s) => s.questions.some((q) => q.id === missing[0]));
        if (idx >= 0) { state.current = idx; render(); validateCurrentStep(); }
      }
    }
    finally { state.busy = false; if (document.body.contains(button)) RV.util.setLoading(button, false); }
  }

  function render(resumeNote) {
    RV.util.clear(root);
    const step = state.steps[state.current];
    const isLast = state.current === state.steps.length - 1;
    const first = state.steps.slice(0, state.current).reduce((n, s) => n + s.questions.length, 0);

    const back = h("button", { class: "btn btn-ghost", type: "button" }, "← Voltar");
    back.disabled = state.current === 0;
    back.addEventListener("click", () => { state.current--; render(); window.scrollTo({ top: 0, behavior: "smooth" }); });

    const save = h("button", { class: "btn btn-secondary", type: "button" }, "Salvar progresso");
    save.addEventListener("click", () => run(save, "Salvando…", async () => { await persist(); RV.util.toast("Progresso salvo. Você pode continuar depois."); }));

    const next = h("button", { class: "btn btn-primary", type: "button" }, isLast ? "Finalizar e ver resultado" : "Próxima etapa →");
    next.addEventListener("click", () => {
      RV.util.showAlert(document.getElementById("quiz-alert"), "");
      if (!validateCurrentStep()) return;
      run(next, isLast ? "Calculando…" : "Salvando…", async () => {
        await persist();
        if (isLast) {
          if (!state.steps.every(stepComplete)) throw new RV.ApiError(400, "MISSING_ANSWERS", "Ainda há perguntas sem resposta em etapas anteriores.");
          const data = await RV.dataApi.completeQuestionnaire(state.responseId);
          window.location.href = "/pages/resultado/resultado.html?id=" + data.result.id;
        } else { state.current++; render(); window.scrollTo({ top: 0, behavior: "smooth" }); }
      });
    });

    root.append(
      resumeNote ? h("div", { class: "alert alert-info", role: "status", style: { marginBottom: "1rem" } }, resumeNote) : null,
      renderProgress(),
      h("section", { class: "card quiz-card rise", "aria-labelledby": "step-title" },
        h("div", { class: "step-head" }, h("h1", { id: "step-title" }, step.title), h("p", null, step.description)),
        h("div", { id: "quiz-alert", style: { marginTop: "1rem" } }),
        step.questions.map((q, i) => renderQuestion(q, first + i + 1)),
        h("div", { class: "quiz-actions" }, back, h("div", { class: "right" }, save, next))));
  }

  RV.initPage({ active: "questionario", requireAuth: true }).then(async () => {
    root = document.getElementById("quiz-root");
    try {
      const [qData, attempt] = await Promise.all([RV.dataApi.questions(), RV.dataApi.startQuestionnaire()]);
      state.responseId = attempt.id;
      state.steps = groupSteps(qData.questions);
      state.total = qData.questions.length;
      attempt.answers.forEach((a) => state.answers.set(a.questionId, a.optionId));
      const firstOpen = state.steps.findIndex((s) => !stepComplete(s));
      state.current = firstOpen === -1 ? state.steps.length - 1 : firstOpen;
      render(attempt.answers.length ? "Retomamos de onde você parou: " + attempt.answers.length + " de " + state.total + " perguntas já respondidas." : null);
    } catch (e) {
      RV.util.clear(root);
      root.appendChild(h("div", { class: "alert alert-error", role: "alert" }, e.message));
    }
  });
})(window.RV);
