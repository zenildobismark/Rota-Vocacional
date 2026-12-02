# Guia completo: do primeiro "rodar" até a hospedagem na internet

Este guia leva o Rota Vocacional de **zero até estar publicado em um endereço próprio com HTTPS**. Ele complementa o `README.md` (que detalha a instalação no Windows 11) e foi organizado em três etapas:

| Etapa | Objetivo | Onde roda | Dificuldade |
|---|---|---|---|
| **A** | Rodar no seu computador (desenvolvimento / apresentação) | Windows 11 | Fácil |
| **B** | Mostrar para outras pessoas **sem** contratar hospedagem (demonstração temporária) | Seu Windows + túnel | Fácil |
| **C** | Hospedar de verdade (24 h por dia, domínio, HTTPS, backup) | Servidor Linux (VPS) | Média |

> **Leia antes (transparência):** o que foi **executado e testado** durante o desenvolvimento está marcado com ✅; o que está descrito com base na documentação das ferramentas, mas **não foi executado**, está marcado com ⚠️. A lista completa está no [item 10](#10-o-que-foi-testado-e-o-que-não-foi).

---

## 0. Entenda o que precisa estar rodando

O programa tem apenas **duas peças em execução**:

```
 Navegador ─▶ rota_server (programa C++, porta 8080) ─▶ MySQL (porta 3306)
                │
                └─ também entrega as páginas do frontend (pasta frontend/)
```

1. **MySQL** — guarda usuários, respostas, resultados e o catálogo.
2. **`rota_server`** — o backend compilado em C++. Ele responde a API em `/api/...` **e** entrega o frontend (HTML/CSS/JS) quando `FRONTEND_DIR` está configurado.

Não existe "build" do frontend: são arquivos estáticos. Por isso, hospedar significa: **colocar o MySQL e o `rota_server` para rodar num servidor, com um endereço (domínio) e HTTPS na frente**.

### O que NÃO serve para hospedar este projeto

| Serviço | Por quê |
|---|---|
| GitHub Pages, Netlify, Vercel (só estático) | Hospedam só arquivos estáticos; não rodam o backend C++ nem o MySQL |
| Hospedagem compartilhada (cPanel, "plano de site") | Em geral não permite executar um programa C++ próprio de forma contínua |
| Planos gratuitos de "PaaS" sem suporte a Docker | Não aceitam binário C++ sem contêiner |

**O que serve:** uma **VPS Linux** (servidor virtual) de qualquer provedor (DigitalOcean, Hetzner, Vultr, Oracle Cloud, AWS Lightsail, Locaweb/Hostinger VPS etc.), ou um provedor que aceite **Docker** (item 9).

---

# ETAPA A — Rodar no seu computador (Windows 11)

Siga o `README.md`, seções 5 a 14. Resumo do caminho, em ordem:

1. Instale: Git, Visual Studio Build Tools (carga C++), CMake, vcpkg, MySQL Server 8.0 + Workbench. ⚠️
2. No Workbench, execute `database\schema.sql` e depois `database\seeds\seed_all.sql`. ✅ (scripts executados no MySQL 8.0)
3. (Recomendado) execute `database\setup_user.sql` depois de trocar a senha dentro dele. ✅ (o servidor foi testado conectando com esse usuário restrito)
4. Copie `.env.example` para `backend\.env` e preencha `DB_USER`, `DB_PASSWORD` e `JWT_SECRET`.
5. Compile: ⚠️
   ```powershell
   cd backend
   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" -DMYSQL_ROOT_DIR="C:/Program Files/MySQL/MySQL Server 8.0"
   cmake --build build --config Release
   ```
6. Execute: ⚠️
   ```powershell
   cd backend
   .\build\Release\rota_server.exe .env
   ```
7. Abra **http://localhost:8080**.

### Rotina do dia a dia (depois de tudo instalado)

| Quero… | Faça |
|---|---|
| **Ligar** o sistema | 1) Confirme o MySQL: `Get-Service MySQL80` (deve estar *Running*). 2) `cd backend` e `.\build\Release\rota_server.exe .env`. 3) Abra http://localhost:8080 |
| **Desligar** | Na janela do servidor, `Ctrl + C` |
| Ver se está de pé | `Invoke-RestMethod http://localhost:8080/api/health` → `status: ok` |
| Recomeçar com banco limpo | No Workbench: `DROP DATABASE rota_vocacional;` e rode `schema.sql` + `seed_all.sql` de novo |
| Alterar uma pergunta | Veja `docs/architecture.md`, seção 4 (SQL de exemplo, testado) |

