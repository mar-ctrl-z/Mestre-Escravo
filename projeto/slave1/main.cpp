#include "httplib.h"
#include <iostream>
#include <sstream>
#include <set>
#include <string>
#include <algorithm>
#include <cctype>

// Remove pontuação de uma palavra para contagem justa
std::string limparPalavra(const std::string& word) {
    std::string limpa;
    for (char c : word) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            limpa += std::tolower(static_cast<unsigned char>(c));
        }
    }
    return limpa;
}

int main() {
    httplib::Server svr;

    // ─── /health ──────────────────────────────────────────────────────────────
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        res.set_content("{\"status\":\"ok\",\"slave\":\"slave1\"}", "application/json");
        std::cout << "[slave1] health check OK\n";
    });

    // ─── /palavras ─────────────────────────────────────────────────────────────
    // Recebe texto no body, devolve total de palavras e palavras únicas
    svr.Post("/palavras", [](const httplib::Request& req, httplib::Response& res) {
        std::string text = req.body;
        std::istringstream iss(text);
        std::string word;
        int total = 0;
        std::set<std::string> unicas;

        while (iss >> word) {
            std::string limpa = limparPalavra(word);
            if (!limpa.empty()) {
                total++;
                unicas.insert(limpa);
            }
        }

        std::string json = "{\"total_palavras\":" + std::to_string(total) +
                           ",\"palavras_unicas\":" + std::to_string(static_cast<int>(unicas.size())) + "}";

        std::cout << "[slave1] /palavras -> total=" << total
                  << " unicas=" << unicas.size() << "\n";

        res.set_content(json, "application/json");
    });

    std::cout << "[slave1] Servidor rodando na porta 8081\n";
    svr.listen("0.0.0.0", 8081);
    return 0;
}
