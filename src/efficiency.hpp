#pragma once
// Eficiência dos itens: e_j = p_j / Σ_i (λ_i · w_ij).
#include <vector>

#include "instance.hpp"

namespace mkp {

// Pesos padrão λ_i = 1 / b_i (normalização pela capacidade).
std::vector<double> capacity_weights(const Instance& inst);

// Eficiência com pesos λ quaisquer (ex.: duais da relaxação LP).
// Item de consumo ponderado nulo recebe eficiência +inf se p_j > 0 (sempre vale a pena).
std::vector<double> efficiency(const Instance& inst, const std::vector<double>& lambda);

// Atalho para λ_i = 1 / b_i.
std::vector<double> efficiency(const Instance& inst);

// Índices ordenados por eficiência decrescente (desempate pelo menor índice: determinístico).
std::vector<int> order_by_efficiency_desc(const std::vector<double>& e);

}  // namespace mkp