> Mantenha a janela do PowerShell com o servidor **aberta** enquanto usa o sistema. Se fechar, o site cai.

---

# ETAPA B — Mostrar para outras pessoas sem hospedar (demonstração temporária) ⚠️

Útil para apresentar o projeto ou deixar um professor testar por algumas horas **a partir do seu computador**. O seu PC precisa ficar ligado e o servidor rodando.

### Opção B1 — Mesma rede Wi‑Fi (casa, sala de aula)
1. No `backend\.env`, troque `BIND_ADDRESS=127.0.0.1` por `BIND_ADDRESS=0.0.0.0` e reinicie o servidor.
2. Descubra o IP do seu PC: `ipconfig` → "Endereço IPv4" (ex.: `192.168.0.15`).
3. Permita a porta no Firewall (PowerShell **como administrador**):
   ```powershell
   New-NetFirewallRule -DisplayName "Rota Vocacional 8080" -Direction Inbound -Protocol TCP -LocalPort 8080 -Action Allow -Profile Private
   ```
4. Outras pessoas na mesma rede acessam `http://192.168.0.15:8080`.
5. Ao terminar, volte `BIND_ADDRESS=127.0.0.1` e remova a regra: `Remove-NetFirewallRule -DisplayName "Rota Vocacional 8080"`.

### Opção B2 — Link público temporário (túnel)
Sem abrir portas no roteador, um "túnel" cria um endereço `https://` público que aponta para o seu `localhost:8080`:

```powershell
winget install --id Cloudflare.cloudflared -e
cloudflared tunnel --url http://localhost:8080
```
O comando mostra um endereço do tipo `https://alguma-coisa.trycloudflare.com`. Compartilhe-o enquanto o comando estiver rodando. (Alternativa: ngrok — `ngrok http 8080`.)

**Cuidados:** qualquer pessoa com o link consegue criar conta; use apenas para demonstrações curtas e **não** coloque dados reais. Para um link permanente, use a Etapa C.

---

# ETAPA C — Hospedagem real em um servidor Linux (VPS)

