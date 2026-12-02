# Rota-Vocacional
Plataforma de orientação vocacional que ajuda pessoas a identificar seus interesses, habilidades e afinidades profissionais, explorando diferentes áreas de atuação sem determinar uma carreira como destino. 

# RotaVocacional

### Orientação vocacional e descoberta profissional

O **RotaVocacional** é um projeto desenvolvido com o objetivo de auxiliar pessoas no processo de autoconhecimento e exploração profissional, permitindo identificar interesses, habilidades e afinidades com diferentes áreas de atuação.

A proposta é oferecer uma experiência de orientação vocacional que ajude o usuário a conhecer novas possibilidades de carreira, sem estabelecer uma profissão como destino obrigatório.

## Objetivo do projeto

Facilitar a descoberta de interesses pessoais e profissionais, apresentando possibilidades de atuação no mercado de trabalho de acordo com as características e preferências identificadas pelo usuário.

## Funcionalidades propostas

- **Questionário vocacional:** perguntas para identificar interesses e preferências pessoais.
- **Identificação de habilidades:** exploração das aptidões e competências do usuário.
- **Áreas profissionais:** apresentação de diferentes áreas e possibilidades de carreira.
- **Sugestões personalizadas:** recomendações de áreas profissionais compatíveis com as respostas.
- **Autoconhecimento:** incentivo à reflexão sobre interesses, habilidades e objetivos pessoais.

## Diferencial

O RotaVocacional não pretende escolher uma profissão pelo usuário, mas proporcionar informações e reflexões que contribuam para uma decisão profissional mais consciente e independente.

## Propósito

Ajudar cada pessoa a descobrir possibilidades, conhecer suas afinidades e construir seu próprio caminho profissional.

## Status do projeto

Em desenvolvimento.

---

**RotaVocacional — Explore possibilidades. Descubra caminhos. Construa seu futuro.**


---

# Rota Vocacional

Plataforma web de **orientação vocacional**: o usuário responde a um questionário, descobre as áreas profissionais com maior afinidade com o seu perfil e explora um catálogo de profissões. O objetivo **não é definir uma profissão como destino**, e sim ajudar a pessoa a compreender seus interesses, habilidades e afinidades.

> Os percentuais exibidos são **indicadores orientativos**, não uma avaliação científica nem garantia de sucesso profissional.

---

