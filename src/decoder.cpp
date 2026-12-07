#include "decoder.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

#include "efficiency.hpp"

namespace mkp {

Decoder::Decoder(const Instance& inst, const std::vector<double>& e, double beta)
    : inst_(&inst), beta_(beta), bias_(static_cast<size_t>(inst.n)), greedy_rank_(static_cast<size_t>(inst.n)),
      idx_(static_cast<size_t>(inst.n)), score_(static_cast<size_t>(inst.n)) {
    if (!(beta >= 0)) throw std::invalid_argument("beta deve ser >= 0");
    if (e.size() != static_cast<size_t>(inst.n)) throw std::invalid_argument("|e| != n");

    // Eficiências infinitas (consumo nulo) viram 2× a maior finita, para ê ficar em (0, 1].
    double max_finite = 0;
    for (double v : e)
        if (std::isfinite(v)) max_finite = std::max(max_finite, v);
    if (max_finite <= 0) max_finite = 1;
    std::vector<double> ec(e);
    for (double& v : ec)
        if (!std::isfinite(v)) v = 2 * max_finite;
    const double emax = *std::max_element(ec.begin(), ec.end());
    for (int j = 0; j < inst.n; ++j) {
        // Piso positivo: lucro nulo daria ê = 0 e chave indefinida no ajuste.
        const double eh = std::max(ec[j] / emax, 1e-12);
        bias_[j] = beta == 0 ? 1.0 : std::pow(eh, beta);
    }

    const auto order = order_by_efficiency_desc(ec);
    for (int r = 0; r < inst.n; ++r) greedy_rank_[order[r]] = r;
}

void Decoder::sort_by_score(const double* keys) {
    const int n = inst_->n;
    for (int j = 0; j < n; ++j) {
        score_[j] = keys[j] * bias_[j];
        idx_[j] = j;
    }
    // Desempate pelo índice: ordem total, resultado determinístico.
    const double* sc = score_.data();
    std::sort(idx_.begin(), idx_.end(), [sc](int a, int b) { return sc[a] > sc[b] || (sc[a] == sc[b] && a < b); });
}

void Decoder::decode(const double* keys, Solution& out) {
    out.clear();
    sort_by_score(keys);
    for (int j : idx_)
        if (out.fits(j)) out.add(j);
}

void Decoder::adjust(double* keys, const Solution& target) {
    const int n = inst_->n;
    sort_by_score(keys);
    // Ordem-alvo: escolhidos primeiro, depois os demais, cada grupo na ordem do score original.
    int pos = 0;
    for (int pass = 0; pass < 2; ++pass)
        for (int j : idx_)
            if (target.has(j) == (pass == 0)) score_[j] = static_cast<double>(n - pos++) / n;  // s_j
    double kmax = 0;
    for (int j = 0; j < n; ++j) {
        keys[j] = score_[j] / bias_[j];
        kmax = std::max(kmax, keys[j]);
    }
    const double scale = 1.0 / (kmax * (1 + 1e-9));
    for (int j = 0; j < n; ++j) keys[j] *= scale;  // agora em (0, 1)
}

void Decoder::greedy_keys(double* keys) const {
    const int n = inst_->n;
    if (beta_ > 0) {
        // Chaves constantes: o score é ê^β e a ordem é a gulosa.
        std::fill(keys, keys + n, kMaxKey);
    } else {
        // D1: a chave codifica o posto na ordem gulosa.
        for (int j = 0; j < n; ++j) keys[j] = static_cast<double>(n - greedy_rank_[j]) / (n + 1);
    }
}

}  // namespace mkp
