/* Menu lateral do perfil: troca entre paineis sem recarregar a pagina. */
(function (RV) {
  "use strict";
  RV.sidebar = {
    // items: [{id, label}]; onSelect(id) e chamado ao clicar.
    init(user, items, onSelect, initialId) {
      document.getElementById("sidebar-name").textContent = user.name;
      document.getElementById("sidebar-email").textContent = user.email;
      document.getElementById("sidebar-avatar").textContent = (user.name || "?").charAt(0).toUpperCase();
      const nav = document.getElementById("sidebar-nav");
      const buttons = items.map((it) => {
        const b = RV.h("button", { type: "button", dataset: { id: it.id } }, it.label);
        b.addEventListener("click", () => select(it.id));
        nav.appendChild(b);
        return b;
      });
      function select(id) {
        buttons.forEach((b) => b.setAttribute("aria-current", String(b.dataset.id === id)));
        onSelect(id);
      }
      select(initialId || items[0].id);
      return { select };
    },
  };
})((window.RV = window.RV || {}));
