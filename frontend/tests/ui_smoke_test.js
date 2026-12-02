// Teste de fluxo da interface (jsdom, NAO e um navegador real). Requer o servidor em http://localhost:8080 e:  npm install jsdom
// Uso: node frontend/tests/ui_smoke_test.js
const { JSDOM, VirtualConsole } = require("jsdom");
const BASE = "http://localhost:8080";
let pass = 0, fail = 0;
const ok = (name, cond, extra) => { cond ? pass++ : fail++; console.log((cond ? "[OK]    " : "[FALHA] ") + name + (cond ? "" : "  " + (extra || ""))); };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
async function waitFor(fn, ms = 6000) { const t = Date.now(); while (Date.now() - t < ms) { try { const v = fn(); if (v) return v; } catch (e) {} await sleep(60); } return null; }

async function api(method, path, body, token) {
  const r = await fetch(BASE + "/api" + path, { method, headers: { "Content-Type": "application/json", ...(token ? { Authorization: "Bearer " + token } : {}) }, body: body ? JSON.stringify(body) : undefined });
  return r.json();
}
async function open(path, session) {
  const errors = [];
  const vc = new VirtualConsole();
  vc.on("jsdomError", (e) => errors.push(String(e.message || e)));
  vc.on("error", (e) => errors.push("console.error: " + e));
  const dom = await JSDOM.fromURL(BASE + path, {
    runScripts: "dangerously", resources: "usable", pretendToBeVisual: true, virtualConsole: vc,
    beforeParse(w) {
      w.fetch = (u, o) => fetch(new URL(u, w.location.href), o);
      if (session) { w.localStorage.setItem("rv_token", session.token); w.localStorage.setItem("rv_exp", String(session.expiresAt)); w.localStorage.setItem("rv_user", JSON.stringify(session.user)); }
      w.scrollTo = () => {}; w.Element.prototype.scrollIntoView = () => {};
    },
  });
  return { dom, w: dom.window, d: dom.window.document, errors };
}
const jsErrors = (errors) => errors.filter((e) => !/navigation|Not implemented/i.test(e));

