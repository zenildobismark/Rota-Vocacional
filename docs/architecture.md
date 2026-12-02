# Arquitetura e decisões — Rota Vocacional

## 1. Visão geral

```
Navegador ──fetch/JSON──▶ Crow (C++) ──────────────────────────────▶ MySQL
 (HTML/CSS/JS)            Controller → Service → Repository   (prepared statements)
```

Em desenvolvimento há **um único processo** (`rota_server`) que expõe a API em `/api/*` e, opcionalmente (`FRONTEND_DIR`), entrega os arquivos do frontend. Isso elimina CORS no uso normal.

### Camadas do backend (`backend/src`)

| Camada | Responsabilidade | Não deve fazer |
|---|---|---|
| `controllers/` | Rotas HTTP, leitura do corpo/parâmetros, chamada ao service, resposta JSON | Regras de negócio, SQL |
| `dtos/` | `RequestDtos` (JSON → struct validada) e `ResponseDtos` (model → JSON) | Acessar banco |
| `services/` | Regras de negócio: autenticação, questionário, **afinidade vocacional**, perfil, catálogo | SQL direto, detalhes HTTP |
| `repositories/` | SQL parametrizado e mapeamento linha → model | Regras de negócio |
| `models/` | Estruturas das entidades | Lógica |
| `middlewares/` | `AuthGuard` (exige token válido/não revogado), `CorsMiddleware` | — |
| `config/database.*` | Pool de conexões MySQL + `Connection::query()` com *prepared statements* e transações RAII | — |
| `utils/` | `Env` (.env), `Crypto` (libsodium), `Jwt`, `Validation`, `Responses`, `HttpError` | — |

Montagem em `main.cpp`: repositories → services → controllers (injeção por construtor, sem variáveis globais de estado).

### Tratamento centralizado de erros
Services e repositories lançam `HttpError(status, code, mensagem, detalhes)`. Cada rota executa seu handler dentro de `http::safe(...)`, que converte qualquer exceção em:

```json
{ "success": false, "error": { "code": "VALIDATION_ERROR", "message": "...", "details": { "email": "..." } } }
```
Erros de banco e exceções inesperadas viram `500` genérico (detalhe apenas no log do servidor, nunca na resposta).

> O Crow não define o status HTTP `422`; por isso erros de validação usam `400` com `code: "VALIDATION_ERROR"`.

## 2. Modelo de dados

```
users ─┬─< questionnaire_responses ─┬─< answers >── question_options >── questions >── questionnaires
       │                            └── vocational_results ─┬─< result_areas   >── professional_areas
       ├─< password_resets                                  ├─< result_traits  >── traits
       └ (revoked_tokens: jti)                              └─< result_professions >── professions >── professional_areas
traits ─< option_traits >─ question_options        professional_areas ─< area_traits >─ traits
professions ─< profession_related_areas >─ professional_areas
```

Mapeamento com as entidades pedidas: `users`, `questions`, `question_options`, `answers`, `questionnaires`, `questionnaire_responses` (cada tentativa de um usuário), `professions`, `professional_areas`, `vocational_results`, `result_professions`. Foram acrescentadas `traits`, `option_traits`, `area_traits` (dados do algoritmo), `result_areas`, `result_traits`, `profession_related_areas`, `password_resets`, `revoked_tokens` e `schema_migrations`.

Integridade e desempenho:
- Chaves estrangeiras em todas as relações; `answers` usa FK composta `(question_id, option_id) → question_options(question_id, id)`, garantindo que a alternativa pertence à pergunta.
- `UNIQUE (response_id, question_id)` em `answers` (uma resposta por pergunta) e `UNIQUE (response_id)` em `vocational_results` (um resultado por tentativa).
- Índices para as consultas frequentes: usuário+status, usuário+data, área da profissão, nome da profissão, ordem das perguntas.
- Datas em UTC (a conexão executa `SET time_zone = '+00:00'`); a API devolve ISO‑8601 (`2026-11-24T10:30:00Z`).
- Versionamento: `database/migrations/V001__criar_tabelas.sql` é a fonte da estrutura; `schema.sql` = `CREATE DATABASE` + V001 (necessário porque o Workbench não executa `SOURCE`). Novas mudanças viram `V002__...sql`, `V003__...sql`, registradas em `schema_migrations`.

## 3. O algoritmo de afinidade (`VocationalAffinityService`)

Regra de negócio **no backend**, em classe pura (sem banco/rede), coberta por testes unitários. Passo a passo:

1. **Nível por característica.** Cada alternativa tem pesos (0–3) para características (`option_traits`), por exemplo “Programar e automatizar tarefas” → tecnologia 3, raciocínio lógico 1.
   - `ganho(t)` = soma dos pesos de `t` nas alternativas **escolhidas**;
   - `possível(t)` = soma, nas perguntas **respondidas**, do maior peso de `t` entre as alternativas da pergunta;
   - `nível(t) = ganho(t) / possível(t)` (0 a 1). Se `possível(t) = 0`, a característica não foi medida e é ignorada.