Caminho recomendado: **Ubuntu 24.04 LTS + MySQL 8 + Nginx (proxy) + HTTPS (Let's Encrypt) + systemd**.
Os passos 4 a 8 (instalar dependências, compilar, banco, rodar o servidor) foram **executados e testados** num Ubuntu 24.04. Os passos de systemd, Nginx em HTTPS, firewall e Certbot dependem de um servidor real com domínio e estão ⚠️ (o Nginx foi testado em HTTP, localmente; veja o item 10).

## C.1 O que você precisa contratar/ter

| Item | Recomendação |
|---|---|
| VPS | Ubuntu **24.04 LTS**, **2 GB de RAM** (recomendado), 1–2 vCPU, 20 GB de disco. Com 1 GB a compilação pode ser encerrada por falta de memória (veja o item 8, "Problemas") |
| Domínio | Um domínio seu (ex.: `rotavocacional.com.br`) com acesso ao painel de DNS |
| Acesso | SSH (chave ou senha) ao servidor |
| Seu PC | Windows 11 com PowerShell (já traz `ssh` e `scp`) |

> Preços variam muito por provedor e por região; compare antes de contratar. Para testes, existem créditos gratuitos em alguns provedores.

## C.2 Apontar o domínio para o servidor (DNS)

No painel do seu domínio crie um registro **A** apontando para o IP da VPS:

| Tipo | Nome | Valor |
|---|---|---|
| A | `@` | IP da VPS |
| A | `www` | IP da VPS |

A propagação leva de minutos a algumas horas. Confira com `nslookup rotavocacional.com.br`.

## C.3 Primeiro acesso e segurança básica do servidor ⚠️

No seu PC (PowerShell):

```powershell
ssh root@IP_DA_VPS
```

No servidor:

```bash
# 1) Atualizar o sistema
apt update && apt upgrade -y

# 2) Criar um usuário administrador (troque "deploy" se quiser)
adduser deploy
usermod -aG sudo deploy

# 3) Firewall: libera só SSH, HTTP e HTTPS (a porta 8080 e o MySQL NÃO ficam abertos)
ufw allow OpenSSH
ufw allow 80/tcp
ufw allow 443/tcp
ufw enable
ufw status
```

Daqui em diante, entre como `deploy` (`ssh deploy@IP_DA_VPS`) e use `sudo` quando necessário.

## C.4 Instalar as dependências ✅

```bash
sudo apt install -y build-essential cmake git pkg-config \
    libmysqlclient-dev libsodium-dev nlohmann-json3-dev libasio-dev \
    mysql-server nginx
```

Instalar o **Crow** (biblioteca HTTP; versão testada: 1.2.0):

```bash
cd /tmp
git clone --depth 1 --branch v1.2.0 https://github.com/CrowCpp/Crow.git
cd Crow
cmake -S . -B build -DCROW_BUILD_EXAMPLES=OFF -DCROW_BUILD_TESTS=OFF -DCROW_INSTALL=ON
sudo cmake --install build
```

## C.5 Enviar o projeto para o servidor

No **seu PC** (PowerShell), na pasta onde está o `rota-vocacional.zip`:

```powershell
scp rota-vocacional.zip deploy@IP_DA_VPS:/tmp/
```

No **servidor**:

```bash
sudo apt install -y unzip
sudo mkdir -p /opt
sudo unzip /tmp/rota-vocacional.zip -d /opt/
sudo chown -R deploy:deploy /opt/rota-vocacional
ls /opt/rota-vocacional      # backend  database  deploy  docs  frontend  README.md ...
```

(Alternativa: se o projeto estiver num repositório Git, use `git clone` em `/opt`.)

## C.6 Configurar o MySQL ✅

No Ubuntu, o `root` do MySQL entra por `sudo mysql` (sem senha, via socket local). Os comandos abaixo criam o banco, os dados iniciais e um usuário com **permissões mínimas** (a aplicação só precisa de SELECT/INSERT/UPDATE/DELETE):

```bash
cd /opt/rota-vocacional

# Estrutura e dados iniciais
sudo mysql < database/schema.sql
sudo mysql < database/seeds/seed_all.sql

# Usuário da aplicação (TROQUE a senha abaixo por uma forte e guarde-a)
sudo mysql <<'SQL'
CREATE USER 'rota_app'@'localhost' IDENTIFIED BY 'COLOQUE_UMA_SENHA_FORTE_AQUI';
GRANT SELECT, INSERT, UPDATE, DELETE ON rota_vocacional.* TO 'rota_app'@'localhost';
FLUSH PRIVILEGES;
SQL

# Conferência
sudo mysql -e "SELECT COUNT(*) AS profissoes FROM rota_vocacional.professions;"     # 24
```

Mantenha o MySQL acessível **somente localmente** (padrão do Ubuntu: `bind-address = 127.0.0.1`). Não abra a porta 3306 no firewall.

Opcional, mas recomendado: `sudo mysql_secure_installation` (remove contas e bancos de teste).

## C.7 Compilar e testar o backend ✅

```bash
cd /opt/rota-vocacional/backend
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/usr/local
cmake --build build -j2
ctest --test-dir build --output-on-failure        # 23 testes unitários devem passar
```

A compilação leva alguns minutos. Se terminar com `Killed`/`c++: fatal error: Killed signal`, falta memória: veja o item 8.

## C.8 Criar a configuração de produção ✅ (formato do arquivo) / ⚠️ (caminhos do servidor)

```bash
# usuário de sistema sem login, só para rodar o serviço
sudo useradd --system --no-create-home --shell /usr/sbin/nologin rota

# arquivo de configuração protegido
sudo mkdir -p /etc/rota-vocacional
sudo cp /opt/rota-vocacional/deploy/env.production.example /etc/rota-vocacional/rota.env
sudo chown root:rota /etc/rota-vocacional/rota.env
sudo chmod 640 /etc/rota-vocacional/rota.env
sudo nano /etc/rota-vocacional/rota.env
```

Preencha (veja os comentários no próprio arquivo):

| Variável | Valor |
|---|---|
| `DB_USER` / `DB_PASSWORD` | `rota_app` e a senha criada no passo C.6 |
| `JWT_SECRET` | resultado de `openssl rand -base64 48` (obrigatório; **guarde-o**: se mudar, todos precisarão fazer login de novo) |
| `FRONTEND_URL` e `CORS_ORIGIN` | `https://SEU_DOMINIO` |
| `FRONTEND_DIR` | `/opt/rota-vocacional/frontend` (já vem assim) |
| `BIND_ADDRESS` | `127.0.0.1` (o Nginx conversa com o servidor localmente) |

**Teste manual antes de criar o serviço** ✅ (mesmo comando, executado localmente):

```bash
cd /opt/rota-vocacional/backend
sudo -u rota ./build/rota_server /etc/rota-vocacional/rota.env
```
Deve imprimir `Conexão com o MySQL OK ...`. Em outro terminal: `curl http://127.0.0.1:8080/api/health`. Encerre com `Ctrl + C`.

## C.9 Criar o serviço systemd (inicia sozinho e reinicia se cair) ⚠️

```bash
sudo cp /opt/rota-vocacional/deploy/rota-vocacional.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now rota-vocacional
sudo systemctl status rota-vocacional          # deve mostrar "active (running)"
journalctl -u rota-vocacional -n 50 --no-pager # últimas linhas do log
```

(O arquivo de serviço passou na verificação de sintaxe do `systemd-analyze`; a execução real depende do seu servidor.)

## C.10 Configurar o Nginx (porta 80) ✅ em HTTP / ⚠️ no servidor real

O Nginx recebe as visitas, aplica limite de tentativas em `/api/auth/*` e repassa tudo para o `rota_server`.

```bash
sudo cp /opt/rota-vocacional/deploy/rota-proxy-headers.conf /etc/nginx/rota-proxy-headers.conf
sudo cp /opt/rota-vocacional/deploy/nginx-rota-vocacional.conf /etc/nginx/sites-available/rota-vocacional
sudo sed -i 's/SEU_DOMINIO/rotavocacional.com.br/g' /etc/nginx/sites-available/rota-vocacional   # use o SEU domínio
sudo ln -s /etc/nginx/sites-available/rota-vocacional /etc/nginx/sites-enabled/
sudo rm -f /etc/nginx/sites-enabled/default
sudo nginx -t                    # deve dizer "syntax is ok"
sudo systemctl reload nginx
```

Se o `nginx -t` reclamar de `[::]:80` (servidor sem IPv6), apague a linha `listen [::]:80;` do arquivo e repita.

Teste: abra `http://SEU_DOMINIO` — a página inicial deve aparecer, com as 8 áreas carregadas.

O que foi comprovado em testes locais com essa configuração: a página inicial e a API respondem pelo Nginx; o frontend escolhe sozinho a URL `/api`; o cadastro pela interface (em navegador Chromium) leva ao questionário; os cabeçalhos de segurança aparecem; e o limite de tentativas devolve `429` quando excedido.

## C.11 Ativar o HTTPS (Let's Encrypt) ⚠️

O DNS (C.2) já precisa estar apontando para o servidor.

```bash
sudo apt install -y certbot python3-certbot-nginx
sudo certbot --nginx -d rotavocacional.com.br -d www.rotavocacional.com.br
sudo certbot renew --dry-run          # confirma que a renovação automática funciona
```

O Certbot altera o arquivo do Nginx para escutar na porta 443 e redirecionar o HTTP para HTTPS. Depois disso, acesse **https://SEU_DOMINIO**.

Recomendado após ativar o HTTPS: adicione ao bloco `server` de 443 do arquivo do Nginx:

```nginx
add_header Strict-Transport-Security "max-age=31536000" always;
```
e rode `sudo nginx -t && sudo systemctl reload nginx`.

## C.12 Checklist de verificação final

Execute no seu PC (troque o domínio):

```powershell
Invoke-RestMethod https://SEU_DOMINIO/api/health                # status: ok, database: ok
(Invoke-RestMethod "https://SEU_DOMINIO/api/professions").data.total   # 24
```

Depois, no navegador:

- [ ] A página inicial abre em `https://` com cadeado e mostra as 8 áreas.
- [ ] **Criar conta** funciona e leva ao questionário.
- [ ] Responder tudo e **finalizar** mostra o resultado com 3 áreas.
- [ ] Em **Meu perfil**, o histórico mostra a avaliação.
- [ ] Sair e entrar novamente funciona.
- [ ] `http://SEU_DOMINIO` redireciona para `https://`.
- [ ] No servidor: `sudo ss -ltnp | grep -E '8080|3306'` mostra `127.0.0.1` (nunca `0.0.0.0`).

---

# 5. Operação do dia a dia

## 5.1 Comandos úteis

| Tarefa | Comando |
|---|---|
| Ver se está rodando | `sudo systemctl status rota-vocacional` |
| Reiniciar | `sudo systemctl restart rota-vocacional` |
| Parar / iniciar | `sudo systemctl stop rota-vocacional` / `sudo systemctl start rota-vocacional` |
| Acompanhar o log ao vivo | `journalctl -u rota-vocacional -f` |
| Log do Nginx | `sudo tail -f /var/log/nginx/error.log` |
| Espaço em disco / memória | `df -h` e `free -h` |

## 5.2 Atualizar o sistema para uma nova versão ⚠️

1. **Faça um backup antes** (item 5.3).
2. Envie o novo `rota-vocacional.zip` (`scp`) e atualize os arquivos **sem apagar o `build/` nem a configuração em `/etc`**:
   ```bash
   cd /tmp && rm -rf rota-novo && mkdir rota-novo && unzip -q rota-vocacional.zip -d rota-novo
   rsync -a --exclude build/ rota-novo/rota-vocacional/ /opt/rota-vocacional/
   ```
3. Recompile e teste:
   ```bash
   cd /opt/rota-vocacional/backend
   cmake --build build -j2 && ctest --test-dir build --output-on-failure
   ```
4. Se a versão trouxer mudanças no banco (arquivos novos em `database/migrations/`, como `V002__...sql`), aplique-os **na ordem**:
   ```bash
   sudo mysql rota_vocacional < /opt/rota-vocacional/database/migrations/V002__nome.sql
   ```
5. `sudo systemctl restart rota-vocacional` e refaça o checklist C.12.

Mudanças **apenas no frontend** (HTML/CSS/JS) não precisam recompilar: copie os arquivos e, se necessário, force a atualização do navegador (`Ctrl + F5`).

## 5.3 Backup e restauração do banco ✅ (testado: dump e restauração com contagens idênticas)

Backup manual:

```bash
sudo mkdir -p /var/backups/rota
sudo sh -c 'mysqldump --single-transaction --routines rota_vocacional | gzip > /var/backups/rota/rota_$(date +%F).sql.gz'
ls -la /var/backups/rota
```

Backup **automático diário** às 3h, mantendo 14 dias (`sudo crontab -e`) ⚠️:

```cron
0 3 * * * mysqldump --single-transaction --routines rota_vocacional | gzip > /var/backups/rota/rota_$(date +\%F).sql.gz && find /var/backups/rota -name 'rota_*.sql.gz' -mtime +14 -delete
```

Restaurar (em um banco novo e vazio):

```bash
sudo mysql -e "DROP DATABASE IF EXISTS rota_vocacional; CREATE DATABASE rota_vocacional CHARACTER SET utf8mb4;"
gunzip -c /var/backups/rota/rota_2026-11-27.sql.gz | sudo mysql rota_vocacional
sudo systemctl restart rota-vocacional
```

> Um backup que ficou **somente no mesmo servidor** não protege contra perda do servidor. Copie-os periodicamente para fora (`scp` para o seu PC ou um armazenamento em nuvem). Teste a restauração de vez em quando.

## 5.4 Monitoramento
Use um serviço gratuito de monitoramento (UptimeRobot, Better Stack etc.) apontando para `https://SEU_DOMINIO/api/health`. Esse endpoint também verifica o banco: se o MySQL cair, ele responde erro `500`.

## 5.5 Recuperação de senha em produção — **limitação importante**
O envio de e-mail **não está integrado**: o link de redefinição é escrito no log do servidor (`journalctl -u rota-vocacional`). Em um site real, usuários **não** poderão recuperar a senha sozinhos até você integrar um provedor de e-mail:

1. Crie uma classe que implemente `IEmailSender` (`backend/src/services/EmailSender.h`), por exemplo enviando por SMTP/API (SendGrid, Amazon SES, Mailgun, Brevo…).
2. Em `backend/src/main.cpp`, troque `ConsoleEmailSender mailer;` pela sua classe.
3. Recompile (item 5.2). Nenhuma outra camada precisa mudar.

Enquanto isso não for feito, avise os usuários ou redefina senhas manualmente (gerando um link pelo log).

---

# 6. Checklist de segurança antes de divulgar

- [ ] `JWT_SECRET` aleatório, com 32+ caracteres, **só** no `/etc/rota-vocacional/rota.env` (permissão 640).
- [ ] Usuário `rota_app` com permissões mínimas (não use o `root` do MySQL na aplicação).
- [ ] Portas `8080` e `3306` **fechadas** para a internet (só 22, 80 e 443 no `ufw`).
- [ ] HTTPS ativo e renovação automática testada (`certbot renew --dry-run`).
- [ ] `ufw status` ativo; login SSH por chave (opcional: desative senha em `/etc/ssh/sshd_config`).
- [ ] Backups automáticos e uma cópia fora do servidor.
- [ ] Sistema atualizado (`sudo apt update && sudo apt upgrade`), de preferência com `unattended-upgrades`.
- [ ] Nenhum arquivo `.env` dentro de `/opt/rota-vocacional` ou em repositório público.
- [ ] Aviso de privacidade/LGPD, se for coletar dados de pessoas reais (nome, e-mail, data de nascimento e cidade são dados pessoais).

Pontos de projeto que você deve conhecer: o token de login fica no `localStorage` do navegador (em produção, cookies `HttpOnly` seriam mais seguros); o servidor limita 8 falhas de login por e-mail a cada 10 minutos e o Nginx limita `/api/auth/*` por IP.

---

# 7. Capacidade e crescimento

Não foi feito teste de carga formal. Foi observado apenas: 200 requisições simultâneas ao catálogo e 20 logins simultâneos sem erro, em um ambiente de teste. O hash de senha (Argon2id) usa cerca de 64 MB de memória por login em andamento — por isso a recomendação de 2 GB de RAM. Para mais usuários: aumente `DB_POOL_SIZE` (padrão 4; máximo 64), a RAM da VPS e considere um MySQL gerenciado.

---

# 8. Problemas comuns na hospedagem

| Sintoma | Causa provável | Solução |
|---|---|---|
| Compilação termina com `Killed` | Falta de memória | Crie swap: `sudo fallocate -l 2G /swapfile && sudo chmod 600 /swapfile && sudo mkswap /swapfile && sudo swapon /swapfile`; compile com `-j1` |
| `Could not find a package configuration file provided by "Crow"` | Crow não instalado | Refaça o passo C.4 e use `-DCMAKE_PREFIX_PATH=/usr/local` |
| `Could NOT find MySQLClient` | Falta `libmysqlclient-dev` | `sudo apt install libmysqlclient-dev` |
| Serviço não sobe (`failed`) | `.env` incorreto ou MySQL parado | `journalctl -u rota-vocacional -n 50`; confira senha do `rota_app` e `sudo systemctl status mysql` |
| `JWT_SECRET ausente ou curto demais` | Segredo vazio | Defina 32+ caracteres no `rota.env` |
| `Access denied for user 'rota_app'` | Senha diferente da criada no MySQL | Ajuste `DB_PASSWORD` ou `ALTER USER 'rota_app'@'localhost' IDENTIFIED BY '...'` |
| Site abre, mas as áreas não carregam / "Não foi possível conectar" | `rota_server` parado ou `FRONTEND_DIR` errado | `systemctl status rota-vocacional`; `curl 127.0.0.1:8080/api/health` |
| `502 Bad Gateway` no Nginx | `rota_server` fora do ar | `sudo systemctl restart rota-vocacional`; veja o log |
| `429` ao entrar/cadastrar | Limite de tentativas (Nginx ou aplicação) | Aguarde alguns minutos; ajuste `rate=` no arquivo do Nginx se necessário |
| Certbot falha | DNS ainda não aponta para o servidor, ou porta 80 bloqueada | `nslookup SEU_DOMINIO`; confira `ufw` e o firewall do provedor |
| Mudei o frontend e não aparece | Cache do navegador | `Ctrl + F5` |
| Todos precisaram fazer login de novo | `JWT_SECRET` foi alterado ou o servidor ficou muito tempo parado | Esperado; o token também expira em `JWT_EXPIRES_MINUTES` (120) |

---

# 9. Alternativa: hospedar com Docker ⚠️ (não testado)

Útil se o seu provedor aceitar contêineres. **Estes arquivos não foram construídos nem executados** (o ambiente de desenvolvimento não tinha Docker); eles apenas reproduzem os mesmos passos que foram testados no Ubuntu (item C.4 e C.7). Trate-os como ponto de partida.

`Dockerfile` (na raiz do projeto):

```dockerfile
FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y build-essential cmake git pkg-config \
    libmysqlclient-dev libsodium-dev nlohmann-json3-dev libasio-dev && rm -rf /var/lib/apt/lists/*
RUN git clone --depth 1 --branch v1.2.0 https://github.com/CrowCpp/Crow.git /tmp/Crow \
 && cmake -S /tmp/Crow -B /tmp/Crow/build -DCROW_BUILD_EXAMPLES=OFF -DCROW_BUILD_TESTS=OFF -DCROW_INSTALL=ON \
 && cmake --install /tmp/Crow/build
COPY backend /src/backend
RUN cmake -S /src/backend -B /src/build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/usr/local \
 && cmake --build /src/build -j2 --target rota_server

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y libmysqlclient21 libsodium23 && rm -rf /var/lib/apt/lists/*
COPY --from=build /src/build/rota_server /app/rota_server
COPY frontend /app/frontend
WORKDIR /app
ENV BIND_ADDRESS=0.0.0.0 SERVER_PORT=8080 FRONTEND_DIR=/app/frontend
EXPOSE 8080
CMD ["/app/rota_server", "/nonexistent.env"]
```

`docker-compose.yml`:

```yaml
services:
  db:
    image: mysql:8.0
    environment:
      MYSQL_ROOT_PASSWORD: troque-esta-senha-root
      MYSQL_DATABASE: rota_vocacional
    volumes:
      - dbdata:/var/lib/mysql
      - ./database/schema.sql:/docker-entrypoint-initdb.d/01-schema.sql:ro
      - ./database/seeds/seed_all.sql:/docker-entrypoint-initdb.d/02-seed.sql:ro
  app:
    build: .
    depends_on: [db]
    ports: ["8080:8080"]
    environment:
      DB_HOST: db
      DB_USER: root
      DB_PASSWORD: troque-esta-senha-root
      DB_NAME: rota_vocacional
      JWT_SECRET: troque-por-um-segredo-aleatorio-com-mais-de-32-caracteres
      FRONTEND_URL: https://SEU_DOMINIO
volumes:
  dbdata:
```

Observações: `schema.sql` já cria e seleciona o banco (`rota_vocacional`) e `seed_all.sql` faz `USE rota_vocacional`, então funcionam no diretório de inicialização do MySQL; para produção crie um usuário restrito em vez de usar o `root`, e ponha um proxy HTTPS na frente (Nginx/Caddy ou o recurso de HTTPS do provedor). O servidor lê as variáveis de ambiente quando o arquivo `.env` não existe.

---

# 10. O que foi testado e o que não foi

**✅ Executado e verificado (Ubuntu 24.04, MySQL 8.0.46, GCC, libsodium, Crow 1.2.0):**
- Instalação das dependências por `apt`, instalação do Crow, compilação do backend e 23 testes unitários.
- `schema.sql` e `seed_all.sql` no MySQL; usuário restrito `rota_app` (somente SELECT/INSERT/UPDATE/DELETE, autenticação `caching_sha2_password` por TCP) rodando o servidor e todos os testes de API (58) e de interface (33).
- Servidor rodando por arquivo de configuração externo; endpoint `/api/health`.
- Nginx como proxy reverso **em HTTP**, localmente: páginas, API, cabeçalhos de segurança, limite de tentativas (`429`), e fluxo de cadastro pela interface em navegador Chromium através do proxy; URL da API resolvida como `/api`.
- Backup com `mysqldump` + restauração em outro banco (contagens idênticas).
- Interface em 4 larguras (360, 390, 768 e 1024 px) sem rolagem horizontal.

**⚠️ Não executado (descrito conforme a documentação das ferramentas):**
- Compilação e execução no **Windows 11** (MSVC/vcpkg), e os comandos de firewall/túnel do Windows (Etapas A e B).
- Serviço **systemd** em execução (só a sintaxe do arquivo foi verificada), `ufw`, **Certbot/HTTPS**, DNS, cron de backup, `rsync`/`scp`, contratação de VPS.
- Os arquivos **Docker** do item 9.
- Envio real de e-mail (não implementado).
- Teste de carga formal.

Se algum comando falhar no seu servidor, copie a mensagem de erro completa e o trecho do log (`journalctl -u rota-vocacional -n 50`): com isso é possível diagnosticar rapidamente.
