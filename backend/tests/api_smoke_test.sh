#!/usr/bin/env bash
# Teste de integracao da API (usa curl + python3 para ler JSON). Requer o servidor rodando.
# Uso: bash backend/tests/api_smoke_test.sh [http://localhost:8080]
BASE="${1:-http://localhost:8080}/api"
PASS=0; FAIL=0
EMAIL="teste.$(date +%s)$RANDOM@exemplo.com"
EMAIL2="outro.$(date +%s)$RANDOM@exemplo.com"
jget() { python3 -c "import sys,json; d=json.load(sys.stdin)
for k in sys.argv[1].split('.'):
    d = d[int(k)] if isinstance(d,list) else d.get(k)
    if d is None: break
print('' if d is None else d)" "$1"; }
call() { # metodo caminho [token] [corpo] -> grava corpo em /tmp/resp.json e imprime status
  local m="$1" p="$2" t="$3" b="$4"; local args=(-s -o /tmp/resp.json -w "%{http_code}" -X "$m" "$BASE$p" -H "Content-Type: application/json")
  [ -n "$t" ] && args+=(-H "Authorization: Bearer $t"); [ -n "$b" ] && args+=(-d "$b"); curl "${args[@]}"; }
check() { if [ "$2" = "$3" ]; then PASS=$((PASS+1)); echo "[OK]    $1"; else FAIL=$((FAIL+1)); echo "[FALHA] $1 (esperado '$3', obtido '$2')"; fi; }

check "health"                         "$(call GET /health)" 200
check "cadastro invalido (400)"        "$(call POST /auth/register '' '{"name":"A","email":"x","password":"123"}')" 400
check "cadastro valido (201)"          "$(call POST /auth/register '' "{\"name\":\"Ana Souza\",\"email\":\"$EMAIL\",\"password\":\"Senha1234\"}")" 201
TOKEN=$(jget data.token < /tmp/resp.json)
check "senha nao e devolvida"          "$(jget data.user.passwordHash < /tmp/resp.json)" ""
check "e-mail duplicado (409)"         "$(call POST /auth/register '' "{\"name\":\"Ana\",\"email\":\"$EMAIL\",\"password\":\"Senha1234\"}")" 409
check "login senha errada (401)"       "$(call POST /auth/login '' "{\"email\":\"$EMAIL\",\"password\":\"errada123\"}")" 401
check "login correto (200)"            "$(call POST /auth/login '' "{\"email\":\"$EMAIL\",\"password\":\"Senha1234\"}")" 200
TOKEN=$(jget data.token < /tmp/resp.json)
check "rota privada sem token (401)"   "$(call GET /users/me)" 401
check "rota privada com token (200)"   "$(call GET /users/me "$TOKEN")" 200
check "perfil: nome"                   "$(jget data.user.name < /tmp/resp.json)" "Ana Souza"
check "atualizar perfil (200)"         "$(call PUT /users/me "$TOKEN" '{"name":"Ana Souza Lima","birthDate":"2001-05-10","city":"Campina Grande","educationLevel":"medio"}')" 200
check "perfil atualizado"              "$(jget data.user.city < /tmp/resp.json)" "Campina Grande"
check "data futura invalida (400)"     "$(call PUT /users/me "$TOKEN" '{"name":"Ana","birthDate":"2999-01-01"}')" 400
check "catalogo publico (200)"         "$(call GET /professions)" 200
check "catalogo: 24 profissoes"        "$(jget data.total < /tmp/resp.json)" 24
check "busca por nome sem acento"      "$(call GET '/professions?q=medico')" 200
check "busca encontra Medico"          "$(jget data.items.0.name < /tmp/resp.json)" "Médico(a)"
check "filtro por area (200)"          "$(call GET '/professions?areaId=1')" 200
check "filtro por area: 3 itens"       "$(jget data.total < /tmp/resp.json)" 3
check "areaId invalido (400)"          "$(call GET '/professions?areaId=abc')" 400
check "profissao inexistente (404)"    "$(call GET /professions/9999)" 404
check "areas profissionais (200)"      "$(call GET /professional-areas)" 200
check "perguntas exigem login (401)"   "$(call GET /questions)" 401
check "perguntas (200)"                "$(call GET /questions "$TOKEN")" 200
python3 - <<'PY'
import json
d=json.load(open('/tmp/resp.json'))['data']['questions']
open('/tmp/qs.json','w').write(json.dumps(d))
print("        perguntas:", len(d), "| alternativas da 1a:", len(d[0]['options']), "| expõe pesos?", 'weights' in json.dumps(d))
PY
check "iniciar questionario (201)"     "$(call POST /questionnaires "$TOKEN" '{}')" 201
QID=$(jget data.id < /tmp/resp.json)
check "status em andamento"            "$(jget data.status < /tmp/resp.json)" in_progress
check "retomar devolve o mesmo id"     "$(call POST /questionnaires "$TOKEN" '{}' >/dev/null; jget data.id < /tmp/resp.json)" "$QID"
check "finalizar incompleto (400)"     "$(call POST /questionnaires/$QID/complete "$TOKEN" '{}')" 400
check "codigo MISSING_ANSWERS"         "$(jget error.code < /tmp/resp.json)" MISSING_ANSWERS
# alternativa invalida para a pergunta
FIRSTQ=$(python3 -c "import json;print(json.load(open('/tmp/qs.json'))[0]['id'])")
OTHEROPT=$(python3 -c "import json;print(json.load(open('/tmp/qs.json'))[1]['options'][0]['id'])")
check "alternativa de outra pergunta (400)" "$(call POST /questionnaires/$QID/answers "$TOKEN" "{\"answers\":[{\"questionId\":$FIRSTQ,\"optionId\":$OTHEROPT}]}")" 400
# perfil "tecnologico": escolhe, em cada pergunta, a alternativa que mais pesa em tecnologia/logica (indice 0 ou conforme texto)
python3 - <<'PY'
import json
qs=json.load(open('/tmp/qs.json'))
# estrategia simples e deterministica: sempre a primeira alternativa
json.dump({"answers":[{"questionId":q['id'],"optionId":q['options'][0]['id']} for q in qs[:5]]}, open('/tmp/a1.json','w'))
json.dump({"answers":[{"questionId":q['id'],"optionId":q['options'][0]['id']} for q in qs[5:]]}, open('/tmp/a2.json','w'))
PY
check "salvar progresso parcial (200)" "$(call POST /questionnaires/$QID/answers "$TOKEN" "$(cat /tmp/a1.json)")" 200
check "5 respostas salvas"             "$(jget data.answeredCount < /tmp/resp.json)" 5
check "reabrir mostra respostas"       "$(call GET /questionnaires/$QID "$TOKEN"; python3 -c "import json;print(len(json.load(open('/tmp/resp.json'))['data']['answers']))")" "2005"
check "salvar restante (200)"          "$(call POST /questionnaires/$QID/answers "$TOKEN" "$(cat /tmp/a2.json)")" 200
check "15 respostas"                   "$(jget data.answeredCount < /tmp/resp.json)" 15
check "finalizar (200)"                "$(call POST /questionnaires/$QID/complete "$TOKEN" '{}')" 200
RID=$(jget data.result.id < /tmp/resp.json)
python3 - <<'PY'
import json
r=json.load(open('/tmp/resp.json'))['data']['result']
print("        top areas:", [(a['name'], a['percent']) for a in r['topAreas']])
print("        profissoes:", [(p['name'], p['percent']) for p in r['professions'][:3]])
assert len(r['topAreas'])==3 and len(r['otherAreas'])==3 and len(r['allAreas'])==8
assert all(0<=a['percent']<=100 and a['explanation'] for a in r['allAreas'])
assert r['disclaimer']
print("        estrutura do resultado: OK")
PY
check "estrutura do resultado valida"  "$?" 0
check "finalizar de novo e idempotente" "$(call POST /questionnaires/$QID/complete "$TOKEN" '{}')" 200
check "mesmo resultado"                "$(jget data.result.id < /tmp/resp.json)" "$RID"
check "responder apos concluir (409)"  "$(call POST /questionnaires/$QID/answers "$TOKEN" "$(cat /tmp/a1.json)")" 409
check "resultado por questionario (200)" "$(call GET /questionnaires/$QID/results "$TOKEN")" 200
check "resultado por id (200)"         "$(call GET /results/$RID "$TOKEN")" 200
check "historico (200)"                "$(call GET /results/history "$TOKEN")" 200
check "historico: 1 item"              "$(python3 -c "import json;print(len(json.load(open('/tmp/resp.json'))['data']['items']))")" 1
# isolamento entre usuarios
call POST /auth/register '' "{\"name\":\"Outra Pessoa\",\"email\":\"$EMAIL2\",\"password\":\"Senha1234\"}" >/dev/null
TOKEN2=$(jget data.token < /tmp/resp.json)
check "outro usuario nao le resultado (404)"        "$(call GET /results/$RID "$TOKEN2")" 404
check "outro usuario nao le questionario (404)"     "$(call GET /questionnaires/$QID "$TOKEN2")" 404
check "outro usuario nao grava respostas (404)"     "$(call POST /questionnaires/$QID/answers "$TOKEN2" "$(cat /tmp/a1.json)")" 404
check "outro usuario: historico vazio"              "$(call GET /results/history "$TOKEN2"; python3 -c "import json;print(len(json.load(open('/tmp/resp.json'))['data']['items']))")" "2000"
# logout revoga o token
check "logout (200)"                   "$(call POST /auth/logout "$TOKEN" '{}')" 200
check "token revogado nao funciona (401)" "$(call GET /users/me "$TOKEN")" 401
check "token adulterado (401)"         "$(call GET /users/me "${TOKEN2}x")" 401
# recuperacao de senha
check "esqueci a senha (200)"          "$(call POST /auth/forgot-password '' "{\"email\":\"$EMAIL2\"}")" 200
check "e-mail inexistente: mesma resposta (200)" "$(call POST /auth/forgot-password '' '{"email":"naoexiste@exemplo.com"}')" 200
check "token de reset invalido (400)"  "$(call POST /auth/reset-password '' '{"token":"00000000000000000000000000000000","newPassword":"NovaSenha99"}')" 400
check "rota inexistente em JSON (404)" "$(call GET /nao-existe)" 404
check "JSON invalido (400)"            "$(call POST /auth/login '' 'isto nao e json')" 400
check "SQL injection no login (401)"   "$(call POST /auth/login '' "{\"email\":\"' OR '1'='1\",\"password\":\"x\"}")" 401
check "SQL injection na busca (200, sem erro)" "$(call GET "/professions?q=%27%20OR%201%3D1%20--")" 200

echo; echo "Resultado: $PASS passaram, $FAIL falharam."; [ "$FAIL" -eq 0 ]
