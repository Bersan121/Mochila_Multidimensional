#pragma once
#include <cmath>
#include <string>
#include <vector>

#include "instance.hpp"
#include "rng.hpp"
#include "solution.hpp"

namespace mkptest {

inline std::string data_path(const std::string& file) { return std::string(MKP_SOURCE_DIR) + "/data/" + file; }

// Exemplo de 5 itens e 2 recursos (CPU, RAM) da Seção 2.2 do relatório.
inline mkp::Instance example5() {
    return mkp::make_instance("exemplo5", {10, 7, 8, 4, 6},
                              {{4, 2, 3, 1, 3},   // CPU
                               {2, 3, 3, 2, 1}},  // RAM
                              {7, 6});
}

// Instância aleatória pequena no estilo Chu & Beasley (pesos inteiros).
inline mkp::Instance random_instance(mkp::Rng& rng, int n, int m, const std::string& name) {
    std::vector<std::vector<double>> w(static_cast<size_t>(m), std::vector<double>(static_cast<size_t>(n)));
    std::vector<double> b(static_cast<size_t>(m)), p(static_cast<size_t>(n));
    const double alpha = 0.25 + 0.25 * static_cast<double>(rng.uniform_int(0, 2));
    for (int i = 0; i < m; ++i) {
        double sum = 0;
        for (int j = 0; j < n; ++j) sum += (w[i][j] = static_cast<double>(rng.uniform_int(0, 50)));
        b[i] = std::floor(alpha * sum);
    }
    for (int j = 0; j < n; ++j) {
        double s = 0;
        for (int i = 0; i < m; ++i) s += w[i][j];
        p[j] = std::floor(s / m + 25 * rng.uniform01()) + 1;
    }
    return mkp::make_instance(name, p, w, b);
}

// Enumeração exaustiva por código de Gray: percorre os 2^n subconjuntos
// mudando um item por vez na Solution incremental. Confere, em cada
// subconjunto, o estado incremental contra o verificador independente.
// Devolve o ótimo e incrementa *mismatches a cada divergência.
inline double enumerate_optimum(const mkp::Instance& inst, int* mismatches) {
    mkp::Solution s(inst);
    double best = 0;  // conjunto vazio é sempre viável
    const unsigned long long total = 1ULL << inst.n;
    for (unsigned long long g = 1; g < total; ++g) {
        const int j = __builtin_ctzll(g);  // bit que muda no código de Gray
        if (s.has(j)) s.remove(j); else s.add(j);
        bool feas_inc = true;
        for (int i = 0; i < inst.m; ++i)
            if (!mkp::within_capacity(s.load()[i], inst.b[i])) feas_inc = false;
        double prof = 0;
        const bool feas = mkp::verify(inst, s.x(), &prof);
        if (feas != feas_inc || std::fabs(prof - s.profit()) > 1e-6) ++*mismatches;
        if (feas && prof > best) best = prof;
    }
    return best;
}

}  // namespace mkptest
