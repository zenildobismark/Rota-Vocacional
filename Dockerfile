# Rota Vocacional - imagem do backend (C++/Crow) + frontend estatico.
# Contexto de build: a raiz do projeto (a pasta que contem backend/ e frontend/).

# ---------- Etapa 1: compilar ----------
FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates \
        libmysqlclient-dev libsodium-dev nlohmann-json3-dev libasio-dev \
    && rm -rf /var/lib/apt/lists/*

# Crow nao esta no apt: instala a versao com que o projeto foi testado (header-only).
ARG CROW_VERSION=v1.2.0
RUN git clone --depth 1 --branch ${CROW_VERSION} https://github.com/CrowCpp/Crow.git /tmp/crow \
    && cmake -S /tmp/crow -B /tmp/crow/build \
        -DCROW_BUILD_EXAMPLES=OFF -DCROW_BUILD_TESTS=OFF -DCROW_INSTALL=ON \
    && cmake --install /tmp/crow/build \
    && rm -rf /tmp/crow

WORKDIR /src
COPY backend/ backend/
# -j2: o Crow consome bastante memoria ao compilar; evita estourar a RAM padrao do Docker Desktop.
RUN cmake -S backend -B backend/build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build backend/build --target rota_server -j2

# ---------- Etapa 2: imagem final (so o necessario para executar) ----------
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        libmysqlclient21 libsodium23 ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home --shell /usr/sbin/nologin rota

WORKDIR /app/backend
COPY --from=build /src/backend/build/rota_server /app/backend/rota_server
COPY frontend/ /app/frontend/

# O servidor C++ entrega o frontend; as demais variaveis vem do docker-compose.yml.
ENV BIND_ADDRESS=0.0.0.0 \
    SERVER_PORT=8080 \
    FRONTEND_DIR=/app/frontend

USER rota
EXPOSE 8080
# Sem arquivo .env: a configuracao vem das variaveis de ambiente.
CMD ["./rota_server"]
