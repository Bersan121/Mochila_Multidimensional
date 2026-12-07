#include "efficiency.hpp"

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace mkp {

std::vector<double> capacity_weights(const Instance& inst) {
    std::vector<double> lambda(static_cast<size_t>(inst.m));
    for (int i = 0; i < inst.m; ++i)
        // Capacidade nula: o recurso só admite itens de consumo zero; peso grande.
        lambda[i] = inst.b[i] > 0 ? 1.0 / inst.b[i] : 1e12;
    return lambda;
}

std::vector<double> efficiency(const Instance& inst, const std::vector<double>& lambda) {
    if (lambda.size() != static_cast<size_t>(inst.m)) throw std::invalid_argument("efficiency: |lambda| != m");
    std::vector<double> e(static_cast<size_t>(inst.n));
    for (int j = 0; j < inst.n; ++j) {
        const double* wj = inst.item(j);
        double denom = 0;
        for (int i = 0; i < inst.m; ++i) denom += lambda[i] * wj[i];
        if (denom > 0)
            e[j] = inst.p[j] / denom;
        else
            e[j] = inst.p[j] > 0 ? std::numeric_limits<double>::infinity() : 0.0;
    }
    return e;
}

std::vector<double> efficiency(const Instance& inst) { return efficiency(inst, capacity_weights(inst)); }

std::vector<int> order_by_efficiency_desc(const std::vector<double>& e) {
    std::vector<int> ord(e.size());
    std::iota(ord.begin(), ord.end(), 0);
    std::stable_sort(ord.begin(), ord.end(), [&](int a, int b) { return e[a] > e[b]; });
    return ord;
}

}  // namespace mkp