(async () => {
  const email = "ui" + Date.now() + "@exemplo.com";
  const reg = await api("POST", "/auth/register", { name: "Maria da Silva", email, password: "Senha1234" });
  const session = { token: reg.data.token, expiresAt: reg.data.expiresAt, user: { id: reg.data.user.id, name: reg.data.user.name, email } };

  // ---- Home ----
  let p = await open("/");
  await waitFor(() => p.d.querySelectorAll("#areas-grid .area-card").length === 8);
  ok("home: 8 areas carregadas da API", p.d.querySelectorAll("#areas-grid .area-card").length === 8);
  ok("home: header e footer carregados", !!p.d.querySelector(".site-header .brand") && !!p.d.querySelector(".site-footer"));
  ok("home: visitante ve 'Entrar'", p.d.querySelector("[data-guest]").hidden === false && p.d.querySelector("[data-user]").hidden === true);
  ok("home: sem erros de JS", jsErrors(p.errors).length === 0, jsErrors(p.errors).join("|"));
  p.w.close();

  // ---- Catalogo ----
  p = await open("/pages/profissoes/profissoes.html");
  await waitFor(() => p.d.querySelectorAll("#list .profession-card").length === 24);
  ok("catalogo: 24 profissoes", p.d.querySelectorAll("#list .profession-card").length === 24);
  ok("catalogo: 8 chips de area + 'Todas'", p.d.querySelectorAll("#area-chips .chip").length === 9);
  const s = p.d.getElementById("search"); s.value = "enfermeiro"; s.dispatchEvent(new p.w.Event("input"));
  await waitFor(() => p.d.querySelectorAll("#list .profession-card").length === 1);
  ok("catalogo: busca 'enfermeiro' -> 1 resultado", p.d.querySelectorAll("#list .profession-card").length === 1 && /Enfermeiro/.test(p.d.querySelector("#list h3").textContent));
  ok("catalogo: contador", /1 profissão encontrada/.test(p.d.getElementById("count").textContent));
  ok("catalogo: sem erros de JS", jsErrors(p.errors).length === 0, jsErrors(p.errors).join("|"));
  p.w.close();
  p = await open("/pages/profissoes/profissoes.html?areaId=1");
  await waitFor(() => p.d.querySelectorAll("#list .profession-card").length === 3);
  ok("catalogo: filtro por area via URL -> 3", p.d.querySelectorAll("#list .profession-card").length === 3);
  p.w.close();

  // ---- Protecao de rota privada (sem sessao) ----
  p = await open("/pages/perfil/perfil.html");
  await sleep(800);
  ok("perfil sem login: nao renderiza conteudo privado", !p.d.querySelector("#sidebar-nav button"));
  p.w.close();

  // ---- Questionario completo ----
  p = await open("/pages/questionario/questionario.html", session);
  await waitFor(() => p.d.querySelectorAll(".question").length === 3);
  ok("questionario: etapa 1 com 3 perguntas e 5 paradas", p.d.querySelectorAll(".question").length === 3 && p.d.querySelectorAll(".route-stop").length === 5);
  const nextBtn = () => [...p.d.querySelectorAll(".quiz-actions .btn-primary")][0];
  nextBtn().click();
  await sleep(300);
  ok("questionario: bloqueia avancar sem responder", p.d.querySelectorAll(".question.missing").length === 3 && /Etapa 1 de 5/.test(p.d.querySelector(".progress-text").textContent));
  for (let step = 1; step <= 5; step++) {
    await waitFor(() => new RegExp("Etapa " + step + " de 5").test(p.d.querySelector(".progress-text")?.textContent || ""));
    p.d.querySelectorAll(".question").forEach((q, i) => { const radios = q.querySelectorAll("input[type=radio]"); const r = radios[(step + i) % 4]; r.checked = true; r.dispatchEvent(new p.w.Event("change", { bubbles: true })); });
    if (step === 1) { // salvar progresso
      [...p.d.querySelectorAll(".quiz-actions .btn-secondary")][0].click(); await sleep(500);
    }
    nextBtn().click();
    await sleep(700);
  }
  const hist = await api("GET", "/results/history", null, session.token);
  ok("questionario: finalizar gerou resultado no banco", hist.success && hist.data.items.length === 1, JSON.stringify(hist).slice(0, 200));
  ok("questionario: sem erros de JS (exceto navegacao)", jsErrors(p.errors).length === 0, jsErrors(p.errors).join("|"));
  p.w.close();

  // ---- Retomada: nova tentativa responde 1 pergunta e reabre ----
  const rid = hist.data.items[0].resultId;

  // ---- Resultado ----
  p = await open("/pages/resultado/resultado.html?id=" + rid, session);
  await waitFor(() => p.d.querySelectorAll(".area-card").length >= 3);
  ok("resultado: 3 areas principais com percentual", p.d.querySelectorAll(".result-section .grid-3 .area-card").length === 3 && /%/.test(p.d.querySelector(".area-card .score").textContent));
  ok("resultado: aviso de indicador orientativo", /orientativos/.test(p.d.querySelector(".alert-note").textContent));
  ok("resultado: profissoes sugeridas (6)", p.d.querySelectorAll(".prof-item").length === 6);
  ok("resultado: outras areas (3)", p.d.querySelectorAll(".grid-2 .card").length === 3);
  ok("resultado: sem erros de JS", jsErrors(p.errors).length === 0, jsErrors(p.errors).join("|"));
  console.log("        areas:", [...p.d.querySelectorAll(".result-section .grid-3 .area-card h3")].map((e) => e.textContent).join(" | "));
  p.w.close();
  p = await open("/pages/resultado/resultado.html?id=999999", session);
  await waitFor(() => p.d.querySelector(".alert-error"));
  ok("resultado inexistente mostra erro amigavel", /não encontrado/i.test(p.d.querySelector(".alert-error")?.textContent || ""));
  p.w.close();

  // ---- Perfil ----
  p = await open("/pages/perfil/perfil.html", session);
  await waitFor(() => p.d.querySelectorAll("#resumo-body .area-card").length === 3);
  ok("perfil: nome na sidebar", p.d.getElementById("sidebar-name").textContent === "Maria da Silva");
  ok("perfil: resumo mostra 3 areas de maior afinidade", p.d.querySelectorAll("#resumo-body .area-card").length === 3);
  ok("perfil: header mostra usuario logado", p.d.querySelector("[data-user]").hidden === false && p.d.getElementById("header-user-name").textContent === "Maria");
  [...p.d.querySelectorAll("#sidebar-nav button")].find((b) => /Dados/.test(b.textContent)).click();
  const f = p.d.getElementById("profile-form");
  f.elements.namedItem("city").value = "Campina Grande"; f.elements.namedItem("educationLevel").value = "superior-incompleto"; f.elements.namedItem("birthDate").value = "2003-04-12";
  f.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await waitFor(() => p.d.querySelector("#dados-alert .alert-success"));
  ok("perfil: atualizar dados mostra sucesso", !!p.d.querySelector("#dados-alert .alert-success"));
  const me = await api("GET", "/users/me", null, session.token);
  ok("perfil: dados persistidos no banco", me.data.user.city === "Campina Grande" && me.data.user.educationLevel === "superior-incompleto" && me.data.user.birthDate === "2003-04-12");
  [...p.d.querySelectorAll("#sidebar-nav button")].find((b) => /Hist/.test(b.textContent)).click();
  await waitFor(() => p.d.querySelectorAll("#historico-body .history-item").length === 1);
  ok("perfil: historico lista 1 avaliacao", p.d.querySelectorAll("#historico-body .history-item").length === 1);
  ok("perfil: sem erros de JS", jsErrors(p.errors).length === 0, jsErrors(p.errors).join("|"));
  p.w.close();

  // ---- Login e cadastro pela interface ----
  p = await open("/pages/login/login.html");
  await waitFor(() => p.d.querySelector(".site-header .brand")); await sleep(300);
  const lf = p.d.getElementById("login-form");
  lf.elements.namedItem("email").value = "invalido"; lf.elements.namedItem("password").value = "";
  lf.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await sleep(200);
  ok("login: validacao de campos no navegador", p.d.querySelectorAll(".field.has-error").length === 2);
  lf.elements.namedItem("email").value = email; lf.elements.namedItem("password").value = "SenhaErrada1";
  lf.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await waitFor(() => p.d.querySelector("#form-alert .alert-error"));
  ok("login: credenciais erradas mostram mensagem", /inválidos/.test(p.d.querySelector("#form-alert .alert-error")?.textContent || ""));
  lf.elements.namedItem("password").value = "Senha1234";
  lf.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await waitFor(() => p.w.localStorage.getItem("rv_token"));
  ok("login: sucesso grava sessao", !!p.w.localStorage.getItem("rv_token"));
  p.w.close();

  p = await open("/pages/cadastro/cadastro.html");
  await waitFor(() => p.d.querySelector(".site-header .brand")); await sleep(300);
  const rf = p.d.getElementById("register-form");
  rf.elements.namedItem("name").value = "Joao Teste"; rf.elements.namedItem("email").value = email; rf.elements.namedItem("password").value = "Senha1234"; rf.elements.namedItem("confirm").value = "Senha1234";
  rf.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await waitFor(() => p.d.querySelector("#register-form .has-error, #form-alert .alert-error"));
  ok("cadastro: e-mail duplicado mostra erro do servidor", !!p.d.querySelector("#form-alert .alert-error, #register-form .has-error"));
  rf.elements.namedItem("confirm").value = "Outra1234";
  rf.dispatchEvent(new p.w.Event("submit", { cancelable: true }));
  await sleep(200);
  ok("cadastro: confirmacao diferente e bloqueada", /não coincidem/.test(p.d.querySelector("#register-form .field-error:not(:empty)")?.textContent || ""));
  p.w.close();

  console.log(`\nUI (jsdom): ${pass} passaram, ${fail} falharam.`);
  process.exit(fail ? 1 : 0);
})().catch((e) => { console.error("ERRO NO TESTE:", e); process.exit(2); });
