(function (RV) {
  "use strict";
  RV.initPage({ active: "home" }).then(async () => {
    const grid = document.getElementById("areas-grid");
    try {
      const data = await RV.dataApi.areas();
      RV.util.clear(grid);
      data.items.forEach((a) => grid.appendChild(RV.cards.area(a, { href: "/pages/profissoes/profissoes.html?areaId=" + a.id })));
    } catch (e) {
      RV.util.showAlert(grid, e.message, "error");
    }
  });
})(window.RV);
