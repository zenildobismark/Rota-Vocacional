# Rota Vocacional - inicia a demonstracao com Docker.
#   .\iniciar-demo.ps1             sobe o site em http://localhost:8080
#   .\iniciar-demo.ps1 -Publico    sobe e gera um link https publico (Cloudflare Tunnel)
#   .\iniciar-demo.ps1 -Parar      desliga tudo (os dados continuam salvos)
#   .\iniciar-demo.ps1 -Apagar     desliga e APAGA o banco (recomeca do zero)
# Se o PowerShell bloquear scripts:  powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1
param(
    [switch]$Publico,
    [switch]$Parar,
    [switch]$Apagar
)

Set-Location $PSScriptRoot

function New-Secret([int]$Length) {
    $chars = [char[]]'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'
    $bytes = New-Object byte[] $Length
    [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
    -join ($bytes | ForEach-Object { $chars[$_ % $chars.Length] })
}

if (-not (Get-Command docker -ErrorAction SilentlyContinue)) {
    Write-Host "Docker nao encontrado. Instale com:  winget install Docker.DockerDesktop  (depois reinicie o PC e abra o Docker Desktop)" -ForegroundColor Red
    exit 1
}
docker info 2>&1 | Out-Null
if ($LASTEXITCODE -ne 0) {
    Write-Host "O Docker Desktop esta instalado mas nao esta em execucao. Abra o Docker Desktop, aguarde ele iniciar e rode o script de novo." -ForegroundColor Red
    exit 1
}

if ($Parar)  { docker compose down;    exit $LASTEXITCODE }
if ($Apagar) { docker compose down -v; exit $LASTEXITCODE }

# Gera o .env (senhas aleatorias) apenas na primeira vez.
if (-not (Test-Path .env)) {
    $conteudo = @(
        "# Gerado por iniciar-demo.ps1. Nao versione este arquivo.",
        "DB_PASSWORD=$(New-Secret 24)",
        "MYSQL_ROOT_PASSWORD=$(New-Secret 24)",
        "JWT_SECRET=$(New-Secret 48)"
    )
    Set-Content -Path .env -Value $conteudo -Encoding ascii
    Write-Host ".env criado com senhas aleatorias." -ForegroundColor Green
}

Write-Host "Subindo os containers (a primeira vez compila o backend e pode levar varios minutos)..." -ForegroundColor Cyan
docker compose up -d --build
if ($LASTEXITCODE -ne 0) {
    Write-Host "Falha ao subir. Veja os detalhes acima ou rode:  docker compose logs" -ForegroundColor Red
    exit 1
}

# Aguarda a API responder.
$ok = $false
for ($i = 0; $i -lt 40; $i++) {
    try {
        Invoke-RestMethod -Uri "http://127.0.0.1:8080/api/health" -TimeoutSec 5 | Out-Null
        $ok = $true
        break
    } catch { Start-Sleep -Seconds 3 }
}
if (-not $ok) {
    Write-Host "A API nao respondeu a tempo. Os containers podem estar subindo ainda: tente abrir http://localhost:8080 ou veja:  docker compose logs app" -ForegroundColor Red
    exit 1
}
Write-Host "Site no ar: http://localhost:8080" -ForegroundColor Green

if ($Publico) {
    if (-not (Get-Command cloudflared -ErrorAction SilentlyContinue)) {
        Write-Host "cloudflared nao encontrado. Instale com:  winget install Cloudflare.cloudflared  (feche e abra o PowerShell depois)" -ForegroundColor Yellow
        exit 1
    }
    Write-Host "Gerando link publico. Procure a linha https://....trycloudflare.com abaixo. Ctrl+C encerra o link (o site local continua)." -ForegroundColor Cyan
    cloudflared tunnel --url http://localhost:8080
}
