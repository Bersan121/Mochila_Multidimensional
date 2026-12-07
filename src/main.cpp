// mkp_brkga: BRKGA para a Mochila Multidimensional (DCC136/UFJF).
// Uma execução por chamada; imprime uma linha CSV no stdout.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "brkga.hpp"
#include "efficiency.hpp"
#include "greedy.hpp"
#include "instance.hpp"
#include "local_search.hpp"
#include "reference.hpp"
#include "version.hpp"

namespace {

const char* kHeader =
    "instancia,m,n,alpha,idx,variant,seed,best,evals_to_best,time_to_best,total_time,total_evals,generations,feasible";

const char* kUsage = R"(uso: mkp_brkga --file ARQ --index K [opções]

Instância
  --file ARQ          arquivo OR-Library (mknap1.txt, mknapcbK.txt)
  --index K           problema no arquivo (0-based)
  --ref CSV           reference.csv para ler o LP (padrão: <pasta de ARQ>/reference.csv)
  --lp V              valor LP (prevalece sobre --ref); para ao atingir floor(LP)
  --no-lp-stop        não para ao atingir floor(LP)

Variante (fixa os padrões; flags explícitas prevalecem)
  --variant V         greedy | greedy_ls | rk_pure | rk_bias | rk_seed | rk_ls | full (padrão: full)

BRKGA
  --seed S            semente do mt19937_64 (padrão 1)
  --P N  --pe F  --pm F  --rhoe F  --beta F
  --pls F             prob. de BL em cada novo indivíduo
  --ls-passes N       passadas da BL probabilística (0 = até ótimo local)
  --ls-best 0|1       BL completa no novo melhor global
  --seeding 0|1       semeadura gulosa
  --seed-frac F       fração de sementes perturbadas (padrão 0.05)
  --seed-noise F      ruído das sementes (padrão 0.05)
  --lamarck 0|1       ajuste lamarckiano das chaves
  --restart R         gerações sem melhora até reiniciar (0 = nunca)
  --dedup 0|1         controle de duplicatas

Parada e saída
  --max-evals N       avaliações (chamadas ao decodificador), padrão 80000
  --time-limit S      limite de tempo em segundos (0 = sem limite)
  --conv-log ARQ      log de convergência (geracao,evals,tempo,melhor,media_elite)
  --header            imprime o cabeçalho CSV antes da linha
  --version | --help
)";

[[noreturn]] void die(const std::string& msg, int code = 2) {
    std::cerr << "mkp_brkga: " << msg << "\n";
    std::exit(code);
}

double to_double(const std::string& opt, const std::string& v) {
    char* end = nullptr;
    const double d = std::strtod(v.c_str(), &end);
    if (v.empty() || *end != '\0' || !std::isfinite(d)) die("valor inválido para " + opt + ": " + v);
    return d;
}

long long to_int(const std::string& opt, const std::string& v) {
    char* end = nullptr;
    const long long d = std::strtoll(v.c_str(), &end, 10);
    if (v.empty() || *end != '\0') die("valor inteiro inválido para " + opt + ": " + v);
    return d;
}

bool to_bool(const std::string& opt, const std::string& v) {
    if (v == "1" || v == "true") return true;
    if (v == "0" || v == "false") return false;
    die("valor 0/1 inválido para " + opt + ": " + v);
}

// Padrões de cada variante (docs/02, seção 13). Os parâmetros numéricos
// (P, pe, pm, rhoe, β, p_ls, R) são os calibrados de docs/05_parametros_finais.md
// (padrões de BrkgaParams); as variantes só desligam componentes.
void apply_variant(const std::string& v, mkp::BrkgaParams& p) {
    p = mkp::BrkgaParams{};
    if (v == "full" || v == "greedy" || v == "greedy_ls") return;
    p.lamarck = false;
    p.restart = 0;
    p.dedup = false;
    if (v == "rk_ls") return;
    p.p_ls = 0;
    p.ls_best = false;
    if (v == "rk_seed") return;
    p.seeding = false;
    if (v == "rk_bias") return;
    p.beta = 0;
    if (v == "rk_pure") return;
    die("variante desconhecida: " + v);
}

std::string dir_of(const std::string& path) {
    const size_t s = path.find_last_of('/');
    return s == std::string::npos ? "." : path.substr(0, s);
}

