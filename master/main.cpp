#include "httplib.h"
#include <iostream>
#include <future>
#include <string>
#include <stdexcept>

// ─── Resultado de uma requisição ao escravo ────────────────────────────────────
struct SlaveResult {
    bool   success;
    std::string data;
    std::string error;
};

// ─── Thread do Escravo 1: health check + /palavras ────────────────────────────
SlaveResult consultarEscravo1(const std::string& host, int port, const std::string& text) {
    httplib::Client cli(host, port);
    cli.set_connection_timeout(3);
    cli.set_read_timeout(15);

    std::cout << "[mestre] Thread-1: verificando /health do slave1...\n";
    auto health = cli.Get("/health");
    if (!health || health->status != 200) {
        return {false, "", "Escravo 1 indisponivel (/health falhou)"};
    }
    std::cout << "[mestre] Thread-1: slave1 OK, enviando texto para /palavras...\n";

    auto resp = cli.Post("/palavras", text, "text/plain");
    if (!resp || resp->status != 200) {
        return {false, "", "Escravo 1 falhou ao processar /palavras"};
    }

    std::cout << "[mestre] Thread-1: resposta de slave1: " << resp->body << "\n";
    return {true, resp->body, ""};
}

// ─── Thread do Escravo 2: health check + /tamanho ────────────────────────────
SlaveResult consultarEscravo2(const std::string& host, int port, const std::string& text) {
    httplib::Client cli(host, port);
    cli.set_connection_timeout(3);
    cli.set_read_timeout(15);

    std::cout << "[mestre] Thread-2: verificando /health do slave2...\n";
    auto health = cli.Get("/health");
    if (!health || health->status != 200) {
        return {false, "", "Escravo 2 indisponivel (/health falhou)"};
    }
    std::cout << "[mestre] Thread-2: slave2 OK, enviando texto para /tamanho...\n";

    auto resp = cli.Post("/tamanho", text, "text/plain");
    if (!resp || resp->status != 200) {
        return {false, "", "Escravo 2 falhou ao processar /tamanho"};
    }

    std::cout << "[mestre] Thread-2: resposta de slave2: " << resp->body << "\n";
    return {true, resp->body, ""};
}

// ─── Mescla dois objetos JSON: {"a":1} + {"b":2}  ->  {"a":1,"b":2} ──────────
std::string mesclarJSON(const std::string& j1, const std::string& j2) {
    // Remove último '}' de j1 e primeiro '{' de j2, une com vírgula
    auto fim1 = j1.rfind('}');
    auto ini2 = j2.find('{');
    if (fim1 == std::string::npos || ini2 == std::string::npos) {
        return "{\"erro\":\"falha ao mesclar JSON\"}";
    }
    return j1.substr(0, fim1) + "," + j2.substr(ini2 + 1);
}

int main() {
    httplib::Server svr;

    // Endereços dos escravos (nomes de serviço do docker-compose)
    const std::string SLAVE1_HOST = "slave1";
    const int         SLAVE1_PORT = 8081;
    const std::string SLAVE2_HOST = "slave2";
    const int         SLAVE2_PORT = 8082;

    // ─── /health ──────────────────────────────────────────────────────────────
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\",\"servico\":\"mestre\"}", "application/json");
    });

    // ─── /analyze ─────────────────────────────────────────────────────────────
    svr.Post("/analyze", [&](const httplib::Request& req, httplib::Response& res) {
        std::string text = req.body;

        if (text.empty()) {
            res.status = 400;
            res.set_content("{\"erro\":\"Corpo da requisicao vazio\"}", "application/json");
            return;
        }

        std::cout << "[mestre] Recebida requisicao /analyze ("
                  << text.size() << " bytes). Disparando threads...\n";

        // ── Dispara as duas threads em paralelo ──────────────────────────────
        auto futuro1 = std::async(std::launch::async,
                                  consultarEscravo1,
                                  SLAVE1_HOST, SLAVE1_PORT, text);
        auto futuro2 = std::async(std::launch::async,
                                  consultarEscravo2,
                                  SLAVE2_HOST, SLAVE2_PORT, text);

        // ── Aguarda ambas terminarem ─────────────────────────────────────────
        SlaveResult r1 = futuro1.get();
        SlaveResult r2 = futuro2.get();

        // ── Verifica erros ────────────────────────────────────────────────────
        if (!r1.success) {
            res.status = 503;
            res.set_content("{\"erro\":\"" + r1.error + "\"}", "application/json");
            return;
        }
        if (!r2.success) {
            res.status = 503;
            res.set_content("{\"erro\":\"" + r2.error + "\"}", "application/json");
            return;
        }

        // ── Combina os dois JSONs e devolve ao cliente ────────────────────────
        std::string combinado = mesclarJSON(r1.data, r2.data);
        std::cout << "[mestre] Resposta consolidada: " << combinado << "\n";
        res.set_content(combinado, "application/json");
    });

    std::cout << "[mestre] Servidor rodando na porta 8080\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}
