/* Funcoes utilitarias compartilhadas. */
(function (RV) {
  "use strict";

  // Cria elementos DOM com seguranca (sem innerHTML): h("div", {class:"x"}, "texto", outroNo)
  function h(tag, attrs, ...children) {
    const el = document.createElement(tag);
    Object.entries(attrs || {}).forEach(([k, v]) => {
      if (v == null || v === false) return;
      if (k === "class") el.className = v;
      else if (k === "style" && typeof v === "object") Object.assign(el.style, v);
      else if (k.startsWith("on") && typeof v === "function") el.addEventListener(k.slice(2).toLowerCase(), v);
      else if (k === "dataset") Object.assign(el.dataset, v);
      else el.setAttribute(k, v === true ? "" : v);
    });
    children.flat().forEach((c) => {
      if (c == null || c === false) return;
      el.appendChild(c instanceof Node ? c : document.createTextNode(String(c)));
    });
    return el;
  }

  function clear(el) { while (el.firstChild) el.removeChild(el.firstChild); return el; }

  function formatDate(iso) {
    if (!iso) return "";
    const d = new Date(iso);
    return d.toLocaleDateString("pt-BR", { day: "2-digit", month: "long", year: "numeric" });
  }

  function formatPercent(n) { return Number(n).toLocaleString("pt-BR", { minimumFractionDigits: 0, maximumFractionDigits: 1 }) + "%"; }

  function toast(message, type) {
    let region = document.querySelector(".toast-region");
    if (!region) {
      region = h("div", { class: "toast-region", role: "status", "aria-live": "polite" });
      document.body.appendChild(region);
    }
    const t = h("div", { class: "toast" + (type === "error" ? " error" : "") }, message);
    region.appendChild(t);
    setTimeout(() => t.remove(), 4500);
  }

  function showAlert(container, message, type) {
    clear(container);
    if (!message) return;
    container.appendChild(h("div", { class: "alert alert-" + (type || "error"), role: type === "success" ? "status" : "alert" }, message));
  }

  function setLoading(button, loading, text) {
    if (loading) { button.dataset.label = button.textContent; button.disabled = true; button.textContent = text || "Aguarde…"; }
    else { button.disabled = false; if (button.dataset.label) button.textContent = button.dataset.label; }
  }

  function debounce(fn, ms) {
    let t;
    return (...a) => { clearTimeout(t); t = setTimeout(() => fn(...a), ms); };
  }

  function queryParam(name) { return new URLSearchParams(window.location.search).get(name); }

  function loadingBlock(text) { return h("div", { class: "loading", role: "status" }, h("span", { class: "spinner" }), text || "Carregando…"); }

  RV.h = h;
  RV.util = { clear, formatDate, formatPercent, toast, showAlert, setLoading, debounce, queryParam, loadingBlock };
})((window.RV = window.RV || {}));
