/* Endpoints de questionario, resultados e catalogo de profissoes. */
(function (RV) {
  "use strict";
  RV.dataApi = {
    questions: () => RV.api.get("/questions"),
    startQuestionnaire: () => RV.api.post("/questionnaires", {}),
    listQuestionnaires: () => RV.api.get("/questionnaires"),
    getQuestionnaire: (id) => RV.api.get("/questionnaires/" + id),
    saveAnswers: (id, answers) => RV.api.post("/questionnaires/" + id + "/answers", { answers }),
    completeQuestionnaire: (id) => RV.api.post("/questionnaires/" + id + "/complete", {}),
    result: (id) => RV.api.get("/results/" + id),
    history: () => RV.api.get("/results/history"),
    areas: () => RV.api.get("/professional-areas", { auth: false }),
    professions: (params) => {
      const qs = new URLSearchParams();
      Object.keys(params || {}).forEach((k) => { if (params[k] !== "" && params[k] != null) qs.set(k, params[k]); });
      const s = qs.toString();
      return RV.api.get("/professions" + (s ? "?" + s : ""), { auth: false });
    },
    profession: (id) => RV.api.get("/professions/" + id, { auth: false }),
  };
})((window.RV = window.RV || {}));
