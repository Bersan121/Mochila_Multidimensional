#include "solution.hpp"

#include <cmath>

namespace mkp {

Solution::Solution(const Instance& inst)
    : inst_(&inst), x_(static_cast<size_t>(inst.n), 0), load_(static_cast<size_t>(inst.m), 0.0) {}

bool Solution::fits(int j) const {
    const double* wj = inst_->item(j);
    for (int i = 0; i < inst_->m; ++i)
        if (!within_capacity(load_[i] + wj[i], inst_->b[i])) return false;
    return true;
}

bool Solution::swap_fits(int out, int in) const {
    const double* wo = inst_->item(out);
    const double* wi = inst_->item(in);
    for (int i = 0; i < inst_->m; ++i)
        if (!within_capacity(load_[i] - wo[i] + wi[i], inst_->b[i])) return false;
    return true;
}

void Solution::add(int j) {
    const double* wj = inst_->item(j);
    for (int i = 0; i < inst_->m; ++i) load_[i] += wj[i];
    profit_ += inst_->p[j];
    x_[static_cast<size_t>(j)] = 1;
    ++count_;
}

void Solution::remove(int j) {
    const double* wj = inst_->item(j);
    for (int i = 0; i < inst_->m; ++i) load_[i] -= wj[i];
    profit_ -= inst_->p[j];
    x_[static_cast<size_t>(j)] = 0;
    --count_;
}

void Solution::clear() {
    std::fill(x_.begin(), x_.end(), 0);
    std::fill(load_.begin(), load_.end(), 0.0);
    profit_ = 0;
    count_ = 0;
}

double Solution::slack() const {
    double s = 0;
    for (int i = 0; i < inst_->m; ++i)
        if (inst_->b[i] > 0) s += (inst_->b[i] - load_[i]) / inst_->b[i];
    return s;
}

bool verify(const Instance& inst, const std::vector<std::uint8_t>& x, double* profit_out) {
    if (x.size() != static_cast<size_t>(inst.n)) return false;
    double profit = 0;
    for (int j = 0; j < inst.n; ++j)
        if (x[j]) profit += inst.p[j];
    if (profit_out) *profit_out = profit;
    // Recalcula linha a linha pela matriz w (não pela transposta).
    for (int i = 0; i < inst.m; ++i) {
        double load = 0;
        for (int j = 0; j < inst.n; ++j)
            if (x[j]) load += inst.weight(i, j);
        if (!within_capacity(load, inst.b[i])) return false;
    }
    return true;
}

bool Solution::is_feasible_from_scratch() const {
    double profit = 0;
    if (!verify(*inst_, x_, &profit)) return false;
    // O estado incremental tem de bater com o recálculo.
    const double tol = 1e-6 * (std::fabs(profit) > 1.0 ? std::fabs(profit) : 1.0);
    if (std::fabs(profit - profit_) > tol) return false;
    int count = 0;
    for (auto v : x_) count += v;
    return count == count_;
}

bool Solution::is_maximal() const {
    for (int j = 0; j < inst_->n; ++j)
        if (!has(j) && fits(j)) return false;
    return true;
}

}  // namespace mkp
