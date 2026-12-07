#include "brkga.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <unordered_set>

namespace mkp {
namespace {

std::uint64_t splitmix64(std::uint64_t z) {
    z += 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

// Estado de uma execução: população atual e próxima em buffers planos (P × n).
class Engine {
public:
    Engine(const Instance& inst, const std::vector<double>& e, const BrkgaParams& prm, Rng& rng, std::ostream* conv)
        : inst_(inst), prm_(prm), rng_(rng), conv_(conv), n_(inst.n), dec_(inst, e, prm.beta), ls_(e), work_(inst),
          res_(inst) {
        if (prm.P < 2) throw std::invalid_argument("P deve ser >= 2");
        if (!(prm.pe > 0 && prm.pe < 1 && prm.pm >= 0 && prm.pe + prm.pm < 1))
            throw std::invalid_argument("pe e pm devem satisfazer 0 < pe, 0 <= pm, pe + pm < 1");
        P_ = prm.P;
        Pe_ = std::max(1, static_cast<int>(std::ceil(prm.pe * P_)));
        Pm_ = static_cast<int>(std::ceil(prm.pm * P_));
        if (Pe_ + Pm_ >= P_) Pm_ = std::max(0, P_ - Pe_ - 1);
        keys_.assign(static_cast<size_t>(P_) * n_, 0.0);
        next_keys_ = keys_;
        fit_.assign(P_, 0.0);
        slack_.assign(P_, 0.0);
        hash_.assign(P_, 0);
        next_fit_ = fit_;
        next_slack_ = slack_;
        next_hash_ = hash_;
        order_.resize(P_);
        res_.best.clear();
    }

    BrkgaResult run() {
        t0_ = std::chrono::steady_clock::now();
        best_profit_ = -1;
        init_population();
        long long since_improve = 0;
        while (!stop_) {
            ++gen_;
            const double before = best_profit_;
            next_generation();
            if (stop_) break;
            sort_population();
            const bool improved = best_profit_ > before;
            log_if(improved);
            since_improve = improved ? 0 : since_improve + 1;
            if (prm_.restart > 0 && since_improve >= prm_.restart) {
                restart();
                since_improve = 0;
                if (!stop_) sort_population();
            }
        }
        if (conv_ && gen_ > 0) log_if(true);  // linha final com o estado no fim da execução
        res_.total_time = elapsed();
        res_.total_evals = evals_;
        res_.generations = gen_;
        res_.restarts = restarts_;
        return std::move(res_);
    }

private:
    double elapsed() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0_).count(); }
    double* key(std::vector<double>& buf, int r) { return &buf[static_cast<size_t>(r) * n_]; }

    void random_keys(double* k) {
        for (int j = 0; j < n_; ++j) k[j] = rng_.uniform01();
    }

    // Avalia o cromossomo k (que pode ser reescrito pelo ajuste lamarckiano).
    void evaluate(double* k, double& fit, double& slack, std::uint64_t& h) {
        dec_.decode(k, work_);
        ++evals_;
        bool did_ls = false, did_full = false;
        if (prm_.p_ls > 0 && rng_.uniform01() < prm_.p_ls) {
            ls_.run(work_, prm_.ls_passes);
            did_ls = true;
            did_full = prm_.ls_passes <= 0;
        }
        if (work_.profit() > best_profit_) {
            if (prm_.ls_best && !did_full) {
                ls_.run(work_, 0);
                did_ls = true;
            }
            best_profit_ = work_.profit();
            res_.best = work_;
            res_.evals_to_best = evals_;
            res_.time_to_best = elapsed();
        }
        if (prm_.lamarck && did_ls) dec_.adjust(k, work_);
        fit = work_.profit();
        slack = work_.slack();
        h = prm_.dedup ? solution_hash(work_.x()) : 0;

        if (evals_ >= prm_.max_evals) stop_ = true;
        if (prm_.time_limit > 0 && elapsed() >= prm_.time_limit) stop_ = true;
        if (best_profit_ >= prm_.target) stop_ = true;
    }

    void init_population() {
        int r = 0;
        if (prm_.seeding) {
            dec_.greedy_keys(key(keys_, r++));
            const int noisy = static_cast<int>(std::lround(prm_.seed_frac * P_));
            for (int q = 0; q < noisy && r < P_; ++q, ++r) {
                double* k = key(keys_, r);
                dec_.greedy_keys(k);
                for (int j = 0; j < n_; ++j) {
                    const double v = k[j] + prm_.seed_noise * (2 * rng_.uniform01() - 1);
                    k[j] = std::min(std::max(v, 0.0), kMaxKey);
                }
            }
        }
        for (; r < P_; ++r) random_keys(key(keys_, r));
        for (r = 0; r < P_ && !stop_; ++r) evaluate(key(keys_, r), fit_[r], slack_[r], hash_[r]);
        if (stop_) return;
        sort_population();
        log_if(true);
    }

