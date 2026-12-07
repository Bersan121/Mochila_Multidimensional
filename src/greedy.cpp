#include "greedy.hpp"

#include "efficiency.hpp"
#include "local_search.hpp"

namespace mkp {

Solution greedy(const Instance& inst, const std::vector<double>& e) {
    Solution s(inst);
    const auto order = order_by_efficiency_desc(e);
    for (int j : order)
        if (s.fits(j)) s.add(j);
    // Fase ADD: após uma passada única nada mais cabe (a carga só cresce),
    // mas ela é mantida explícita e garante a maximalidade.
    add_phase(s, order);
    return s;
}

}  // namespace mkp
