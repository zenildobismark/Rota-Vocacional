(function (RV) {
  "use strict";
  RV.footer = {
    init() {
      const y = document.getElementById("footer-year");
      if (y) y.textContent = "© " + new Date().getFullYear();
    },
  };
})((window.RV = window.RV || {}));
