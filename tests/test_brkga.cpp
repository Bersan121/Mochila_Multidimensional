#include <cmath>
#include <sstream>
#include <vector>

#include "brkga.hpp"
#include "decoder.hpp"
#include "efficiency.hpp"
#include "greedy.hpp"
#include "local_search.hpp"
#include "test_framework.hpp"
#include "test_helpers.hpp"

using mkptest::data_path;

namespace {

std::vector<mkp::Instance> sample_instances(mkp::Rng& rng) {
    std::vector<mkp::Instance> v;
    for (int t = 0; t < 20; ++t)
        v.push_back(mkptest::random_instance(rng, static_cast<int>(rng.uniform_int(1, 80)),
                                             static_cast<int>(rng.uniform_int(1, 10)), "dec-" + std::to_string(t)));
    v.push_back(mkptest::example5());
    v.push_back(mkp::load_instance(data_path("mknap1.txt"), 1));  // fracionária
    v.push_back(mkp::load_instance(data_path("mknapcb1.txt"), 5));
    v.push_back(mkp::load_instance(data_path("mknapcb9.txt"), 0));
    return v;
}

// Parâmetros da variante full (padrões de BrkgaParams).
mkp::BrkgaParams full_params(long long evals) {
    mkp::BrkgaParams p;
    p.max_evals = evals;
    return p;
}

bool same_result(const mkp::BrkgaResult& a, const mkp::BrkgaResult& b) {
    return a.best.profit() == b.best.profit() && a.best.x() == b.best.x() && a.evals_to_best == b.evals_to_best &&
           a.total_evals == b.total_evals && a.generations == b.generations && a.restarts == b.restarts;
}

}  // namespace

TEST(decodificador_viavel_e_maximal) {
    mkp::Rng rng(31);
    int bad = 0, total = 0;
    for (const auto& in : sample_instances(rng)) {
        const auto e = mkp::efficiency(in);
        for (double beta : {0.0, 0.5, 1.0, 2.0}) {
            mkp::Decoder dec(in, e, beta);
            mkp::Solution s(in);
            std::vector<double> k(static_cast<size_t>(in.n));
            for (int rep = 0; rep < 20; ++rep) {
                for (auto& v : k) v = rng.uniform01();
                dec.decode(k.data(), s);
                if (!s.is_feasible_from_scratch() || !s.is_maximal()) ++bad;
                ++total;
            }
        }
    }
    CHECK(total > 0);
    CHECK(bad == 0);
}

TEST(semeadura_reproduz_guloso) {
    mkp::Rng rng(32);
    for (const auto& in : sample_instances(rng)) {
        const auto e = mkp::efficiency(in);
        const auto g = mkp::greedy(in, e);
        for (double beta : {0.0, 1.0, 2.0}) {
            mkp::Decoder dec(in, e, beta);
            std::vector<double> k(static_cast<size_t>(in.n));
            dec.greedy_keys(k.data());
            for (double v : k) CHECK(v >= 0 && v < 1);
            mkp::Solution s(in);
            dec.decode(k.data(), s);
            CHECK(s.x() == g.x());
        }
    }
}

TEST(ajuste_lamarckiano_preserva_solucao) {
    mkp::Rng rng(33);
    int bad = 0, changed = 0;
    for (const auto& in : sample_instances(rng)) {
        const auto e = mkp::efficiency(in);
        const mkp::LocalSearch ls(e);
        for (double beta : {0.0, 0.5, 1.0, 2.0}) {
            mkp::Decoder dec(in, e, beta);
            mkp::Solution s(in), back(in);
            std::vector<double> k(static_cast<size_t>(in.n));
            for (int rep = 0; rep < 10; ++rep) {
                for (auto& v : k) v = rng.uniform01();
                dec.decode(k.data(), s);
                const auto before = s.x();
                ls.run(s);
                if (s.x() != before) ++changed;
                // Pré-condição do ajuste: x' viável e maximal (a BL termina com ADD).
                CHECK(s.is_feasible_from_scratch());
                CHECK(s.is_maximal());
                dec.adjust(k.data(), s);
                for (double v : k) CHECK(v >= 0 && v < 1);
                dec.decode(k.data(), back);
                if (back.x() != s.x()) ++bad;
            }
        }
    }
    CHECK(changed > 0);  // o teste exercita casos em que a BL mudou a solução
    CHECK(bad == 0);
}

