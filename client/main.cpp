#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>

// ─── Leitura simples de valor JSON por chave ─────────────────────────────────
std::string lerValorJSON(const std::string& json, const std::string& chave) {
    std::string busca = "\"" + chave + "\":";
    auto pos = json.find(busca);
    if (pos == std::string::npos) return "";
    pos += busca.size();
    // Ignora espaços
    while (pos < json.size() && json[pos] == ' ') ++pos;
    if (pos >= json.size()) return "";

    if (json[pos] == '"') {
        // Valor string
        ++pos;
        std::string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\') ++pos; // escape
            if (pos < json.size()) val += json[pos++];
        }
        return val;
    } else {
        // Valor numérico
        std::string val;
        while (pos < json.size() && json[pos] != ',' && json[pos] != '}') {
            val += json[pos++];
        }
        return val;
    }
}

void exibirAjuda(const char* prog) {
    std::cout << "\nUso: " << prog << " <arquivo.txt> [host] [porta]\n\n"
              << "  arquivo.txt  Arquivo com lista de palavras (uma por linha)\n"
              << "  host         Endereço do Mestre (padrão: localhost)\n"
              << "  porta        Porta do Mestre (padrão: 8080)\n\n"
              << "Exemplos:\n"
              << "  " << prog << " palavras.txt\n"
              << "  " << prog << " palavras.txt localhost 8080\n\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        exibirAjuda(argv[0]);
        return 1;
    }

    std::string arquivo = argv[1];
    std::string host    = (argc > 2) ? argv[2] : "localhost";
    int         porta   = (argc > 3) ? std::stoi(argv[3]) : 8080;

    // ─── Lê o arquivo ─────────────────────────────────────────────────────────
    std::ifstream f(arquivo);
    if (!f.is_open()) {
        std::cerr << "[cliente] ERRO: nao foi possivel abrir o arquivo: " << arquivo << "\n";
        return 1;
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string conteudo = ss.str();

    if (conteudo.empty()) {
        std::cerr << "[cliente] ERRO: arquivo vazio.\n";
        return 1;
    }

    // ─── Envia ao Mestre ──────────────────────────────────────────────────────
    std::cout << "┌─────────────────────────────────────────┐\n"
              << "│     CLIENTE - SISTEMA DISTRIBUÍDO C++    │\n"
              << "└─────────────────────────────────────────┘\n"
              << " Arquivo  : " << arquivo       << "\n"
              << " Tamanho  : " << conteudo.size() << " bytes\n"
              << " Destino  : " << host << ":" << porta << "\n"
              << " Enviando...\n\n";

    httplib::Client cli(host, porta);
    cli.set_connection_timeout(5);
    cli.set_read_timeout(30);

    auto resp = cli.Post("/analyze", conteudo, "text/plain");

    // ─── Trata resposta ───────────────────────────────────────────────────────
    if (!resp) {
        std::cerr << "[cliente] ERRO: sem resposta do Mestre em "
                  << host << ":" << porta << "\n"
                  << "         Verifique se os containers estao rodando.\n";
        return 1;
    }

    if (resp->status != 200) {
        std::cerr << "[cliente] ERRO HTTP " << resp->status << ":\n"
                  << resp->body << "\n";
        return 1;
    }

    // ─── Exibe resultados formatados ──────────────────────────────────────────
    const std::string& json = resp->body;

    std::string total   = lerValorJSON(json, "total_palavras");
    std::string unicas  = lerValorJSON(json, "palavras_unicas");
    std::string curta   = lerValorJSON(json, "palavra_mais_curta");
    std::string longa   = lerValorJSON(json, "palavra_mais_longa");

    std::cout << "┌─────────────────────────────────────────┐\n"
              << "│            RESULTADO DA ANÁLISE          │\n"
              << "├─────────────────────────────────────────┤\n"
              << "│  Total de palavras   : " << std::left << std::setw(17) << total  << "│\n"
              << "│  Palavras únicas     : " << std::setw(17) << unicas << "│\n"
              << "│  Palavra mais curta  : " << std::setw(17) << curta  << "│\n"
              << "│  Palavra mais longa  : " << std::setw(17) << longa  << "│\n"
              << "└─────────────────────────────────────────┘\n\n"
              << " JSON bruto: " << json << "\n";

    return 0;
}
