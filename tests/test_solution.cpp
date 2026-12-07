#include <algorithm>
#include <numeric>
#include <vector>

#include "efficiency.hpp"
#include "greedy.hpp"
#include "local_search.hpp"
#include "solution.hpp"
#include "test_framework.hpp"
#include "test_helpers.hpp"

using mkptest::data_path;

TEST(exemplo_5_itens) {
    const auto in = mkptest::example5();
    int mism = 0;
    CHECK(mkptest::enumerate_optimum(in, &mism) == 18);
    CHECK(mism == 0);

    const auto e = mkp::efficiency(in);
    // Ordem por eficiência: A (11,1), E (10,1), B (8,9), C (8,6), D (8,4).
    CHECK((mkp::order_by_efficiency_desc(e) == std::vector<int>{0, 4, 1, 2, 3}));
    CHECK_NEAR(e[0], 10.0 / (4.0 / 7 + 2.0 / 6), 1e-12);

    auto g = mkp::greedy(in, e);
    CHECK(g.profit() == 16);
    CHECK(g.has(0) && g.has(4) && g.size() == 2);
    CHECK(g.is_feasible_from_scratch() && g.is_maximal());

    // A BL alcança o ótimo: troca E por B (17) e depois B por C (18).
    auto l = g;
    const auto st = mkp::LocalSearch(e).run(l);
    CHECK(l.profit() == 18);
    CHECK(st.swaps == 2);
    CHECK(l.is_feasible_from_scratch() && l.is_maximal());
}

TEST(verificador_detecta_inviavel) {
    const auto in = mkptest::example5();
    mkp::Solution s(in);
    for (int j : {0, 1, 3}) s.add(j);  // {A, B, D}: estoura a RAM
    CHECK(!s.is_feasible_from_scratch());
    CHECK(!mkp::verify(in, s.x()));
    s.remove(3);
    CHECK(s.is_feasible_from_scratch());
    CHECK(s.profit() == 17);
    CHECK(!mkp::verify(in, std::vector<std::uint8_t>(3, 0)));  // tamanho errado
}

TEST(enumeracao_instancias_aleatorias) {
    mkp::Rng rng(2026);
    int mism = 0;
    for (int t = 0; t < 60; ++t) {
        const int n = static_cast<int>(rng.uniform_int(1, 15));
        const int m = static_cast<int>(rng.uniform_int(1, 5));
        const auto in = mkptest::random_instance(rng, n, m, "aleat-" + std::to_string(t));
        const double opt = mkptest::enumerate_optimum(in, &mism);
        const auto e = mkp::efficiency(in);
        auto g = mkp::greedy(in, e);
        auto l = g;
        mkp::LocalSearch(e).run(l);
        CHECK(g.is_feasible_from_scratch() && l.is_feasible_from_scratch());
        CHECK(g.profit() <= opt && l.profit() <= opt);
        CHECK(l.profit() >= g.profit());
    }
    CHECK(mism == 0);
}

TEST(mknap1_otimos_por_enumeracao) {
    // n <= 20: a enumeração exaustiva tem de reproduzir o ótimo informado no arquivo.
    for (int k = 0; k < 7; ++k) {
        const auto in = mkp::load_instance(data_path("mknap1.txt"), k);
        if (in.n <= 20) {
            int mism = 0;
            CHECK_NEAR(mkptest::enumerate_optimum(in, &mism), in.reported_opt, 1e-6);
            CHECK(mism == 0);
        }
        const auto e = mkp::efficiency(in);
        auto l = mkp::greedy(in, e);
        mkp::LocalSearch(e).run(l);
        CHECK(l.is_feasible_from_scratch());
        CHECK(l.profit() <= in.reported_opt + 1e-6);
    }
}

TEST(guloso_e_bl_viaveis_em_270_mais_7) {
    int total = 0, bad = 0;
    auto check_file = [&](const std::string& file) {
        const std::string path = data_path(file);
        const int K = mkp::count_problems(path);
        for (int k = 0; k < K; ++k) {
            const auto in = mkp::load_instance(path, k);
            const auto e = mkp::efficiency(in);
            auto g = mkp::greedy(in, e);
            auto l = g;
            mkp::LocalSearch(e).run(l);
            const bool ok = g.is_feasible_from_scratch() && l.is_feasible_from_scratch() && g.is_maximal() &&
                            l.is_maximal() && l.profit() >= g.profit();
            if (!ok) ++bad;
            ++total;
        }
    };
    check_file("mknap1.txt");
    for (int f = 1; f <= 9; ++f) check_file("mknapcb" + std::to_string(f) + ".txt");
    CHECK(total == 277);
    CHECK(bad == 0);
}

TEST(bl_nunca_piora_nem_inviabiliza) {
    // Parte de soluções aleatórias (não maximais) e de passadas limitadas.
    mkp::Rng rng(99);
    std::vector<mkp::Instance> insts;
    for (int t = 0; t < 40; ++t)
        insts.push_back(mkptest::random_instance(rng, static_cast<int>(rng.uniform_int(5, 60)),
                                                 static_cast<int>(rng.uniform_int(1, 10)), "bl-" + std::to_string(t)));
    insts.push_back(mkp::load_instance(data_path("mknapcb4.txt"), 3));
    insts.push_back(mkp::load_instance(data_path("mknapcb9.txt"), 25));

    for (const auto& in : insts) {
        const auto e = mkp::efficiency(in);
        const mkp::LocalSearch ls(e);
        for (int rep = 0; rep < 5; ++rep) {
            // Inserção em ordem aleatória, parando cedo: solução viável qualquer.
            std::vector<int> ord(static_cast<size_t>(in.n));
            std::iota(ord.begin(), ord.end(), 0);
            for (int a = in.n - 1; a > 0; --a) std::swap(ord[a], ord[static_cast<size_t>(rng.uniform_int(0, a))]);
            mkp::Solution s(in);
            const int stop = static_cast<int>(rng.uniform_int(0, in.n));
            for (int q = 0; q < stop; ++q)
                if (s.fits(ord[q])) s.add(ord[q]);
            CHECK(s.is_feasible_from_scratch());

            for (int passes : {1, 0}) {
                auto t = s;
                const double before = t.profit();
                mkp::LocalSearch(e).run(t, passes);
                CHECK(t.profit() >= before);
                CHECK(t.is_feasible_from_scratch());
                CHECK(t.is_maximal());  // a BL termina sempre com ADD
            }
            auto again = s;
            ls.run(again);
            const double p1 = again.profit();
            ls.run(again);  // ótimo local: segunda chamada não muda nada
            CHECK(again.profit() == p1);
        }
    }
}
