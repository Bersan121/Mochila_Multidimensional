#pragma once
// Decodificadores de chaves aleatórias para o MKP.
//   D1 (β = 0): ordem por k_j decrescente.
//   D2 (β > 0): ordem por score_j = k_j · ê_j^β, com ê_j = e_j / max(e).
// Os itens entram na ordem quando cabem: a solução é sempre viável e maximal.
#include <vector>

#include "solution.hpp"

namespace mkp {

class Decoder {
public:
    // e: eficiência dos itens (efficiency.hpp). β ≥ 0.
    Decoder(const Instance& inst, const std::vector<double>& e, double beta);

    const Instance& instance() const { return *inst_; }
    double beta() const { return beta_; }
    const std::vector<double>& bias() const { return bias_; }  // ê_j^β

    // Decodifica as n chaves em out (que é zerada antes). Não aloca memória.
    void decode(const double* keys, Solution& out);

    // Ajuste lamarckiano (Seção 4.4 do relatório): reescreve as chaves para que
    // decodificá-las reproduza x'. Pré-condição: x' viável e maximal.
    void adjust(double* keys, const Solution& target);

    // Chaves que reproduzem o guloso por eficiência (semeadura, Seção 4.6 do relatório).
    void greedy_keys(double* keys) const;

private:
    void sort_by_score(const double* keys);

    const Instance* inst_;
    double beta_;
    std::vector<double> bias_;       // ê_j^β, pré-calculado
    std::vector<int> greedy_rank_;   // posição de j na ordem gulosa
    std::vector<int> idx_;           // buffer: índices ordenados
    std::vector<double> score_;      // buffer: scores
};

// Maior double abaixo de 1: as chaves vivem em [0, 1).
constexpr double kMaxKey = 1.0 - 0x1.0p-53;

}  // namespace mkp
