# Frontend — Rota Vocacional

HTML5, CSS3 e JavaScript puros (sem frameworks, sem TypeScript, sem etapa de build). Consome a API REST por `fetch`.

## Como abrir
O jeito mais simples: deixe o servidor C++ servir o frontend (`FRONTEND_DIR=../frontend` no `backend/.env`) e acesse
**http://localhost:8080**. Detalhes no `README.md` da raiz.

> As páginas usam caminhos absolutos (`/css/...`, `/pages/...`), então precisam ser servidas pela **raiz** de um servidor HTTP.
> Abrir os arquivos com duplo clique (`file://`) **não funciona**.

## Organização
| Pasta | Conteúdo |
|---|---|
| `index.html` + `pages/home/` | Página inicial |
| `pages/<pagina>/` | `html`, `css` e `js` próprios de cada página (login, cadastro, recuperar-senha, questionario, resultado, profissoes, perfil) |
| `components/` | `header`, `footer`, `sidebar` (HTML+CSS+JS) e `cards` (CSS+JS) reutilizáveis |
| `css/` | `variables.css` (tokens), `reset.css`, `global.css`, `responsive.css` |
| `js/config.js` | URL da API (`API_BASE_URL`) |
| `js/api/` | `api.js` (cliente `fetch`), `auth-api.js`, `data-api.js` |
| `js/services/` | `auth-service.js` (sessão e proteção de páginas) |
| `js/utils/` | `helpers.js` (DOM seguro, toast…), `validation.js` |
| `js/main.js` | `RV.initPage()` — protege rotas e carrega header/footer |
| `tests/` | Teste de fluxo da interface em jsdom (opcional) |

## Convenções
- Todos os scripts são "clássicos" (não módulos) e compartilham o namespace `window.RV`; a ordem das tags `<script>` importa.
- Nenhum dado vindo da API entra na página via `innerHTML`: o DOM é montado com `RV.h()` / `textContent` (evita XSS).
- Nenhuma regra de negócio no navegador: o cálculo de afinidade é feito no backend.
- A validação em `js/utils/validation.js` serve só para dar retorno rápido; a validação oficial é a do backend.