## Índice
0. [**Hospedagem com Docker (passo a passo do zero)**](#hospedagem-com-docker-passo-a-passo-do-zero)
1. [Descrição do projeto](#1-descrição-do-projeto)
2. [Tecnologias utilizadas](#2-tecnologias-utilizadas)
3. [Arquitetura da aplicação](#3-arquitetura-da-aplicação)
4. [Estrutura de pastas](#4-estrutura-de-pastas)
5. [Pré-requisitos](#5-pré-requisitos)
6. [Verificar o compilador C++](#6-verificar-o-compilador-c)
7. [Instalar e configurar o CMake](#7-instalar-e-configurar-o-cmake)
8. [Bibliotecas do backend (vcpkg)](#8-bibliotecas-do-backend-vcpkg)
9. [Configurar o MySQL Server](#9-configurar-o-mysql-server)
10. [MySQL Workbench: criar a conexão](#10-mysql-workbench-criar-a-conexão)
11. [Executar o `schema.sql` e os dados iniciais](#11-executar-o-schemasql-e-os-dados-iniciais)
12. [Configurar o arquivo `.env`](#12-configurar-o-arquivo-env)
13. [Compilar o backend](#13-compilar-o-backend)
14. [Executar o servidor C++](#14-executar-o-servidor-c)
15. [Executar o frontend](#15-executar-o-frontend)
16. [Configurar a URL da API](#16-configurar-a-url-da-api)
17. [Testar os endpoints](#17-testar-os-endpoints)
18. [Primeiro cadastro](#18-primeiro-cadastro)
19. [Executar os testes](#19-executar-os-testes)
20. [Problemas comuns e soluções](#20-problemas-comuns-e-soluções)
21. [Situação dos testes e limitações conhecidas](#21-situação-dos-testes-e-limitações-conhecidas)

**Quer apenas colocar o site no ar (e até gerar um link para outras pessoas)?** Vá direto para o guia [Hospedagem com Docker (passo a passo do zero)](#hospedagem-com-docker-passo-a-passo-do-zero): ele ensina a instalar tudo (WSL, Docker e Cloudflare) sem precisar compilar nada à mão.

Documentação complementar: [`docs/guia-execucao-e-hospedagem.md`](docs/guia-execucao-e-hospedagem.md) (do zero até a hospedagem), [`docs/architecture.md`](docs/architecture.md) (decisões de arquitetura e algoritmo) e [`docs/api.md`](docs/api.md) (referência dos endpoints).

---

## Hospedagem com Docker (passo a passo do zero)

Este guia coloca o site para funcionar **usando apenas o Docker**: você não precisa instalar compilador C++, CMake, vcpkg nem MySQL. Tudo isso já vem dentro dos contêineres. No fim, você terá o site em `http://localhost:8080` e, se quiser, um **link público com HTTPS** para mostrar a outras pessoas.

> **Para quem é:** demonstrações e apresentações. O site só fica no ar enquanto o seu computador estiver ligado e o Docker aberto. Para um site permanente, veja [Para deixar no ar 24 horas](#para-deixar-no-ar-24-horas).

### Como funciona (em poucas palavras)

```
Visitante ──https──▶ Cloudflare Tunnel ──▶ seu PC (localhost:8080)
                                              │  Docker Desktop
                                   ┌──────────┴───────────┐
                              contêiner "app"        contêiner "mysql"
                         (servidor C++ + interface)   (banco de dados)
```

| Peça | Para que serve |
|---|---|
| **WSL** | Recurso do Windows que permite rodar Linux. O Docker Desktop precisa dele. |
| **Docker Desktop** | Roda o servidor e o banco em "caixas" (contêineres) prontas, iguais em qualquer computador. |
| **`Dockerfile`** | Receita que compila o servidor C++ e monta a imagem (já com o frontend). |
| **`docker-compose.yml`** | Liga os dois contêineres (servidor e MySQL) e cria o banco com os dados iniciais na primeira vez. |
| **`iniciar-demo.ps1`** | Script que faz tudo: cria o `.env` com senhas aleatórias, sobe os contêineres e espera o site responder. |
| **`.env`** | Guarda as senhas do banco e a chave dos logins. É gerado sozinho e **nunca vai para o Git**. |
| **Cloudflare Tunnel (`cloudflared`)** | Cria um endereço público `https://...trycloudflare.com` que chega ao seu PC, sem mexer no roteador. |

### Antes de começar

- Windows 10 (versão 22H2) ou Windows 11, 64 bits.
- Pelo menos **8 GB de RAM** (o Docker usa uns 2 a 4 GB) e uns **10 GB livres** em disco.
- Conexão com a internet (para baixar as imagens do Docker e as bibliotecas na primeira vez).
- Virtualização habilitada no computador. Para conferir: abra o **Gerenciador de Tarefas** (`Ctrl + Shift + Esc`) → aba **Desempenho** → **CPU** → veja se **Virtualização: Habilitada**. Se estiver desabilitada, entre na BIOS/UEFI do computador e ative a opção **Intel VT-x** ou **AMD-V / SVM**.

Todos os comandos abaixo são para o **PowerShell**. Para abrir: clique com o botão direito no menu Iniciar → **Terminal** (ou **Windows PowerShell**).

### Passo 1 — Instalar o WSL

1. Abra o PowerShell **como administrador** (botão direito no menu Iniciar → **Terminal (Administrador)**).
2. Rode:
   ```powershell
   wsl --install --no-distribution
   ```
   O `--no-distribution` instala só o WSL, sem o Ubuntu, porque o Docker traz o Linux dele.
3. **Reinicie o computador**, mesmo que o instalador não peça.
4. Depois de reiniciar, confira:
   ```powershell
   wsl --status
   ```
   Deve aparecer algo como "Versão Padrão: 2". Se aparecer a mensagem de que o WSL não está instalado, repita o passo 2.

### Passo 2 — Instalar o Docker Desktop

1. No PowerShell (não precisa ser administrador):
   ```powershell
   winget install --id Docker.DockerDesktop -e
   ```
   Se o `winget` não existir no seu Windows, baixe o instalador em <https://www.docker.com/products/docker-desktop/> e execute-o (deixe marcada a opção **Use WSL 2**).
2. Se o instalador pedir, **reinicie o computador**.
3. Abra o **Docker Desktop** pelo menu Iniciar, aceite os termos de uso e, se pedir login, escolha **Skip** (pular). Não é obrigatório criar conta.
4. **Espere o Docker terminar de iniciar**: no canto inferior esquerdo da janela ele mostra "Engine running" (em verde). Isso pode levar um ou dois minutos na primeira vez.
5. Teste no PowerShell:
   ```powershell
   docker --version
   docker run hello-world
   ```
   O segundo comando baixa uma imagem de teste e imprime "Hello from Docker!". Se aparecer isso, o Docker está funcionando.

> O Docker Desktop precisa estar **aberto e rodando** sempre que você for usar o site. Se o fechar, os contêineres param.

### Passo 3 — Baixar o projeto

Se você ainda não tem a pasta do projeto no computador:

```powershell
git clone https://github.com/zenildobismark/Rota-Vocacional.git
cd Rota-Vocacional
```

Se não tiver o Git, instale com `winget install --id Git.Git -e` ou baixe o `.zip` pelo botão **Code → Download ZIP** no GitHub e extraia.

O importante: o PowerShell precisa estar **dentro da pasta que contém o arquivo `docker-compose.yml`**. Confira com:

```powershell
dir docker-compose.yml
```

### Passo 4 — Subir o site

Na pasta do projeto, rode:

```powershell
powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1
```

O que o script faz, em ordem:

1. Confere se o Docker está instalado e rodando.
2. Cria o arquivo `.env` com senhas aleatórias (só na primeira vez).
3. Constrói a imagem do servidor e sobe os contêineres. **A primeira vez demora alguns minutos**, porque compila o C++ e baixa o MySQL; as próximas vezes são rápidas.
4. Na primeira vez, o MySQL cria as tabelas e carrega os dados iniciais (8 áreas, 15 perguntas, 24 profissões).
5. Espera a API responder e mostra `Site no ar: http://localhost:8080`.

Abra **<http://localhost:8080>** no navegador. Para testar: crie uma conta, responda o questionário e veja o resultado.

### Passo 5 — Gerar um link público (Cloudflare Tunnel)

Para outras pessoas acessarem o seu site pela internet, sem abrir portas no roteador:

1. Instale o `cloudflared`:
   ```powershell
   winget install --id Cloudflare.cloudflared -e
   ```
   **Feche e abra o PowerShell** depois da instalação, para o comando ser reconhecido.
2. Na pasta do projeto, rode o script com `-Publico`:
   ```powershell
   powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1 -Publico
   ```
3. Aguarde alguns segundos e procure na saída uma linha parecida com:
   ```
   https://alguma-coisa-aleatoria.trycloudflare.com
   ```
   Esse é o seu link público. Envie-o para quem for acessar.
4. **Mantenha essa janela do PowerShell aberta.** Ao pressionar `Ctrl + C` (ou fechar a janela) o link deixa de funcionar. O site local continua em `http://localhost:8080`.

Pontos importantes sobre o link:

- Ele **muda a cada vez** que você gera um novo.
- **Qualquer pessoa com o link consegue acessar e criar conta.** Compartilhe só com quem precisa e feche o túnel ao terminar.
- Não precisa de conta na Cloudflare para esse modo (o "quick tunnel").

### Comandos do dia a dia

Rode sempre dentro da pasta do projeto.

| O que você quer | Comando |
|---|---|
| Ligar o site de novo (depois de abrir o Docker) | `powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1` |
| Ligar e gerar o link público | `powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1 -Publico` |
| Desligar (os dados continuam salvos) | `powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1 -Parar` |
| Desligar **e apagar o banco** (recomeça do zero) | `powershell -ExecutionPolicy Bypass -File .\iniciar-demo.ps1 -Apagar` |
| Ver se os contêineres estão rodando | `docker compose ps` |
| Ver os logs do servidor | `docker compose logs app` |
| Ver os logs do banco | `docker compose logs mysql` |
| Aplicar mudanças feitas no código | `docker compose up -d --build` |

### Problemas comuns

| Sintoma | Causa provável | Solução |
|---|---|---|
| Docker Desktop mostra **"WSL not installed"** | O WSL não foi instalado ou o PC não reiniciou | Refaça o [Passo 1](#passo-1--instalar-o-wsl) e reinicie |
| `failed to connect to the docker API ... dockerDesktopLinuxEngine` | O Docker Desktop está fechado | Abra o Docker Desktop e espere o "Engine running" |
| O script diz que o Docker não está em execução | Mesmo caso acima | Abra o Docker Desktop, espere iniciar e rode o script de novo |
| Erro de virtualização ao iniciar o Docker/WSL | Virtualização desabilitada na BIOS | Ative **VT-x** / **AMD-V (SVM)** na BIOS/UEFI |
| `no such host`, `Unable to locate package` ou falha ao baixar imagens/pacotes durante o build | Falha momentânea de rede ou DNS (comum em redes de escola/trabalho) | Aguarde e rode o script de novo; se persistir, tente outra rede (por exemplo, o roteador do celular) |
| O build falha ou o Docker fecha sozinho por falta de memória | O Docker tem pouca RAM | Docker Desktop → **Settings → Resources** → aumente a memória para 4 GB ou mais |
| `...cannot be loaded because running scripts is disabled` | Política de execução do PowerShell | Use exatamente o comando com `-ExecutionPolicy Bypass` mostrado acima |
| `A API nao respondeu a tempo` | Os contêineres ainda estão subindo, ou houve erro | Tente abrir `http://localhost:8080`; se não abrir, veja `docker compose logs app` |
| `port is already allocated` / porta 8080 em uso | Outro programa usa a porta 8080 | Feche o programa que a usa (ou rode o projeto nativo parado) e tente de novo |
| `cloudflared` não é reconhecido | O PowerShell foi aberto antes da instalação | Feche e abra o PowerShell. Se persistir, o executável fica em `C:\Program Files (x86)\cloudflared\cloudflared.exe` |
| Mudei senhas no `.env` e o servidor não conecta ao banco | O MySQL só lê as senhas na **primeira** criação do banco | Rode o script com `-Apagar` e suba de novo (isso apaga os dados) |
| "Esqueci minha senha" não envia e-mail | O envio de e-mail é simulado | O link aparece em `docker compose logs app`. Evite esse fluxo na demonstração |

### Segurança

- O arquivo `.env` (senhas e chave dos logins) é criado na sua máquina e está no `.gitignore`: **nunca o envie ao GitHub**.
- O banco MySQL **não é exposto** nem ao seu computador nem à internet; só o servidor dentro do Docker conversa com ele.
- O site local só abre em `127.0.0.1` (o seu PC). A única forma de alguém de fora acessar é pelo link do Cloudflare Tunnel, enquanto ele estiver aberto.
- Ao terminar a apresentação, feche o túnel (`Ctrl + C`) e, se quiser apagar os cadastros de teste, rode com `-Apagar`.

### Para deixar no ar 24 horas

Este guia é de demonstração. Para um site permanente você precisa de um servidor sempre ligado (uma **VPS Linux**) e de um domínio. Os mesmos `Dockerfile` e `docker-compose.yml` servem; a pasta [`deploy/`](deploy/) traz também modelos de Nginx (proxy reverso com HTTPS via Certbot) e de serviço systemd, caso prefira rodar sem Docker.

---

## 1. Descrição do projeto

Funcionalidades:

- **Página inicial** com explicação da plataforma, como funciona e principais áreas profissionais.
- **Cadastro, login e logout** com senha protegida por hash (Argon2id), autenticação por token (JWT) e rotas privadas protegidas. **Recuperação de senha** com a estrutura pronta para integrar um serviço de e-mail (hoje o "e-mail" é simulado: o link aparece no console do servidor).
- **Questionário vocacional** em 5 etapas e 15 perguntas, com barra de progresso, avançar/voltar, validação de obrigatórias e **salvar progresso** (retoma de onde parou). Perguntas, alternativas e pesos ficam no banco, então podem ser alteradas sem mexer no código.
- **Resultado**: top 3 áreas com percentual e explicação de *por que* aparecem, interesses e habilidades predominantes, profissões sugeridas e outras áreas que podem interessar. O cálculo está no backend (`VocationalAffinityService`).
- **Catálogo de profissões** (24 profissões em 8 áreas) com busca por nome, filtro por área e detalhes (atividades, habilidades, formação, atuação, áreas relacionadas).
- **Perfil**: dados pessoais editáveis, troca de senha, histórico de questionários, resultados anteriores e áreas de maior afinidade.

## 2. Tecnologias utilizadas

| Camada | Tecnologia |
|---|---|
| Frontend | HTML5, CSS3 e JavaScript puro (Fetch API). Sem frameworks e sem TypeScript. |
| Backend | C++17, API REST com **[Crow](https://crowcpp.org/)**, JSON com nlohmann/json |
| Segurança | libsodium (Argon2id para senhas, HMAC-SHA256 para JWT, SHA-256, aleatoriedade segura) |
| Banco | MySQL 8.x, acesso pela API C do MySQL (*prepared statements*) |
| Build | CMake ≥ 3.20, vcpkg (dependências no Windows) |
| Administração do banco | MySQL Workbench |

**Por que Crow (e não Drogon)?** Crow é *header-only*, tem roteamento simples e instala com um comando no vcpkg, o que reduz muito o risco de falhas de build no Windows. Drogon é mais completo (ORM, async), porém exige mais dependências e configuração. Para este escopo, Crow entrega o necessário.

## 3. Arquitetura da aplicação

```
 Navegador (HTML/CSS/JS)  ──HTTP/JSON──▶  Servidor C++ (Crow)  ──SQL parametrizado──▶  MySQL
        fetch()                           Controller → Service → Repository
```

- **Controllers** recebem a requisição, validam o formato e devolvem JSON padronizado.
- **Services** concentram as regras de negócio (autenticação, questionário, **cálculo de afinidade**).
- **Repositories** executam o SQL (sempre com parâmetros `?`).
- **Models** representam as entidades; **DTOs** (`dtos/`) definem entrada e saída.
- Erros e validações são tratados de forma centralizada (`HttpError` + `http::safe`), com resposta `{"success":false,"error":{code,message,details}}`.

Detalhes em [`docs/architecture.md`](docs/architecture.md).

## 4. Estrutura de pastas

```text
rota-vocacional/
├── frontend/
│   ├── index.html                  Página inicial
│   ├── pages/                      Uma pasta por página (html + css + js próprios)
│   │   ├── home/ login/ cadastro/ recuperar-senha/
│   │   └── questionario/ resultado/ profissoes/ perfil/
│   ├── components/                 header, footer, sidebar, cards (reutilizáveis)
│   ├── css/                        variables, reset, global, responsive
│   ├── js/                         config.js, main.js, api/, services/, utils/
│   ├── assets/                     images, icons, fonts
│   └── tests/                      teste de fluxo da interface (jsdom, opcional)
├── backend/
│   ├── CMakeLists.txt  vcpkg.json  cmake/FindMySQLClient.cmake
│   ├── src/
│   │   ├── main.cpp                Monta dependências e inicia o servidor
│   │   ├── config/                 database.h/.cpp (pool de conexões + prepared statements)
│   │   ├── controllers/            Auth, User, Questionnaire, Result, Profession, System
│   │   ├── services/               Auth, User, Questionnaire, Result, Profession, VocationalAffinity
│   │   ├── repositories/           User, Questionnaire, Answer, Affinity, Result, Profession
│   │   ├── models/                 User, Question, Answer, Profession, VocationalResult
│   │   ├── dtos/                   RequestDtos (entrada) e ResponseDtos (saída)
│   │   ├── middlewares/            AuthGuard (rotas privadas), CorsMiddleware
│   │   ├── routes/                 Registro de todas as rotas
│   │   └── utils/                  Env, Crypto, Jwt, Validation, Responses, HttpError
│   └── tests/                      testes unitários (C++) + testes de API (sh e ps1)
├── database/
│   ├── schema.sql                  Cria o banco e todas as tabelas
│   ├── migrations/                 V001__criar_tabelas.sql (versionado)
│   ├── seeds/                      Dados iniciais (+ seed_all.sql)
│   ├── setup_user.sql              (opcional) cria o usuário `rota_app`
│   └── tools/generate_seed.py      (opcional) gera os seeds a partir de dados compactos
├── docs/                           architecture.md, api.md
├── .env.example  .gitignore  README.md
```

## 5. Pré-requisitos

Sistema: **Windows 11**. Abra o **PowerShell** e instale (os comandos `winget` já vêm no Windows 11):

| Item | Para quê | Verificação |
|---|---|---|
| Git | baixar o vcpkg | `git --version` |
| Visual Studio 2022 Build Tools (carga "Desenvolvimento para desktop com C++") | compilador C++ (MSVC) | seção 6 |
| CMake ≥ 3.20 | gerar o build | `cmake --version` |
| vcpkg | baixa/compila Crow, libsodium, nlohmann-json | `C:\vcpkg\vcpkg version` |
| MySQL Server 8.0 (com arquivos de desenvolvimento) | banco e biblioteca cliente | seção 9 |
| MySQL Workbench | administração visual do banco | abrir o programa |

```powershell
winget install --id Git.Git -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
winget install --id Kitware.CMake -e
```

Feche e abra o PowerShell depois das instalações para o `PATH` atualizar.

## 6. Verificar o compilador C++

Abra **"Developer PowerShell for VS 2022"** (menu Iniciar) e rode:

```powershell
cl
```

Deve aparecer `Microsoft (R) C/C++ Optimizing Compiler Version 19.xx ... for x64`. Se o comando não existir, a carga de trabalho C++ não foi instalada: abra o **Visual Studio Installer → Build Tools 2022 → Modificar** e marque **Desenvolvimento para desktop com C++**.

> Você pode compilar também em um PowerShell comum: o CMake localiza o Visual Studio sozinho. A *Developer PowerShell* só é necessária para executar o `cl` na verificação.

## 7. Instalar e configurar o CMake

```powershell
cmake --version        # precisa ser 3.20 ou superior
```

Se o comando não for reconhecido após a instalação, adicione `C:\Program Files\CMake\bin` ao `PATH` (Configurações → Sistema → Sobre → Configurações avançadas → Variáveis de ambiente) e reabra o terminal.

## 8. Bibliotecas do backend (vcpkg)

O projeto usa o vcpkg em **modo manifesto**: o arquivo `backend/vcpkg.json` lista `crow`, `asio`, `nlohmann-json` e `libsodium`, e o vcpkg as baixa e compila **automaticamente** na primeira configuração do CMake (pode levar alguns minutos).

Instale o vcpkg uma única vez:

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
setx VCPKG_ROOT "C:\vcpkg"
```

**Feche e reabra o PowerShell** (para `VCPKG_ROOT` valer) e confira:

```powershell
echo $env:VCPKG_ROOT        # deve mostrar C:\vcpkg
```

A biblioteca cliente do MySQL (`mysql.h` / `libmysql.lib`) **não** vem pelo vcpkg: ela é instalada junto com o MySQL Server (próxima seção) e localizada por `backend/cmake/FindMySQLClient.cmake`.

## 9. Configurar o MySQL Server

1. Baixe o **MySQL Installer** em <https://dev.mysql.com/downloads/installer/> e execute-o.
2. Escolha **Custom** (ou *Developer Default*) e selecione **MySQL Server 8.0.x** e **MySQL Workbench**. A instalação padrão do Server inclui as pastas `include\` e `lib\` usadas para compilar.
3. Em *Type and Networking* mantenha a porta **3306**; defina a **senha do `root`** (anote-a) e mantenha o serviço como `MySQL80` iniciando com o Windows.
4. Finalize o assistente.

> Testado com MySQL **8.0.x**. Versões 8.4 LTS devem funcionar (mesma API C), mas não foram testadas aqui. MariaDB **não** é suportado pela biblioteca cliente usada.

Verifique se o serviço está rodando e se os arquivos de desenvolvimento existem:

```powershell
Get-Service MySQL80                      # Status deve ser Running
Start-Service MySQL80                    # (PowerShell como administrador) se estiver parado
Test-Path "C:\Program Files\MySQL\MySQL Server 8.0\include\mysql.h"        # True
Test-Path "C:\Program Files\MySQL\MySQL Server 8.0\lib\libmysql.lib"       # True
```

Se a instalação foi em outro caminho/versão (ex.: `MySQL Server 8.4`), anote-o: será usado na seção 13.

## 10. MySQL Workbench: criar a conexão

1. Abra o **MySQL Workbench**.
2. Em **MySQL Connections**, clique na conexão **Local instance MySQL80** (ou em **+** para criar: *Hostname* `127.0.0.1`, *Port* `3306`, *Username* `root`).
3. Clique **Test Connection**, informe a senha do `root` e confirme. Depois clique na conexão para abri-la.

## 11. Executar o `schema.sql` e os dados iniciais

**Pelo Workbench (recomendado):**

1. Com a conexão aberta: **File → Open SQL Script…** e escolha `database\schema.sql`.
2. Clique no **raio** (*Execute the selected portion or all of the script*). Aparece o banco `rota_vocacional` (atualize o painel *Schemas* com o botão de refresh).
3. **File → Open SQL Script…** → `database\seeds\seed_all.sql` → execute (raio). Isso insere 8 áreas, 10 características, 1 questionário (15 perguntas, 60 alternativas) e 24 profissões.
4. Confira, em uma nova aba de consulta:
   ```sql
   USE rota_vocacional;
   SELECT (SELECT COUNT(*) FROM professional_areas) AS areas,
          (SELECT COUNT(*) FROM questions)           AS perguntas,
          (SELECT COUNT(*) FROM professions)         AS profissoes;   -- 8, 15, 24
   ```
5. **(Opcional, recomendado)** crie um usuário dedicado: abra `database\setup_user.sql`, **troque a senha** `TroqueEstaSenha_123` por uma sua e execute.

**Pela linha de comando (alternativa):** o `<` do PowerShell não funciona; use o `cmd`:

```powershell
$mysql = "C:\Program Files\MySQL\MySQL Server 8.0\bin\mysql.exe"
cmd /c "`"$mysql`" -u root -p < database\schema.sql"
cmd /c "`"$mysql`" -u root -p < database\seeds\seed_all.sql"
```

> O `schema.sql` **não apaga** nada existente, mas falha se as tabelas já existirem. Para recomeçar do zero: `DROP DATABASE rota_vocacional;` e execute os dois scripts novamente.

## 12. Configurar o arquivo `.env`

Na raiz do projeto:

```powershell
Copy-Item .env.example backend\.env
notepad backend\.env
```

Preencha principalmente:

| Variável | O que colocar |
|---|---|
| `DB_USER` / `DB_PASSWORD` | `rota_app` e a senha definida em `setup_user.sql` (ou `root` e a senha do root) |
| `JWT_SECRET` | **obrigatório**, mínimo de 32 caracteres aleatórios. Gere um: `-join ((48..57)+(65..90)+(97..122) \| Get-Random -Count 48 \| % {[char]$_})` |
| `FRONTEND_DIR` | `../frontend` (o servidor C++ também serve o frontend; veja seção 15) |
| `SERVER_PORT` | `8080` (padrão) |
| `CORS_ORIGIN` | só necessário se o frontend rodar em outro endereço (seção 16) |

O arquivo `.env` **não é versionado** (está no `.gitignore`). Variáveis de ambiente do sistema têm prioridade sobre o `.env`.

## 13. Compilar o backend

No PowerShell, a partir da raiz do projeto:

```powershell
cd backend
cmake -S . -B build `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake" `
  -DMYSQL_ROOT_DIR="C:/Program Files/MySQL/MySQL Server 8.0"
cmake --build build --config Release
```

- Na primeira execução o vcpkg compila as dependências (alguns minutos).
- Ajuste `MYSQL_ROOT_DIR` se o MySQL estiver em outro caminho.
- Ao final existe `backend\build\Release\rota_server.exe` (e `rota_tests.exe`). O CMake copia `libmysql.dll` para a mesma pasta.

## 14. Executar o servidor C++

Execute **a partir da pasta `backend`** (os caminhos `.env` e `../frontend` são relativos a ela):

```powershell
cd backend
.\build\Release\rota_server.exe .env
```

Saída esperada:

```
Conexão com o MySQL OK (127.0.0.1:3306/rota_vocacional)
Rota Vocacional API em http://127.0.0.1:8080/api/health
Frontend em http://localhost:8080/ (pasta: ../frontend)
```

Teste rápido (outro terminal): `Invoke-RestMethod http://localhost:8080/api/health`. Para encerrar: `Ctrl + C`.

Na primeira execução, o Firewall do Windows pode perguntar sobre acesso de rede: o servidor escuta apenas em `127.0.0.1` (padrão em `BIND_ADDRESS`), então pode permitir somente em redes privadas ou negar.

## 15. Executar o frontend

**Opção A — recomendada (um só endereço):** com `FRONTEND_DIR=../frontend` no `.env`, o próprio servidor C++ entrega o frontend. Basta abrir **<http://localhost:8080>**. Não há CORS envolvido (mesma origem).

**Opção B — frontend em servidor separado:** as páginas precisam ser servidas pela raiz da pasta `frontend` (não funcionam via `file://`). Exemplos:

```powershell
cd frontend
python -m http.server 5500          # se tiver Python
# ou:  npx http-server -p 5500      # se tiver Node.js
# ou:  extensão "Live Server" do VS Code (clique direito em index.html → Open with Live Server)
```

Depois ajuste `CORS_ORIGIN=http://localhost:5500` no `.env` e reinicie o servidor C++. **Atenção:** veja a limitação do CORS na seção 21 — por isso a Opção A é a recomendada.

## 16. Configurar a URL da API

Arquivo `frontend/js/config.js`. A regra padrão é:

- Frontend e API no **mesmo endereço** (`http://localhost:8080`, ou o seu domínio em produção) → usa `/api`.
- Frontend aberto em **outra porta de `localhost`** (ex.: Live Server em `:5500`) → usa `http://localhost:8080/api`.
- Para outro servidor/porta, edite `API_BASE_URL` no arquivo (e `SERVER_PORT` no `.env`).

Para hospedar em um servidor com domínio próprio, veja o guia completo em [`docs/guia-execucao-e-hospedagem.md`](docs/guia-execucao-e-hospedagem.md).

## 17. Testar os endpoints

Documentação completa em [`docs/api.md`](docs/api.md). Exemplos em PowerShell:

```powershell
$api = "http://localhost:8080/api"

# 1) Saúde da API e catálogo (públicos)
Invoke-RestMethod "$api/health"
(Invoke-RestMethod "$api/professions?q=enfermeiro").data.items | Select-Object id, name

# 2) Cadastro
$body = @{ name = "Ana Souza"; email = "ana@exemplo.com"; password = "Senha1234" } | ConvertTo-Json
$reg = Invoke-RestMethod -Method Post -Uri "$api/auth/register" -ContentType "application/json" -Body $body
$h = @{ Authorization = "Bearer $($reg.data.token)" }

# 3) Rota privada
(Invoke-RestMethod "$api/users/me" -Headers $h).data.user

# 4) Questionário: perguntas, iniciar, responder tudo com a 1ª alternativa e finalizar
$q = (Invoke-RestMethod "$api/questions" -Headers $h).data.questions
$attempt = (Invoke-RestMethod -Method Post -Uri "$api/questionnaires" -Headers $h -ContentType "application/json" -Body "{}").data
$answers = @($q | ForEach-Object { @{ questionId = $_.id; optionId = $_.options[0].id } })
Invoke-RestMethod -Method Post -Uri "$api/questionnaires/$($attempt.id)/answers" -Headers $h -ContentType "application/json" -Body (@{ answers = $answers } | ConvertTo-Json -Depth 5) | Out-Null
$res = Invoke-RestMethod -Method Post -Uri "$api/questionnaires/$($attempt.id)/complete" -Headers $h -ContentType "application/json" -Body "{}"
$res.data.result.topAreas | Select-Object name, percent, explanation
```

Erros de validação voltam com status `400` e `error.details` por campo; sem token, `401`.

## 18. Primeiro cadastro

1. Com o servidor rodando, abra <http://localhost:8080>.
2. Clique em **Criar conta**, informe nome, e-mail e uma senha com **8+ caracteres, letras e números**.
3. Você é levado ao questionário. Responda as 5 etapas (use **Salvar progresso** quando quiser pausar) e clique em **Finalizar e ver resultado**.
4. Em **Meu perfil** ficam seus dados, o histórico e as áreas de maior afinidade.

Para conferir a persistência no Workbench: `SELECT id, name, email, LEFT(password_hash, 12) FROM users;` (a senha aparece só como hash `$argon2id$...`) e `SELECT * FROM vocational_results;`.

**Recuperação de senha:** em *Entrar → Esqueci minha senha*, informe o e-mail. Como o envio real de e-mail não está integrado, o link de redefinição é impresso **no console do servidor** (`[e-mail simulado] ...`). Copie-o para o navegador.

## 19. Executar os testes

**Testes unitários em C++** (afinidade vocacional, JWT, hash de senha, validações):

```powershell
cd backend
ctest --test-dir build -C Release --output-on-failure
# ou diretamente:
.\build\Release\rota_tests.exe
```

**Testes de integração da API** (com o servidor rodando e o banco populado):

```powershell
powershell -ExecutionPolicy Bypass -File backend\tests\api_smoke_test.ps1
# Alternativa no Git Bash (precisa de python3):  bash backend/tests/api_smoke_test.sh
```

**Teste de fluxo da interface** (opcional; usa jsdom, não um navegador real; precisa de Node.js):

```powershell
npm install jsdom
node frontend\tests\ui_smoke_test.js
```

## 20. Problemas comuns e soluções

| Sintoma | Causa provável | Solução |
|---|---|---|
| `cmake` não é reconhecido | CMake fora do `PATH` | Reabra o terminal; adicione `C:\Program Files\CMake\bin` ao `PATH` |
| `Could NOT find MySQLClient` | Caminho do MySQL diferente ou sem arquivos de desenvolvimento | Passe `-DMYSQL_ROOT_DIR="C:/Program Files/MySQL/MySQL Server 8.x"`; reinstale pelo MySQL Installer marcando o *Server* completo |
| `Could not find a package configuration file provided by "Crow"` | CMake sem o toolchain do vcpkg | Use `-DCMAKE_TOOLCHAIN_FILE=...vcpkg.cmake` e confirme `$env:VCPKG_ROOT` |
| O build apaga/regera tudo e demora | vcpkg compilando dependências na 1ª vez | Normal; aguarde. As próximas builds são rápidas |
| `The code execution cannot proceed because libmysql.dll was not found` | DLL fora da pasta do `.exe` | Copie `libmysql.dll` (de `...MySQL Server 8.0\lib`) para `backend\build\Release` |
| `Erro ao iniciar: JWT_SECRET ausente ou curto demais` | `.env` sem segredo | Defina `JWT_SECRET` com 32+ caracteres (seção 12); rode o servidor a partir da pasta `backend` |
| `Can't connect to MySQL server on '127.0.0.1:3306'` | Serviço parado ou porta diferente | `Start-Service MySQL80` (admin); confira `DB_HOST`/`DB_PORT` |
| `Access denied for user` | Usuário/senha do `.env` incorretos | Reveja `DB_USER`/`DB_PASSWORD`; teste no Workbench com o mesmo usuário |
| `Unknown database 'rota_vocacional'` | `schema.sql` não executado | Execute a seção 11 |
| `Table ... already exists` ao rodar `schema.sql` de novo | Banco já criado | `DROP DATABASE rota_vocacional;` e rode `schema.sql` + `seed_all.sql` |
| Catálogo/Questionário vazios | Seeds não executados | Execute `database\seeds\seed_all.sql` |
| Porta 8080 em uso | Outro programa usa a porta | Mude `SERVER_PORT` no `.env` e a URL no navegador (e `config.js` se o frontend for separado) |
| Páginas sem estilo / em branco ao abrir o `.html` com duplo clique | `file://` não é suportado | Acesse por `http://localhost:8080` (seção 15) |
| "Não foi possível conectar ao servidor" no navegador | Backend parado ou `API_BASE_URL` errado | Inicie `rota_server.exe`; confira `frontend/js/config.js` |
| Erro de CORS no console (frontend em outra porta) | `CORS_ORIGIN` diferente do endereço real ou limitação do pré-voo | Use a Opção A (seção 15); veja a seção 21 |
| "Muitas tentativas de login" (429) | 8 falhas em 10 minutos para o mesmo e-mail | Aguarde alguns minutos ou reinicie o servidor |
| Link de recuperação não chega por e-mail | Envio real não implementado | O link aparece no console do servidor |

## 21. Situação dos testes e limitações conhecidas

**O que foi efetivamente executado (ambiente Linux — Ubuntu 24.04, GCC, MySQL 8.0.46, libsodium, Crow 1.2.0):**
- Build completo do backend com CMake + execução de **23 testes unitários C++** (afinidade, JWT, Argon2id, validações): todos passaram.
- **58 verificações de API** com `curl` contra o servidor real e o MySQL real: cadastro, login, logout e revogação de token, recuperação de senha (token real capturado do console), perfil, catálogo, filtros, questionário completo (salvar parcial, finalizar, idempotência), isolamento entre usuários, tentativas de SQL injection, JSON inválido, limitação de tentativas de login. Todas passaram.
- **33 verificações de interface** com jsdom (carregam as páginas reais, chamam a API real): home, catálogo, busca/filtro, proteção de rota, questionário em 5 etapas, resultado, perfil, login e cadastro. Todas passaram.
- Conferência da persistência no MySQL (usuários, respostas, resultados) e 200 requisições concorrentes sem erros.

**O que NÃO foi testado (seja transparente ao usar):**
- **A compilação no Windows 11 com MSVC/vcpkg não foi executada.** O código usa C++17 padrão e foram incluídos os ajustes conhecidos para MSVC (`/utf-8`, `winsock2` antes do `mysql.h`, DLL do MySQL), mas podem surgir pequenas diferenças na primeira compilação. Os comandos do README para Windows e os scripts `.ps1` seguem a documentação das ferramentas, porém não foram rodados.
- A interface **não foi aberta em um navegador real** (somente jsdom): layout visual, animações, responsividade e acessibilidade não foram auditados visualmente.
- **CORS entre origens diferentes:** os cabeçalhos de CORS são enviados nas respostas normais, mas na resposta de pré-voo (`OPTIONS`) gerada pelo roteador do Crow (testado com a versão 1.2.0 e com o código mais recente do repositório) a resposta saiu incompleta. Por isso o modo recomendado é a Opção A (mesma origem). Chamadas entre origens que exigem pré-voo (JSON + `Authorization`) podem falhar no navegador.
- O MySQL Workbench e o MySQL Installer do Windows não foram usados aqui (as instruções seguem o fluxo padrão dessas ferramentas; os scripts SQL foram executados com o cliente `mysql`).

**Limitações de produto:**
- Envio de e-mail é simulado (interface `IEmailSender` pronta para uma implementação real).
- Não há painel administrativo: perguntas, pesos e profissões são editados por SQL (veja `docs/architecture.md`).
- O token JWT fica no `localStorage` do navegador (simples para o projeto; em produção considere cookies `HttpOnly` e HTTPS).
- O servidor não faz HTTPS; use um proxy reverso para publicação.
- O questionário (15 perguntas) é um instrumento orientativo simples, sem validação psicométrica.