// Tightness ratio: média sobre os recursos de b_i / Σ_j w_ij, arredondada a
// 2 casas (é o α de Chu & Beasley nos arquivos mknapcb).
double tightness(const mkp::Instance& in) {
    double s = 0;
    for (int i = 0; i < in.m; ++i) {
        double row = 0;
        for (int j = 0; j < in.n; ++j) row += in.weight(i, j);
        s += row > 0 ? in.b[i] / row : 1.0;
    }
    return std::round(100 * s / in.m) / 100;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::string variant = "full";
    for (size_t a = 0; a < args.size(); ++a) {
        if (args[a] == "--help" || args[a] == "-h") {
            std::cout << kUsage;
            return 0;
        }
        if (args[a] == "--version") {
            std::cout << "mkp_brkga " << mkp::version() << "\n";
            return 0;
        }
        if (args[a] == "--variant" && a + 1 < args.size()) variant = args[a + 1];
    }

    mkp::BrkgaParams prm;
    apply_variant(variant, prm);

    std::string file, ref_path, conv_path;
    int index = -1;
    unsigned long long seed = 1;
    double lp = -1;
    bool lp_stop = true, header = false;

    for (size_t a = 0; a < args.size(); ++a) {
        const std::string& opt = args[a];
        auto val = [&]() -> std::string {
            if (a + 1 >= args.size()) die("falta valor para " + opt);
            return args[++a];
        };
        if (opt == "--variant") val();
        else if (opt == "--file") file = val();
        else if (opt == "--index") index = static_cast<int>(to_int(opt, val()));
        else if (opt == "--ref") ref_path = val();
        else if (opt == "--lp") lp = to_double(opt, val());
        else if (opt == "--no-lp-stop") lp_stop = false;
        else if (opt == "--seed") seed = static_cast<unsigned long long>(to_int(opt, val()));
        else if (opt == "--P") prm.P = static_cast<int>(to_int(opt, val()));
        else if (opt == "--pe") prm.pe = to_double(opt, val());
        else if (opt == "--pm") prm.pm = to_double(opt, val());
        else if (opt == "--rhoe") prm.rhoe = to_double(opt, val());
        else if (opt == "--beta") prm.beta = to_double(opt, val());
        else if (opt == "--pls") prm.p_ls = to_double(opt, val());
        else if (opt == "--ls-passes") prm.ls_passes = static_cast<int>(to_int(opt, val()));
        else if (opt == "--ls-best") prm.ls_best = to_bool(opt, val());
        else if (opt == "--seeding") prm.seeding = to_bool(opt, val());
        else if (opt == "--seed-frac") prm.seed_frac = to_double(opt, val());
        else if (opt == "--seed-noise") prm.seed_noise = to_double(opt, val());
        else if (opt == "--lamarck") prm.lamarck = to_bool(opt, val());
        else if (opt == "--restart") prm.restart = static_cast<int>(to_int(opt, val()));
        else if (opt == "--dedup") prm.dedup = to_bool(opt, val());
        else if (opt == "--max-evals") prm.max_evals = to_int(opt, val());
        else if (opt == "--time-limit") prm.time_limit = to_double(opt, val());
        else if (opt == "--conv-log") conv_path = val();
        else if (opt == "--header") header = true;
        else die("opção desconhecida: " + opt + " (veja --help)");
    }
    if (file.empty() || index < 0) die("informe --file e --index (veja --help)");
    if (prm.max_evals <= 0) die("--max-evals deve ser positivo");

    try {
        const mkp::Instance inst = mkp::load_instance(file, index);

        // LP: --lp, senão reference.csv (se existir e tiver a instância).
        if (lp < 0) {
            const std::string rp = ref_path.empty() ? dir_of(file) + "/reference.csv" : ref_path;
            if (std::ifstream(rp).good()) {
                const auto ref = mkp::load_reference(rp);
                const auto it = ref.find(inst.name);
                if (it != ref.end()) lp = it->second.lp;
            } else if (!ref_path.empty()) {
                die("não foi possível abrir " + ref_path);
            }
        }
        if (lp_stop && lp > 0) prm.target = std::floor(lp + 1e-9);

        const auto e = mkp::efficiency(inst);
        mkp::BrkgaResult res(inst);
        if (variant == "greedy" || variant == "greedy_ls") {
            const auto t0 = std::chrono::steady_clock::now();
            res.best = mkp::greedy(inst, e);
            if (variant == "greedy_ls") mkp::LocalSearch(e).run(res.best);
            res.total_time = res.time_to_best =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            res.total_evals = res.evals_to_best = 1;
        } else {
            std::ofstream conv;
            if (!conv_path.empty()) {
                conv.open(conv_path);
                if (!conv) die("não foi possível criar " + conv_path);
                conv << "geracao,evals,tempo,melhor,media_elite\n";
            }
            mkp::Rng rng(seed);
            res = mkp::run_brkga(inst, e, prm, rng, conv_path.empty() ? nullptr : &conv);
        }

        // Verificador independente na melhor solução.
        double check = 0;
        const bool feasible = mkp::verify(inst, res.best.x(), &check) && std::fabs(check - res.best.profit()) < 1e-6;
        if (!feasible) die("BUG: melhor solução reprovada pelo verificador independente em " + inst.name, 3);

        if (header) std::cout << kHeader << "\n";
        const bool det = variant == "greedy" || variant == "greedy_ls";
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s,%d,%d,%.2f,%d,%s,%s,%.10g,%lld,%.6f,%.6f,%lld,%lld,%d\n",
                      inst.name.c_str(), inst.m, inst.n, tightness(inst), inst.index, variant.c_str(),
                      det ? "0" : std::to_string(seed).c_str(), check, res.evals_to_best, res.time_to_best,
                      res.total_time, res.total_evals, res.generations, feasible ? 1 : 0);
        std::cout << buf;
        return 0;
    } catch (const std::exception& ex) {
        die(ex.what(), 1);
    }
}