2. **Afinidade por área.** Cada área tem um perfil (`area_traits`, peso 1–5 por característica). `afinidade(a) = Σ peso(a,t)·nível(t) / Σ peso(a,t)` (só características medidas). O percentual é `afinidade × 100`, com uma casa decimal.
3. **Explicação.** Características da área com `nível ≥ 50%` (as 3 de maior contribuição `peso×nível`) são citadas como motivo; características importantes (`peso ≥ 4`) com `nível < 34%` aparecem como “aspectos que apareceram menos”.
4. **Profissões sugeridas.** Nota = afinidade da área principal; áreas relacionadas contam com fator 0,85. Ordena e devolve as 6 melhores.
5. **Desempate** estável por id; o resultado é determinístico.

Garantias: depende apenas das respostas efetivamente dadas; percentuais ficam entre 0 e 100; o resultado inclui o aviso de que são indicadores orientativos.

Limitação assumida: o questionário é de escolha única (as alternativas “competem” entre si), então o resultado mede **preferência relativa**, não nível absoluto de habilidade.

## 4. Como editar o questionário sem mexer no código

Tudo vem do banco. Exemplos (ajuste ids com `SELECT`):

```sql
USE rota_vocacional;
SET @qid = (SELECT id FROM questionnaires WHERE code = 'vocacional-v1');

-- Adicionar uma pergunta (etapa 3) e alternativas
INSERT INTO questions (questionnaire_id, code, step_number, step_title, step_description, text, display_order)
VALUES (@qid, 'Q16', 3, 'Habilidades percebidas', 'Em que você acredita ser bom?', 'Nova pergunta?', 16);
SET @q = LAST_INSERT_ID();
INSERT INTO question_options (question_id, code, label, display_order) VALUES (@q,'A','Alternativa A',1),(@q,'B','Alternativa B',2);
-- pesos: alternativa A pesa 3 em tecnologia
INSERT INTO option_traits (option_id, trait_id, weight)
SELECT o.id, t.id, 3 FROM question_options o, traits t WHERE o.question_id=@q AND o.code='A' AND t.slug='tecnologia';

-- Editar texto / desativar / remover
UPDATE questions SET text = 'Novo texto' WHERE questionnaire_id=@qid AND code='Q05';
UPDATE questions SET is_active = 0 WHERE questionnaire_id=@qid AND code='Q16';   -- some do questionário
```

Observações: perguntas desativadas deixam de aparecer e de contar no cálculo; tentativas já concluídas mantêm o resultado gravado. Para uma revisão grande, crie um novo registro em `questionnaires` com `version` maior (o backend usa o ativo de maior versão). O script opcional `database/tools/generate_seed.py` regenera os seeds a partir de dados compactos.

## 5. Segurança

| Tema | Implementação |
|---|---|
| Senhas | Argon2id (libsodium, `OPSLIMIT/MEMLIMIT_INTERACTIVE`), com sal embutido; nunca devolvidas pela API |
| Autenticação | JWT HS256 assinado com `JWT_SECRET` (≥ 32 caracteres, obrigatório), com `exp` e `jti`; rejeita `alg` diferente de HS256 |
| Logout | O `jti` entra em `revoked_tokens`; o `AuthGuard` consulta a lista a cada requisição |
| Rotas privadas | `AuthGuard::require()` em todas as rotas de usuário, questionário e resultado |
| Autorização | Todas as consultas de tentativas e resultados filtram por `user_id`; acessar dado de outro usuário devolve `404` |
| SQL Injection | 100% *prepared statements* (`?`), inclusive em busca (`LIKE` com curingas escapados), `LIMIT`/`OFFSET` |
| Enumeração de contas | Mesma resposta no “esqueci a senha” exista ou não o e-mail; hash fictício no login para tempo semelhante |
| Força bruta | Limite de 8 falhas de login por e-mail em 10 min (`429`), em memória |
| Recuperação de senha | Token aleatório de 256 bits, só o SHA‑256 é guardado, uso único, validade configurável (30 min), pedidos antigos invalidados |
| Segredos | `.env` fora do Git; sem segredos no código; erros internos não vazam detalhes |
| XSS no frontend | DOM montado com `textContent`/`RV.h()`; nunca `innerHTML` com dados da API |
| Redirecionamento após login | `next` só aceita caminhos internos |
| Duplo envio ao finalizar | `UPDATE ... WHERE status='in_progress'` age como trava; chamar de novo devolve o mesmo resultado |

## 6. Principais decisões

- **Crow** em vez de Drogon: *header-only*, instalação simples no Windows via vcpkg.
- **API C do MySQL** direta (em vez de Connector/C++): suporta *prepared statements*, usa a biblioteca instalada com o próprio MySQL Server e evita dependência extra.
- **libsodium** para hash, HMAC e aleatoriedade: uma única biblioteca auditada, sem escrever criptografia própria.
- **Cálculo em classe pura** (`VocationalAffinityService`): testável sem banco, explicável e determinístico.
- **Conteúdo do questionário em tabelas** (e não em código): permite evoluir perguntas/pesos por SQL ou futuro painel admin.
- **Frontend com scripts clássicos** e namespace `RV` (sem ES modules): funciona em qualquer servidor estático, mesmo com tipos MIME mal configurados no Windows.
- **Servir o frontend pelo backend**: evita CORS no uso normal (veja a limitação do pré-voo no README).
- **Notas de extensão:** `IEmailSender` (e-mail real), novas migrations `V00N`, endpoints administrativos (CRUD de perguntas/profissões) sobre os repositories existentes.
