#pragma once
// Baseline guloso determinístico por eficiência decrescente (+ fase ADD).
#include <vector>

#include "solution.hpp"

namespace mkp {

// Insere os itens em ordem decrescente de e (desempate pelo índice) quando cabem.
Solution greedy(const Instance& inst, const std::vector<double>& e);

}  // namespace mkp
