#pragma once
// Núcleo do BRKGA (docs/02, seções 6-9) com componentes ligáveis por parâmetro.
#include <cstdint>
#include <iosfwd>
#include <limits>
#include <vector>

#include "decoder.hpp"
#include "local_search.hpp"
#include "rng.hpp"
#include "solution.hpp"

namespace mkp {

// Padrões = parâmetros calibrados da variante full (docs/05_parametros_finais.md).
// As outras variantes partem destes valores e só desligam componentes.
struct BrkgaParams {
    int P = 200;            // tamanho da população
    double pe = 0.20;       // fração elite
    double pm = 0.05;       // fração de mutantes (calibrado: 0,15 -> 0,05)
    double rhoe = 0.70;     // prob. de herdar o gene do pai elite
    double beta = 1.0;      // viés de eficiência (0 = D1)
    bool seeding = true;    // semeadura gulosa
    double seed_frac = 0.05;   // fração de sementes gulosas perturbadas
    double seed_noise = 0.05;  // ruído uniforme ±seed_noise nas sementes
    double p_ls = 0.10;     // prob. de BL em cada novo indivíduo
    int ls_passes = 0;      // limite de passadas da BL probabilística (0 = sem limite)
    bool ls_best = true;    // BL completa no novo melhor global
    bool lamarck = true;    // ajuste lamarckiano das chaves após BL
    int restart = 200;      // gerações sem melhora até reiniciar (0 = nunca)
    bool dedup = true;      // troca filhos duplicados por mutantes

    long long max_evals = 80000;   // avaliações = chamadas ao decodificador (orçamento do teste final)
    double time_limit = 0;         // segundos (0 = sem limite)
    double target = std::numeric_limits<double>::infinity();  // para ao atingir (ex.: floor(LP))
};

struct BrkgaResult {
    Solution best;
    long long evals_to_best = 0;
    double time_to_best = 0;
    double total_time = 0;
    long long total_evals = 0;
    long long generations = 0;
    int restarts = 0;
    explicit BrkgaResult(const Instance& inst) : best(inst) {}
};

// Executa o BRKGA. conv (opcional) recebe linhas "geracao,evals,tempo,melhor,media_elite"
// quando o melhor muda e a cada 50 gerações.
BrkgaResult run_brkga(const Instance& inst, const std::vector<double>& e, const BrkgaParams& prm, Rng& rng,
                      std::ostream* conv = nullptr);

// Hash de 64 bits de um vetor de seleção (controle de duplicatas).
std::uint64_t solution_hash(const std::vector<std::uint8_t>& x);

}  // namespace mkp
