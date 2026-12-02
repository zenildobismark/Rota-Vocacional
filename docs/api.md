# Referência da API REST — Rota Vocacional

Base: `http://localhost:8080/api` · Formato: JSON (`Content-Type: application/json`) · Autenticação: `Authorization: Bearer <token>`.

## Convenções

Sucesso:
```json
{ "success": true, "data": { ... } }
```
Erro:
```json
{ "success": false, "error": { "code": "VALIDATION_ERROR", "message": "Há campos inválidos na requisição.", "details": { "email": "Informe um e-mail válido." } } }
```

| Status | Quando |
|---|---|
| 200 / 201 | Sucesso / criado |
| 400 | JSON inválido, parâmetro inválido ou erro de validação (`VALIDATION_ERROR`, `INVALID_JSON`, `MISSING_ANSWERS`, `INVALID_RESET_TOKEN`) |
| 401 | Sem token, token inválido/expirado/revogado ou credenciais erradas (`UNAUTHORIZED`, `INVALID_CREDENTIALS`) |
| 404 | Recurso inexistente **ou de outro usuário** (`NOT_FOUND`) |
| 409 | Conflito (`EMAIL_ALREADY_EXISTS`, `QUESTIONNAIRE_COMPLETED`) |
| 429 | Excesso de tentativas de login (`TOO_MANY_REQUESTS`) |
| 500 | Erro interno/banco (`INTERNAL_ERROR`, `DATABASE_ERROR`) |

Datas em ISO‑8601 UTC. Campos em `camelCase`. Rotas desconhecidas devolvem `404` em JSON.

---

## Sistema

### `GET /api/health` — público
`200` → `{"data":{"status":"ok","database":"ok"}}` (falha de banco → `500`).

## Autenticação

### `POST /api/auth/register` — público
Corpo: `{ "name": "Ana Souza", "email": "ana@exemplo.com", "password": "Senha1234" }`
Regras: nome 2–120 caracteres; e-mail válido; senha 8–72 caracteres com letra e número.
`201` → `{ "user": {id,name,email,birthDate,city,educationLevel,createdAt}, "token": "...", "tokenType": "Bearer", "expiresAt": 1790000000 }`
Erros: `400` validação (com `details`), `409 EMAIL_ALREADY_EXISTS`.

### `POST /api/auth/login` — público
Corpo: `{ "email", "password" }` → `200` mesmo formato do cadastro. `401 INVALID_CREDENTIALS`; `429` após 8 falhas em 10 min.

### `POST /api/auth/logout` — privado
Revoga o token atual. `200` → `{"message":"Sessão encerrada com sucesso."}`. O mesmo token passa a receber `401`.

### `POST /api/auth/forgot-password` — público
Corpo: `{ "email" }` → sempre `200` (não revela se o e-mail existe). Se existir, gera um token e chama `IEmailSender` (hoje imprime o link no console do servidor).

### `POST /api/auth/reset-password` — público
Corpo: `{ "token": "...", "newPassword": "NovaSenha99" }` → `200`. Token inválido, expirado ou já usado → `400 INVALID_RESET_TOKEN`.

## Usuário

### `GET /api/users/me` — privado
`200` → `{ "user": { id, name, email, birthDate, city, educationLevel, createdAt } }`

### `PUT /api/users/me` — privado
Corpo: `{ "name": "Ana", "birthDate": "2001-05-10" | null, "city": "Campina Grande" | null, "educationLevel": "medio" | null, "currentPassword": "...", "newPassword": "..." }`
- `name` obrigatório. Campos opcionais ausentes/`null` são limpos.
- `educationLevel`: `fundamental`, `medio`, `tecnico`, `superior-incompleto`, `superior`, `pos-graduacao`.
- `birthDate`: `AAAA-MM-DD`, não pode ser futura. Para trocar a senha envie `currentPassword` **e** `newPassword`.
`200` → `{ "user": {...} }`.

## Questionário

### `GET /api/questions` — privado
Perguntas do questionário ativo (sem os pesos do algoritmo).
```json
{ "questionnaire": {"id":1,"code":"vocacional-v1","title":"...","version":1},
  "questions": [ { "id": 1, "code": "Q01", "step": 1, "stepTitle": "Interesses pessoais", "stepDescription": "...",
                   "text": "Em um tempo livre...", "required": true,
                   "options": [ {"id":1,"code":"A","label":"..."} ] } ] }
```

