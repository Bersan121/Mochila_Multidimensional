#include "instance.hpp"

#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace mkp {
namespace {

// Leitor por tokens: ignora espaços e quebras de linha arbitrárias.
class TokenReader {
public:
    explicit TokenReader(const std::string& path) : path_(path) {
        std::ifstream in(path, std::ios::binary);
        if (!in) throw std::runtime_error("não foi possível abrir " + path);
        std::ostringstream ss;
        ss << in.rdbuf();
        buf_ = ss.str();
    }

    double next_double() {
        skip_space();
        if (pos_ >= buf_.size()) fail("fim de arquivo inesperado");
        const char* start = buf_.c_str() + pos_;
        char* end = nullptr;
        errno = 0;
        const double v = std::strtod(start, &end);
        if (end == start || errno == ERANGE || !std::isfinite(v)) fail("número inválido");
        pos_ += static_cast<size_t>(end - start);
        if (pos_ < buf_.size() && !is_space(buf_[pos_])) fail("token inválido");
        return v;
    }

    int next_int() {
        const double v = next_double();
        if (v != std::floor(v) || v < 0 || v > 1e9) fail("esperava inteiro não negativo");
        return static_cast<int>(v);
    }

    void skip(size_t count) {
        for (size_t t = 0; t < count; ++t) next_double();
    }

    [[noreturn]] void fail(const std::string& msg) const {
        throw std::runtime_error(path_ + ": " + msg + " (byte " + std::to_string(pos_) + ")");
    }

private:
    static bool is_space(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t' || c == '\f' || c == '\v'; }
    void skip_space() {
        while (pos_ < buf_.size() && is_space(buf_[pos_])) ++pos_;
    }

    std::string path_;
    std::string buf_;
    size_t pos_ = 0;
};

std::string base_name(const std::string& path) {
    const size_t slash = path.find_last_of("/\\");
    std::string base = slash == std::string::npos ? path : path.substr(slash + 1);
    const size_t dot = base.rfind('.');
    if (dot != std::string::npos) base = base.substr(0, dot);
    return base;
}

void validate(const Instance& in) {
    auto bad = [&](const std::string& msg) { throw std::runtime_error(in.name + ": " + msg); };
    if (in.n <= 0 || in.m <= 0) bad("n e m devem ser positivos");
    const size_t n = static_cast<size_t>(in.n), m = static_cast<size_t>(in.m);
    if (in.p.size() != n || in.b.size() != m || in.w.size() != n * m || in.wT.size() != n * m)
        bad("tamanhos inconsistentes");
    for (double v : in.p)
        if (!(v >= 0) || !std::isfinite(v)) bad("lucro negativo ou inválido");
    for (double v : in.w)
        if (!(v >= 0) || !std::isfinite(v)) bad("consumo negativo ou inválido");
    for (double v : in.b)
        if (!(v >= 0) || !std::isfinite(v)) bad("capacidade negativa ou inválida");
}

void build_transpose(Instance& in) {
    in.wT.assign(in.w.size(), 0.0);
    for (int i = 0; i < in.m; ++i)
        for (int j = 0; j < in.n; ++j) in.wT[static_cast<size_t>(j) * in.m + i] = in.weight(i, j);
}

}  // namespace

int count_problems(const std::string& path) {
    TokenReader tr(path);
    return tr.next_int();
}

Instance load_instance(const std::string& path, int k) {
    TokenReader tr(path);
    const int K = tr.next_int();
    if (k < 0 || k >= K)
        throw std::runtime_error(path + ": problema " + std::to_string(k) + " fora de 0.." + std::to_string(K - 1));

    for (int q = 0; q < K; ++q) {
        const int n = tr.next_int();
        const int m = tr.next_int();
        const double opt = tr.next_double();
        if (n <= 0 || m <= 0) tr.fail("n e m devem ser positivos");
        const size_t sz = static_cast<size_t>(n) + static_cast<size_t>(n) * m + m;
        if (q < k) {
            tr.skip(sz);
            continue;
        }
        Instance in;
        in.file = base_name(path);
        in.index = k;
        in.n = n;
        in.m = m;
        in.reported_opt = opt;
        in.p.resize(n);
        for (auto& v : in.p) v = tr.next_double();
        in.w.resize(static_cast<size_t>(n) * m);
        for (auto& v : in.w) v = tr.next_double();
        in.b.resize(m);
        for (auto& v : in.b) v = tr.next_double();

        char idx[16];
        std::snprintf(idx, sizeof idx, "%02d", k);
        if (in.file.rfind("mknapcb", 0) == 0)
            in.name = std::to_string(m) + "." + std::to_string(n) + "-" + idx;
        else
            in.name = in.file + "-" + std::to_string(k);
        build_transpose(in);
        validate(in);
        return in;
    }
    tr.fail("problema não encontrado");
}

Instance make_instance(std::string name, std::vector<double> p,
                       const std::vector<std::vector<double>>& w_rows, std::vector<double> b) {
    Instance in;
    in.name = std::move(name);
    in.file = in.name;
    in.n = static_cast<int>(p.size());
    in.m = static_cast<int>(b.size());
    in.p = std::move(p);
    in.b = std::move(b);
    if (w_rows.size() != static_cast<size_t>(in.m)) throw std::runtime_error(in.name + ": número de linhas de w != m");
    for (const auto& row : w_rows) {
        if (row.size() != static_cast<size_t>(in.n)) throw std::runtime_error(in.name + ": linha de w com tamanho != n");
        in.w.insert(in.w.end(), row.begin(), row.end());
    }
    build_transpose(in);
    validate(in);
    return in;
}

}  // namespace mkp
