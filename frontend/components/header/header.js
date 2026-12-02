/* Cabecalho: destaca a pagina atual, alterna menu movel e mostra o estado de login. */
(function (RV) {
  "use strict";
  RV.header = {
    init(active) {
      const root = document.querySelector(".site-header");
      if (!root) return;

      root.querySelectorAll("[data-nav]").forEach((a) => {
        if (a.dataset.nav === active) a.setAttribute("aria-current", "page");
      });

      const toggle = root.querySelector(".nav-toggle"), nav = root.querySelector(".site-nav");
      toggle.addEventListener("click", () => {
        const open = nav.classList.toggle("open");
        toggle.setAttribute("aria-expanded", String(open));
      });

      const user = RV.auth.isLoggedIn() ? RV.auth.getUser() : null;
      root.querySelector("[data-guest]").hidden = !!user;
      root.querySelector("[data-user]").hidden = !user;
      if (user) {
        const first = (user.name || "").trim().split(/\s+/)[0] || "Conta";
        root.querySelector("#header-user-name").textContent = first;
        root.querySelector("#header-avatar").textContent = first.charAt(0).toUpperCase();
        root.querySelector("#logout-btn").addEventListener("click", () => RV.auth.logout());
      }
    },
  };
})((window.RV = window.RV || {}));
