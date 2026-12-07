#pragma once
// Instância do MKP e leitura do formato OR-Library (mknap1, mknapcb*).
#include <string>
#include <vector>

namespace mkp {

struct Instance {
    std::string name;      // "<m>.<n>-<idx>" (mknapcb), "mknap1-<k>" ou "<arquivo>-<k>"
    std::string file;      // nome do arquivo sem extensão (ex.: "mknapcb1")
    int index = 0;         // posição do problema no arquivo (0-based)
    int n = 0;             // itens
    int m = 0;             // recursos
    std::vector<double> p;   // lucros [n]
    std::vector<double> w;   // consumos, linha por recurso: w[i*n + j]
    std::vector<double> wT;  // transposta, contígua por item: wT[j*m + i]
    std::vector<double> b;   // capacidades [m]
    double reported_opt = 0;  // ótimo informado no arquivo (0 = desconhecido)

    double weight(int i, int j) const { return w[static_cast<size_t>(i) * n + j]; }
    const double* item(int j) const { return &wT[static_cast<size_t>(j) * m]; }
};

// Número de problemas no arquivo (primeiro token).
int count_problems(const std::string& path);

// Lê o problema k (0-based) do arquivo. Lança std::runtime_error se o arquivo
// estiver mal formado ou se a instância for inválida.
Instance load_instance(const std::string& path, int k);

// Monta uma instância a partir dos dados (usada nos testes) e a valida.
Instance make_instance(std::string name, std::vector<double> p,
                       const std::vector<std::vector<double>>& w_rows, std::vector<double> b);

}  // namespace mkp
