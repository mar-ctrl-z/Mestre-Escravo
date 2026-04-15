# Sistema Distribuído – Threads, Middleware e Docker (C++17)

Implementação de um sistema distribuído mestre–escravo em C++ puro, com comunicação
REST HTTP, concorrência via `std::async` e orquestração com Docker Compose.

---

## Arquitetura

```
┌──────────────────────────────────────────────────────────────────┐
│  NOTEBOOK 1 (fora do Docker)                                     │
│  ┌─────────────────────────────────────────────────┐             │
│  │  Cliente (CLI)                                  │             │
│  │  • Lê arquivo .txt                              │             │
│  │  • POST /analyze → Mestre:8080                  │             │
│  │  • Exibe resultado formatado                    │             │
│  └──────────────────────┬──────────────────────────┘             │
└─────────────────────────│────────────────────────────────────────┘
                          │ HTTP REST
┌─────────────────────────▼────────────────────────────────────────┐
│  NOTEBOOK 2 (Docker Compose)                                     │
│                                                                  │
│  ┌──────────────────────────────────┐                            │
│  │  Container 1 – MESTRE :8080      │                            │
│  │  • POST /analyze                 │                            │
│  │  • Dispara 2 threads em paralelo │                            │
│  │    ├── Thread 1 ──► slave1:8081  │                            │
│  │    └── Thread 2 ──► slave2:8082  │                            │
│  │  • Aguarda ambas e combina JSON  │                            │
│  └──────────┬───────────────┬───────┘                            │
│             │               │                                    │
│  ┌──────────▼──────┐  ┌─────▼────────────┐                      │
│  │ Container 2     │  │ Container 3       │                      │
│  │ ESCRAVO 1 :8081 │  │ ESCRAVO 2 :8082   │                      │
│  │ GET  /health    │  │ GET  /health      │                      │
│  │ POST /palavras  │  │ POST /tamanho     │                      │
│  │ → total words   │  │ → curta / longa   │                      │
│  │ → unique words  │  │                   │                      │
│  └─────────────────┘  └───────────────────┘                      │
└──────────────────────────────────────────────────────────────────┘
```

---

## Estrutura do projeto

```
projeto/
├── client/
│   ├── main.cpp        ← Código do Cliente (CLI)
│   ├── Makefile        ← Compila o cliente localmente
│   └── palavras.txt    ← Arquivo de exemplo para teste
├── master/
│   ├── main.cpp        ← Código do Mestre
│   └── Dockerfile
├── slave1/
│   ├── main.cpp        ← Escravo 1 (contagem de palavras)
│   └── Dockerfile
├── slave2/
│   ├── main.cpp        ← Escravo 2 (tamanho das palavras)
│   └── Dockerfile
├── docker-compose.yml  ← Orquestra os 3 containers
└── README.md
```

---

## Pré-requisitos

| Ferramenta | Versão mínima |
|------------|---------------|
| Docker     | 20.x          |
| Docker Compose | v2 (`docker compose`) ou v1 (`docker-compose`) |
| g++        | 11+ (C++17)   |
| curl       | qualquer      |

---

## Como executar

### 1. Suba os servidores (Notebook 2)

```bash
# Na raiz do projeto:
docker compose up --build
```

Aguarde até ver as mensagens:
```
slave1  | [slave1] Servidor rodando na porta 8081
slave2  | [slave2] Servidor rodando na porta 8082
master  | [mestre] Servidor rodando na porta 8080
```

Para rodar em segundo plano:
```bash
docker compose up --build -d
```

Para ver os logs:
```bash
docker compose logs -f
```

---

### 2. Compile o cliente (Notebook 1)

```bash
cd client/
make
```

O Makefile baixa automaticamente o `httplib.h` e compila o executável `cliente`.

---

### 3. Execute o cliente

```bash
# Usando o arquivo de exemplo:
./cliente palavras.txt

# Especificando host/porta (se o Mestre estiver em outro IP):
./cliente palavras.txt 192.168.1.100 8080
```

---

## Exemplo de saída

```
┌─────────────────────────────────────────┐
│     CLIENTE - SISTEMA DISTRIBUÍDO C++    │
└─────────────────────────────────────────┘
 Arquivo  : palavras.txt
 Tamanho  : 143 bytes
 Destino  : localhost:8080
 Enviando...

┌─────────────────────────────────────────┐
│            RESULTADO DA ANÁLISE          │
├─────────────────────────────────────────┤
│  Total de palavras   : 20               │
│  Palavras únicas     : 14               │
│  Palavra mais curta  : uva              │
│  Palavra mais longa  : framboesa        │
└─────────────────────────────────────────┘

 JSON bruto: {"total_palavras":20,"palavras_unicas":14,"palavra_mais_curta":"uva","palavra_mais_longa":"framboesa"}
```

---

## Endpoints da API

### Mestre (porta 8080)
| Método | Endpoint   | Descrição                                  |
|--------|------------|--------------------------------------------|
| GET    | /health    | Verifica se o Mestre está vivo             |
| POST   | /analyze   | Recebe texto puro no body, retorna JSON    |

### Escravo 1 (porta 8081)
| Método | Endpoint   | Descrição                                            |
|--------|------------|------------------------------------------------------|
| GET    | /health    | Verifica disponibilidade                             |
| POST   | /palavras  | Recebe texto, retorna `total_palavras` e `palavras_unicas` |

### Escravo 2 (porta 8082)
| Método | Endpoint   | Descrição                                              |
|--------|------------|--------------------------------------------------------|
| GET    | /health    | Verifica disponibilidade                               |
| POST   | /tamanho   | Recebe texto, retorna `palavra_mais_curta` e `palavra_mais_longa` |

---

## Testar com curl

```bash
# Verificar saúde dos serviços
curl http://localhost:8080/health
curl http://localhost:8081/health
curl http://localhost:8082/health

# Análise completa via Mestre
curl -X POST http://localhost:8080/analyze \
     -H "Content-Type: text/plain" \
     --data-binary @client/palavras.txt

# Testar Escravo 1 diretamente
curl -X POST http://localhost:8081/palavras \
     -H "Content-Type: text/plain" \
     -d $'banana\nmaçã\nuva\nbanana\nkiwi'

# Testar Escravo 2 diretamente
curl -X POST http://localhost:8082/tamanho \
     -H "Content-Type: text/plain" \
     -d $'banana\nmaçã\nuva\nframboesa'
```

---

## Como funciona (fluxo detalhado)

1. **Cliente** lê o arquivo `.txt` e envia o conteúdo via `POST /analyze` para o **Mestre**.
2. **Mestre** recebe o texto e dispara **duas threads em paralelo** com `std::async`:
   - **Thread 1** → checa `GET /health` do Escravo 1; se OK, envia `POST /palavras`.
   - **Thread 2** → checa `GET /health` do Escravo 2; se OK, envia `POST /tamanho`.
3. O Mestre aguarda as duas futures com `.get()` e **combina** os dois JSONs em um único objeto.
4. O resultado consolidado é devolvido ao **Cliente** como JSON.

---

## Parar os containers

```bash
docker compose down
```

---

## Dependências

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) — biblioteca HTTP header-only para C++
  (baixada automaticamente pelo Makefile e pelos Dockerfiles)