    // Ordena order_ por aptidão (lucro, depois folga) decrescente; desempate pelo índice.
    void sort_population() {
        std::iota(order_.begin(), order_.end(), 0);
        std::sort(order_.begin(), order_.end(), [this](int a, int b) {
            if (fit_[a] != fit_[b]) return fit_[a] > fit_[b];
            if (slack_[a] != slack_[b]) return slack_[a] > slack_[b];
            return a < b;
        });
    }

    void copy_to_next(int dst, int src) {
        std::copy_n(key(keys_, src), n_, key(next_keys_, dst));
        next_fit_[dst] = fit_[src];
        next_slack_[dst] = slack_[src];
        next_hash_[dst] = hash_[src];
    }

    void next_generation() {
        seen_.clear();
        int r = 0;
        for (; r < Pe_; ++r) {  // elite copiada sem reavaliar
            copy_to_next(r, order_[r]);
            if (prm_.dedup) seen_.insert(next_hash_[r]);
        }
        for (int q = 0; q < Pm_ && !stop_; ++q, ++r) {  // mutantes
            random_keys(key(next_keys_, r));
            evaluate(key(next_keys_, r), next_fit_[r], next_slack_[r], next_hash_[r]);
            if (prm_.dedup) seen_.insert(next_hash_[r]);
        }
        for (; r < P_ && !stop_; ++r) {  // filhos: elite × não elite
            const int a = order_[rng_.uniform_int(0, Pe_ - 1)];
            const int b = order_[rng_.uniform_int(Pe_, P_ - 1)];
            const double* ka = key(keys_, a);
            const double* kb = key(keys_, b);
            double* child = key(next_keys_, r);
            for (int j = 0; j < n_; ++j) child[j] = rng_.uniform01() < prm_.rhoe ? ka[j] : kb[j];
            evaluate(child, next_fit_[r], next_slack_[r], next_hash_[r]);
            if (prm_.dedup && !stop_ && seen_.count(next_hash_[r])) {
                random_keys(child);  // duplicata: vira mutante
                evaluate(child, next_fit_[r], next_slack_[r], next_hash_[r]);
            }
            if (prm_.dedup) seen_.insert(next_hash_[r]);
        }
        if (stop_) return;  // geração incompleta: o melhor global já está registrado
        keys_.swap(next_keys_);
        fit_.swap(next_fit_);
        slack_.swap(next_slack_);
        hash_.swap(next_hash_);
    }

    // Mantém a elite e regenera o resto com chaves aleatórias.
    void restart() {
        ++restarts_;
        for (int r = 0; r < Pe_; ++r) copy_to_next(r, order_[r]);
        for (int r = Pe_; r < P_ && !stop_; ++r) {
            random_keys(key(next_keys_, r));
            evaluate(key(next_keys_, r), next_fit_[r], next_slack_[r], next_hash_[r]);
        }
        if (stop_) return;
        keys_.swap(next_keys_);
        fit_.swap(next_fit_);
        slack_.swap(next_slack_);
        hash_.swap(next_hash_);
    }

    void log_if(bool improved) {
        if (!conv_ || !(improved || gen_ % 50 == 0)) return;
        double mean = 0;
        for (int r = 0; r < Pe_; ++r) mean += fit_[order_[r]];
        mean /= Pe_;
        char buf[160];
        std::snprintf(buf, sizeof buf, "%lld,%lld,%.6f,%.10g,%.10g\n", gen_, evals_, elapsed(), best_profit_, mean);
        *conv_ << buf;
    }

    const Instance& inst_;
    const BrkgaParams& prm_;
    Rng& rng_;
    std::ostream* conv_;
    int n_, P_ = 0, Pe_ = 0, Pm_ = 0;
    Decoder dec_;
    LocalSearch ls_;
    Solution work_;
    BrkgaResult res_;
    std::vector<double> keys_, next_keys_, fit_, slack_, next_fit_, next_slack_;
    std::vector<std::uint64_t> hash_, next_hash_;
    std::vector<int> order_;
    std::unordered_set<std::uint64_t> seen_;
    std::chrono::steady_clock::time_point t0_;
    double best_profit_ = -1;
    long long evals_ = 0, gen_ = 0;
    int restarts_ = 0;
    bool stop_ = false;
};

}  // namespace

std::uint64_t solution_hash(const std::vector<std::uint8_t>& x) {
    // Zobrist: XOR de um valor pseudoaleatório fixo por item escolhido.
    // Não consome o gerador da execução.
    std::uint64_t h = 0x84222325cbf29ce4ULL;
    for (size_t j = 0; j < x.size(); ++j)
        if (x[j]) h ^= splitmix64(j + 1);
    return h;
}

BrkgaResult run_brkga(const Instance& inst, const std::vector<double>& e, const BrkgaParams& prm, Rng& rng,
                      std::ostream* conv) {
    Engine eng(inst, e, prm, rng, conv);
    return eng.run();
}

}  // namespace mkp
