#pragma once
// Wrapper do Mersenne Twister (std::mt19937_64) com conversões determinísticas.
// Não usa as distribuições da biblioteca padrão: a saída delas depende da
// implementação; estas conversões dão a mesma sequência em qualquer compilador.
#include <cstdint>
#include <random>
#include <stdexcept>

namespace mkp {

class Rng {
public:
    explicit Rng(std::uint64_t seed) : gen_(seed) {}

    // Inteiro de 64 bits bruto.
    std::uint64_t next() { return gen_(); }

    // Real uniforme em [0, 1), com 53 bits de mantissa.
    double uniform01() { return static_cast<double>(gen_() >> 11) * 0x1.0p-53; }

    // Inteiro uniforme em [a, b] (inclusive), por rejeição: sem viés.
    std::int64_t uniform_int(std::int64_t a, std::int64_t b) {
        if (a > b) throw std::invalid_argument("uniform_int: a > b");
        const std::uint64_t range = static_cast<std::uint64_t>(b) - static_cast<std::uint64_t>(a);
        if (range == UINT64_MAX) return static_cast<std::int64_t>(gen_());
        const std::uint64_t span = range + 1;
        // Maior múltiplo de span que cabe em 2^64; valores acima são rejeitados.
        const std::uint64_t limit = UINT64_MAX - (UINT64_MAX % span + 1) % span;
        std::uint64_t r;
        do {
            r = gen_();
        } while (r > limit);
        return a + static_cast<std::int64_t>(r % span);
    }

private:
    std::mt19937_64 gen_;
};

}  // namespace mkp