### `POST /api/questionnaires` — privado
Inicia uma tentativa **ou retoma a que está em andamento** (sempre `201`). Corpo: `{}`.
`201` → `{ id, questionnaireId, status: "in_progress", startedAt, updatedAt, completedAt, answeredCount, resultId, answers: [{questionId, optionId}] }`

### `GET /api/questionnaires` — privado
`200` → `{ "items": [ ...tentativas do usuário, mais recentes primeiro... ] }`

### `GET /api/questionnaires/{id}` — privado
Tentativa com as respostas salvas. `404` se não existir ou for de outro usuário.

### `POST /api/questionnaires/{id}/answers` — privado
Salva (ou altera) respostas — pode ser parcial ("salvar progresso").
Corpo: `{ "answers": [ { "questionId": 1, "optionId": 3 } ] }` (1 a 200 itens, sem perguntas repetidas)
`200` → tentativa atualizada. Erros: `400` (alternativa que não pertence à pergunta, pergunta inexistente), `409 QUESTIONNAIRE_COMPLETED`.

### `POST /api/questionnaires/{id}/complete` — privado
Valida as perguntas obrigatórias, **calcula a afinidade no Service**, grava e devolve o resultado. Idempotente (chamar novamente devolve o mesmo resultado).
`200` → `{ "result": <Resultado> }`. Faltando respostas: `400 MISSING_ANSWERS` com `details.missingQuestionIds`.

### `GET /api/questionnaires/{id}/results` — privado
`200` → `{ "result": <Resultado> }`; `404` se ainda não concluído.

## Resultados

### `GET /api/results/history` — privado
`200` → `{ "items": [ { resultId, questionnaireResponseId, createdAt, topAreas: [<Área com percentual>] } ] }` (mais recentes primeiro; 3 áreas por item).

### `GET /api/results/{id}` — privado
`200` → `{ "result": <Resultado> }`; resultados de outros usuários → `404`.

**Objeto Resultado**
```json
{ "id": 12, "questionnaireResponseId": 30, "createdAt": "2026-11-25T01:20:00Z",
  "disclaimer": "Os percentuais são indicadores orientativos...",
  "topAreas":   [ { "id": 7, "slug": "ciencias", "name": "Ciências e Pesquisa", "description": "...", "icon": "🔬", "color": "#3BA3D0",
                    "rank": 1, "percent": 44.7, "explanation": "Suas respostas indicaram forte presença de ..." } ],
  "otherAreas": [ ...ranks 4 a 6... ],
  "allAreas":   [ ...as 8 áreas... ],
  "traits":     [ { "id": 1, "slug": "tecnologia", "name": "Afinidade com tecnologia", "kind": "interesse", "description": "...", "rank": 1, "percent": 66.7 } ],
  "dominantInterests": [ ...3 características de kind "interesse"... ],
  "dominantSkills":    [ ...3 características de kind "habilidade"... ],
  "professions": [ { "id": 21, "name": "Biólogo(a)", "areaName": "Ciências e Pesquisa", "rank": 1, "percent": 44.7 } ] }
```

## Catálogo (público)

### `GET /api/professions`
Parâmetros: `q` (trecho do nome; ignora maiúsculas e acentos), `areaId`, `page` (≥1, padrão 1), `pageSize` (1–100, padrão 50).
`200` → `{ "items": [<Profissão>], "total": 24, "page": 1, "pageSize": 50 }`. Valor numérico inválido → `400`.

### `GET /api/professions/{id}`
`200` → `{ "profession": <Profissão> }`; `404` se não existir.

**Objeto Profissão**
```json
{ "id": 4, "slug": "medico", "name": "Médico(a)", "description": "...",
  "area": { "id": 2, "slug": "saude", "name": "Saúde e Bem-estar" },
  "activities": ["..."], "skills": ["..."], "education": "...", "workPossibilities": ["..."],
  "relatedAreas": [ { "id": 7, "slug": "ciencias", "name": "Ciências e Pesquisa", "description": "...", "icon": "🔬", "color": "#3BA3D0" } ] }
```
(A listagem traz os mesmos campos.)

### `GET /api/professional-areas`
`200` → `{ "items": [ { id, slug, name, description, icon, color } ] }` (8 áreas).

---

## CORS
O header `Access-Control-Allow-Origin` é enviado com o valor de `CORS_ORIGIN`. Veja a limitação do pré-voo (`OPTIONS`) no README (seção 21): prefira servir o frontend pelo próprio backend.
