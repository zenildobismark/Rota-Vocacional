/*
 * Inicializacao comum das paginas: protege rotas privadas e carrega os componentes
 * compartilhados (header e footer) a partir de /components.
 * Uso:  RV.initPage({ active: "perfil", requireAuth: true }).then(() => { ... });
 */
(function (RV) {
  "use strict";

  function loadCss(href) {
    if (document.querySelector('link[href="' + href + '"]')) return;
    const l = document.createElement("link");
    l.rel = "stylesheet";
    l.href = href;
    document.head.appendChild(l);
  }

  async function loadComponent(containerId, name) {
    const host = document.getElementById(containerId);
    if (!host) return;
    loadCss("/components/" + name + "/" + name + ".css");
    const res = await fetch("/components/" + name + "/" + name + ".html");
    host.innerHTML = await res.text();    // HTML estatico do proprio projeto (sem dados de usuario)
  }

  RV.loadComponent = loadComponent;

  RV.initPage = async function (options) {
    const o = options || {};
    if (o.requireAuth && !RV.auth.isLoggedIn()) {
      RV.auth.redirectToLogin();
      return new Promise(() => {});        // interrompe a pagina enquanto redireciona
    }
    await Promise.all([loadComponent("app-header", "header"), loadComponent("app-footer", "footer")]);
    RV.header.init(o.active);
    RV.footer.init();
  };
})((window.RV = window.RV || {}));
