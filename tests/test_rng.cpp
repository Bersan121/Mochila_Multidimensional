#include <cstdint>
#include <vector>

#include "rng.hpp"
#include "test_framework.hpp"

TEST(rng_mt19937_64_padrao) {
    // Valor exigido pelo padrão C++ (10000º número com a semente padrão 5489).
    mkp::Rng r(5489);
    std::uint64_t v = 0;
    for (int k = 0; k < 10000; ++k) v = r.next();
    CHECK(v == 9981545732273789042ULL);
}

TEST(rng_mesma_semente_mesma_sequencia) {
    mkp::Rng a(12345), b(12345), c(54321);
    bool differs = false;
    for (int k = 0; k < 1000; ++k) {
        const double ua = a.uniform01(), ub = b.uniform01();
        CHECK(ua == ub);
        CHECK(a.uniform_int(-7, 13) == b.uniform_int(-7, 13));
        if (ua != c.uniform01()) differs = true;
    }
    CHECK(differs);
}

TEST(rng_intervalos) {
    mkp::Rng r(7);
    std::vector<int> hits(7, 0);
    for (int k = 0; k < 70000; ++k) {
        const double u = r.uniform01();
        CHECK(u >= 0.0 && u < 1.0);
        const auto v = r.uniform_int(-3, 3);
        CHECK(v >= -3 && v <= 3);
        if (v >= -3 && v <= 3) ++hits[static_cast<size_t>(v + 3)];
    }
    for (int h : hits) CHECK(h > 9000 && h < 11000);  // ~10000 cada
    CHECK(r.uniform_int(5, 5) == 5);
}
