#pragma once
// Busca local para o MKP: ADD e SWAP 1-1 com primeira melhora.
#include <cstdint>
#include <vector>

#include "solution.hpp"

namespace mkp {

// Insere, na ordem dada, todo item de fora que couber. Devolve quantos inseriu.
int add_phase(Solution& s, const std::vector<int>& order);

struct LocalSearchStats {
    int passes = 0;   // passadas executadas
    int swaps = 0;    // trocas 1-1 aceitas
    int adds = 0;     // inserções feitas pelo ADD
};

class LocalSearch {
public:
    // e: eficiência dos itens. Os itens de fora são percorridos por e
    // decrescente e os de dentro por e crescente.
    explicit LocalSearch(const std::vector<double>& e);

    // ADD inicial e passadas de SWAP 1-1 (primeira melhora, seguida de ADD)
    // até não haver melhora ou atingir max_passes (≤ 0: sem limite).
    // A solução nunca piora, continua viável e termina maximal.
    LocalSearchStats run(Solution& s, int max_passes = 0) const;

    const std::vector<int>& order_desc() const { return desc_; }

private:
    std::vector<int> desc_;  // eficiência decrescente
    std::vector<int> asc_;   // eficiência crescente
};

}  // namespace mkp
