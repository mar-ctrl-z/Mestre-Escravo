# ── Estágio 1: compilação ────────────────────────────────────────────────────
FROM ubuntu:22.04 AS builder

RUN apt-get update && \
    apt-get install -y g++ curl && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app

RUN curl -sSL https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h \
        -o httplib.h

COPY main.cpp .

RUN g++ -std=c++17 -O2 -Wall -o escravo2 main.cpp -lpthread

# ── Estágio 2: imagem final mínima ───────────────────────────────────────────
FROM ubuntu:22.04

RUN apt-get update && \
    apt-get install -y libstdc++6 && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/escravo2 .

EXPOSE 8082
CMD ["./escravo2"]
