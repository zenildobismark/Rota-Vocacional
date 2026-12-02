# Teste de integracao rapido da API para Windows (PowerShell 5.1+ / 7+).
# Requer o servidor em execucao. Uso:  powershell -ExecutionPolicy Bypass -File backend\tests\api_smoke_test.ps1
# AVISO: este script espelha backend/tests/api_smoke_test.sh (executado no Linux), mas NAO foi executado no Windows.
param([string]$Base = "http://localhost:8080")
$api = "$Base/api"; $pass = 0; $fail = 0
function Check($name, $cond) { if ($cond) { $script:pass++; Write-Host "[OK]    $name" -ForegroundColor Green } else { $script:fail++; Write-Host "[FALHA] $name" -ForegroundColor Red } }
function Call($method, $path, $body = $null, $token = $null) {
  $h = @{}; if ($token) { $h["Authorization"] = "Bearer $token" }
  try {
    $params = @{ Method = $method; Uri = "$api$path"; Headers = $h; ContentType = "application/json"; UseBasicParsing = $true }
    if ($body) { $params.Body = ($body | ConvertTo-Json -Depth 6) }
    $r = Invoke-WebRequest @params
    return @{ Status = [int]$r.StatusCode; Json = ($r.Content | ConvertFrom-Json) }
  } catch {
    $resp = $_.Exception.Response; $status = if ($resp) { [int]$resp.StatusCode } else { 0 }
    $json = $null; try { $json = $_.ErrorDetails.Message | ConvertFrom-Json } catch {}
    return @{ Status = $status; Json = $json }
  }
}

$email = "teste$(Get-Random)@exemplo.com"
Check "health" ((Call GET "/health").Status -eq 200)
Check "cadastro invalido (400)" ((Call POST "/auth/register" @{ name = "A"; email = "x"; password = "1" }).Status -eq 400)
$reg = Call POST "/auth/register" @{ name = "Ana Souza"; email = $email; password = "Senha1234" }
Check "cadastro valido (201)" ($reg.Status -eq 201)
$token = $reg.Json.data.token
Check "e-mail duplicado (409)" ((Call POST "/auth/register" @{ name = "Ana"; email = $email; password = "Senha1234" }).Status -eq 409)
Check "login errado (401)" ((Call POST "/auth/login" @{ email = $email; password = "errada123" }).Status -eq 401)
Check "rota privada sem token (401)" ((Call GET "/users/me").Status -eq 401)
Check "rota privada com token (200)" ((Call GET "/users/me" $null $token).Status -eq 200)
$prof = Call GET "/professions"
Check "catalogo com 24 profissoes" ($prof.Json.data.total -eq 24)

$q = (Call GET "/questions" $null $token).Json.data.questions
Check "15 perguntas" ($q.Count -eq 15)
$attempt = (Call POST "/questionnaires" @{} $token).Json.data
Check "iniciar questionario" ($attempt.status -eq "in_progress")
Check "finalizar incompleto (400)" ((Call POST "/questionnaires/$($attempt.id)/complete" @{} $token).Status -eq 400)
$answers = @($q | ForEach-Object { @{ questionId = $_.id; optionId = $_.options[0].id } })
Check "salvar respostas (200)" ((Call POST "/questionnaires/$($attempt.id)/answers" @{ answers = $answers } $token).Status -eq 200)
$done = Call POST "/questionnaires/$($attempt.id)/complete" @{} $token
Check "finalizar (200)" ($done.Status -eq 200)
Check "3 areas principais" ($done.Json.data.result.topAreas.Count -eq 3)
Check "historico com 1 item" ((Call GET "/results/history" $null $token).Json.data.items.Count -eq 1)

$other = Call POST "/auth/register" @{ name = "Outra Pessoa"; email = "outra$(Get-Random)@exemplo.com"; password = "Senha1234" }
Check "outro usuario nao le resultado (404)" ((Call GET "/results/$($done.Json.data.result.id)" $null $other.Json.data.token).Status -eq 404)
Check "logout (200)" ((Call POST "/auth/logout" @{} $token).Status -eq 200)
Check "token revogado (401)" ((Call GET "/users/me" $null $token).Status -eq 401)

Write-Host "`nResultado: $pass passaram, $fail falharam."
if ($fail -gt 0) { exit 1 }
