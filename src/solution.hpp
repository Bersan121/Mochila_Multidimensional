#pragma once
// Solução do MKP com consumo acumulado: inserção, remoção e teste em O(m).
#include <cstdint>
#include <vector>

#include "instance.hpp"

namespace mkp {

// Tolerância relativa nas restrições. Com dados inteiros (mknapcb) as somas são
// exatas em double e ela não tem efeito; serve só para o mknap1 fracionário.
constexpr double kFeasTol = 1e-9;

inline bool within_capacity(double load, double cap) { return load <= cap + kFeasTol * (cap > 1.0 ? cap : 1.0); }

class Solution {
public:
    explicit Solution(const Instance& inst);

    const Instance& instance() const { return *inst_; }
    bool has(int j) const { return x_[static_cast<size_t>(j)] != 0; }
    const std::vector<std::uint8_t>& x() const { return x_; }
    const std::vector<double>& load() const { return load_; }
    double profit() const { return profit_; }
    int size() const { return count_; }

    // O(m): o item j (fora da solução) cabe sem violar nenhuma capacidade?
    bool fits(int j) const;
    // O(m): trocar i (dentro) por j (fora) mantém a viabilidade?
    bool swap_fits(int i, int j) const;
    // O(m). Pré-condição: j fora (add) ou dentro (remove). Não testam viabilidade.
    void add(int j);
    void remove(int j);
    void clear();

    // Folga normalizada Σ_i (b_i − load_i)/b_i (critério de desempate).
    double slack() const;

    // Verificador independente: recalcula lucro e consumo do zero em O(nm),
    // a partir apenas de x, e confere viabilidade e coerência com o estado
    // incremental. Não usa load_ nem profit_ no cálculo.
    bool is_feasible_from_scratch() const;
    // true se nenhum item de fora cabe.
    bool is_maximal() const;

private:
    const Instance* inst_;
    std::vector<std::uint8_t> x_;
    std::vector<double> load_;
    double profit_ = 0;
    int count_ = 0;
};

// Verificador independente sobre um vetor de seleção qualquer: devolve true se
// x é viável e, em profit_out, o lucro recalculado.
bool verify(const Instance& inst, const std::vector<std::uint8_t>& x, double* profit_out = nullptr);

}  // namespace mkp