TEST(hash_de_solucao) {
    std::vector<std::uint8_t> a{1, 0, 1, 0}, b{1, 0, 1, 0}, c{0, 1, 1, 0};
    CHECK(mkp::solution_hash(a) == mkp::solution_hash(b));
    CHECK(mkp::solution_hash(a) != mkp::solution_hash(c));
}

TEST(mesma_semente_mesmo_resultado) {
    const auto in = mkp::load_instance(data_path("mknapcb7.txt"), 0);
    const auto e = mkp::efficiency(in);
    for (const bool full : {true, false}) {
        auto p = full_params(8000);
        if (!full) {  // rk_pure
            p.beta = 0; p.seeding = false; p.p_ls = 0; p.ls_best = false;
            p.lamarck = false; p.restart = 0; p.dedup = false;
        }
        p.restart = full ? 5 : 0;  // força reinícios no full
        mkp::Rng r1(7), r2(7);
        std::ostringstream c1, c2;
        const auto a = mkp::run_brkga(in, e, p, r1, &c1);
        const auto b = mkp::run_brkga(in, e, p, r2, &c2);
        CHECK(same_result(a, b));
        CHECK(a.total_evals == 8000);
        CHECK(a.best.is_feasible_from_scratch());
        if (full) CHECK(a.restarts > 0);
        // Log de convergência idêntico fora a coluna de tempo.
        auto strip = [](const std::string& s) {
            std::istringstream in(s);
            std::string line, out;
            while (std::getline(in, line)) {
                const size_t c1p = line.find(','), c2p = line.find(',', c1p + 1), c3p = line.find(',', c2p + 1);
                out += line.substr(0, c2p) + line.substr(c3p) + "\n";
            }
            return out;
        };
        CHECK(!c1.str().empty());
        CHECK(strip(c1.str()) == strip(c2.str()));
    }
}

TEST(sementes_diferentes_resultados_diferentes) {
    const auto in = mkp::load_instance(data_path("mknapcb8.txt"), 0);
    const auto e = mkp::efficiency(in);
    auto p = full_params(4000);
    int distinct = 0;
    mkp::Rng r0(1);
    const auto base = mkp::run_brkga(in, e, p, r0);
    for (unsigned s = 2; s <= 5; ++s) {
        mkp::Rng r(s);
        const auto res = mkp::run_brkga(in, e, p, r);
        if (!same_result(base, res)) ++distinct;
    }
    CHECK(distinct >= 3);
}

TEST(parada_por_alvo_e_orcamento) {
    const auto in = mkptest::example5();
    const auto e = mkp::efficiency(in);
    auto p = full_params(100000);
    p.P = 10;
    p.target = 18;  // ótimo do exemplo
    mkp::Rng r(3);
    const auto res = mkp::run_brkga(in, e, p, r);
    CHECK(res.best.profit() == 18);
    CHECK(res.total_evals < 100000);
    // Orçamento menor que a população: para no meio da inicialização.
    p.target = 1e300;
    p.max_evals = 3;
    mkp::Rng r2(3);
    CHECK(mkp::run_brkga(in, e, p, r2).total_evals == 3);
}

TEST(full_atinge_otimo_mknap1_10_sementes) {
    int misses = 0;
    for (int k = 0; k < 7; ++k) {
        const auto in = mkp::load_instance(data_path("mknap1.txt"), k);
        const auto e = mkp::efficiency(in);
        auto p = full_params(80000);  // mesmo orçamento do teste final
        p.target = in.reported_opt - 1e-6;  // para cedo ao achar o ótimo
        for (unsigned s = 1; s <= 10; ++s) {
            mkp::Rng r(s);
            const auto res = mkp::run_brkga(in, e, p, r);
            CHECK(res.best.is_feasible_from_scratch());
            if (std::fabs(res.best.profit() - in.reported_opt) > 1e-6) {
                ++misses;
                std::cerr << "  " << in.name << " semente " << s << ": " << res.best.profit() << " != "
                          << in.reported_opt << "\n";
            }
        }
    }
    CHECK(misses == 0);
}
