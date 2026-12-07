// mkp_baseline: gap LP do guloso e do guloso + BL nas 270 instâncias de Chu & Beasley.
// Toda solução é conferida pelo verificador independente antes de entrar na tabela.
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#include "efficiency.hpp"
#include "greedy.hpp"
#include "instance.hpp"
#include "local_search.hpp"
#include "reference.hpp"

namespace {

void usage() {
    std::cerr << "uso: mkp_baseline [--data DIR] [--csv SAIDA.csv] [--ls-passes N]\n"
                 "  --data DIR      pasta com mknapcb1-9.txt e reference.csv (padrão: data)\n"
                 "  --csv SAIDA     grava o resultado por instância em CSV\n"
                 "  --ls-passes N   limite de passadas da BL (padrão 0 = sem limite)\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "data", csv_path;
    int ls_passes = 0;
    for (int a = 1; a < argc; ++a) {
        auto need = [&](const char* opt) -> const char* {
            if (a + 1 >= argc) {
                std::cerr << "falta valor para " << opt << "\n";
                std::exit(2);
            }
            return argv[++a];
        };
        if (!std::strcmp(argv[a], "--data")) data = need("--data");
        else if (!std::strcmp(argv[a], "--csv")) csv_path = need("--csv");
        else if (!std::strcmp(argv[a], "--ls-passes")) ls_passes = std::atoi(need("--ls-passes"));
        else {
            usage();
            return std::strcmp(argv[a], "--help") == 0 ? 0 : 2;
        }
    }

    try {
        const auto ref = mkp::load_reference(data + "/reference.csv");
        std::ofstream csv;
        if (!csv_path.empty()) {
            csv.open(csv_path);
            if (!csv) throw std::runtime_error("não foi possível criar " + csv_path);
            csv << "instancia,m,n,alpha,idx,greedy,greedy_ls,gap_lp_greedy,gap_lp_greedy_ls,feasible\n";
        }

        std::printf("%-9s %4s %4s %14s %14s %10s\n", "arquivo", "m", "n", "gapLP greedy", "gapLP grd+BL", "tempo(s)");
        double tot_g = 0, tot_l = 0;
        int count = 0, failures = 0;
        for (int f = 1; f <= 9; ++f) {
            const std::string path = data + "/mknapcb" + std::to_string(f) + ".txt";
            const int K = mkp::count_problems(path);
            double sum_g = 0, sum_l = 0;
            int m = 0, n = 0;
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < K; ++k) {
                const auto inst = mkp::load_instance(path, k);
                m = inst.m;
                n = inst.n;
                const auto it = ref.find(inst.name);
                if (it == ref.end()) throw std::runtime_error(inst.name + " ausente em reference.csv");
                const double lp = it->second.lp;

                const auto e = mkp::efficiency(inst);
                auto g = mkp::greedy(inst, e);
                auto l = g;
                mkp::LocalSearch(e).run(l, ls_passes);

                const bool ok = g.is_feasible_from_scratch() && l.is_feasible_from_scratch();
                if (!ok) {
                    ++failures;
                    std::cerr << "ERRO: solução inviável em " << inst.name << "\n";
                }
                const double gg = 100 * (lp - g.profit()) / lp, gl = 100 * (lp - l.profit()) / lp;
                sum_g += gg;
                sum_l += gl;
                if (csv) {
                    const double alpha = k < 10 ? 0.25 : (k < 20 ? 0.50 : 0.75);
                    char buf[256];
                    std::snprintf(buf, sizeof buf, "%s,%d,%d,%.2f,%d,%.0f,%.0f,%.6f,%.6f,%d\n", inst.name.c_str(), m, n,
                                  alpha, k, g.profit(), l.profit(), gg, gl, ok ? 1 : 0);
                    csv << buf;
                }
            }
            const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            std::printf("mknapcb%d  %4d %4d %14.3f %14.3f %10.3f\n", f, m, n, sum_g / K, sum_l / K, secs);
            tot_g += sum_g;
            tot_l += sum_l;
            count += K;
        }
        std::printf("%-19s %14.3f %14.3f\n", "geral", tot_g / count, tot_l / count);
        std::printf("%d instâncias, %d soluções inviáveis\n", count, failures);
        return failures == 0 ? 0 : 1;
    } catch (const std::exception& ex) {
        std::cerr << "ERRO: " << ex.what() << "\n";
        return 1;
    }
}
