#include "httplib.h"
#include <iostream>
#include <sstream>
#include <string>
#include <algorithm>
#include <cctype>
#include <climits>

std::string limparPalavra(const std::string& word) {
    std::string limpa;
    for (unsigned char c : word) {
        // Aceita letras (ASCII), acentos e Ç (bytes altos em UTF-8)
        if (std::isalnum(c) || c >= 128) {
            limpa += c;
        }
    }
    return limpa;
}

// Escapa caracteres especiais para JSON
std::string jsonEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"')       out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else                out += c;
    }
    return out;
}

int main() {
    httplib::Server svr;

    // ─── /health ──────────────────────────────────────────────────────────────
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\",\"slave\":\"slave2\"}", "application/json");
        std::cout << "[slave2] health check OK\n";
    });

    // ─── /tamanho ─────────────────────────────────────────────────────────────
    // Recebe texto no body, devolve a palavra mais curta e a mais longa
    svr.Post("/tamanho", [](const httplib::Request& req, httplib::Response& res) {
        std::string text = req.body;
        std::istringstream iss(text);
        std::string word;
        std::string mais_curta, mais_longa;

        while (iss >> word) {
            std::string limpa = limparPalavra(word);
            if (limpa.empty()) continue;

            if (mais_curta.empty() || limpa.size() < mais_curta.size()) {
                mais_curta = limpa;
            }
            if (mais_longa.empty() || limpa.size() > mais_longa.size()) {
                mais_longa = limpa;
            }
        }

        std::string json = "{\"palavra_mais_curta\":\"" + jsonEscape(mais_curta) +
                           "\",\"palavra_mais_longa\":\"" + jsonEscape(mais_longa) + "\"}";

        std::cout << "[slave2] /tamanho -> curta='" << mais_curta
                  << "' longa='" << mais_longa << "'\n";

        res.set_content(json, "application/json");
    });

    std::cout << "[slave2] Servidor rodando na porta 8082\n";
    svr.listen("0.0.0.0", 8082);
    return 0;
}
