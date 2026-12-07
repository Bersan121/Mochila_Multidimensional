#include "local_search.hpp"

#include "efficiency.hpp"

namespace mkp {

int add_phase(Solution& s, const std::vector<int>& order) {
    int added = 0;
    for (int j : order)
        if (!s.has(j) && s.fits(j)) {
            s.add(j);
            ++added;
        }
    return added;
}

LocalSearch::LocalSearch(const std::vector<double>& e) : desc_(order_by_efficiency_desc(e)), asc_(desc_.rbegin(), desc_.rend()) {}

LocalSearchStats LocalSearch::run(Solution& s, int max_passes) const {
    LocalSearchStats st;
    const auto& p = s.instance().p;
    st.adds += add_phase(s, desc_);
    bool improved = true;
    while (improved && (max_passes <= 0 || st.passes < max_passes)) {
        improved = false;
        ++st.passes;
        for (int j : desc_) {  // candidato a entrar
            if (s.has(j)) continue;
            for (int i : asc_) {  // candidato a sair
                if (!s.has(i) || !(p[j] > p[i])) continue;
                if (!s.swap_fits(i, j)) continue;
                s.remove(i);
                s.add(j);
                st.adds += add_phase(s, desc_);
                ++st.swaps;
                improved = true;
                break;  // primeira melhora; segue para o próximo j
            }
        }
    }
    return st;
}

}  // namespace mkp
