#include <cstdio>
#include <stdexcept>
#include <string>

#include "instance.hpp"
#include "test_framework.hpp"
#include "test_helpers.hpp"

using mkptest::data_path;

TEST(leitura_mknapcb1_problema0) {
    const auto in = mkp::load_instance(data_path("mknapcb1.txt"), 0);
    CHECK(in.n == 100);
    CHECK(in.m == 5);
    CHECK(in.name == "5.100-00");
    CHECK(in.file == "mknapcb1");
    CHECK(in.reported_opt == 0);
    for (int i = 0; i < in.m; ++i)
        for (int j = 0; j < in.n; ++j) CHECK(in.item(j)[i] == in.weight(i, j));
}

TEST(leitura_mapeamento_dos_9_arquivos) {
    const int ms[9] = {5, 5, 5, 10, 10, 10, 30, 30, 30};
    const int ns[9] = {100, 250, 500, 100, 250, 500, 100, 250, 500};
    for (int f = 0; f < 9; ++f) {
        const std::string path = data_path("mknapcb" + std::to_string(f + 1) + ".txt");
        CHECK(mkp::count_problems(path) == 30);
        for (int k : {0, 17, 29}) {
            const auto in = mkp::load_instance(path, k);
            CHECK(in.m == ms[f] && in.n == ns[f]);
            char idx[8];
            std::snprintf(idx, sizeof idx, "%02d", k);
            CHECK(in.name == std::to_string(ms[f]) + "." + std::to_string(ns[f]) + "-" + idx);
        }
    }
}

TEST(leitura_mknap1_fracionario) {
    const std::string path = data_path("mknap1.txt");
    CHECK(mkp::count_problems(path) == 7);
    const int ns[7] = {6, 10, 15, 20, 28, 39, 50};
    for (int k = 0; k < 7; ++k) {
        const auto in = mkp::load_instance(path, k);
        CHECK(in.n == ns[k]);
        CHECK(in.name == "mknap1-" + std::to_string(k));
        CHECK(in.reported_opt > 0);
    }
    const auto in1 = mkp::load_instance(path, 1);
    CHECK_NEAR(in1.reported_opt, 8706.1, 1e-9);
    CHECK_NEAR(in1.p[0], 600.1, 1e-9);
}

TEST(leitura_erros) {
    bool thrown = false;
    try { mkp::load_instance(data_path("mknap1.txt"), 7); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
    thrown = false;
    try { mkp::load_instance(data_path("nao_existe.txt"), 0); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
    thrown = false;
    try { mkp::make_instance("neg", {1, 2}, {{1, -1}}, {3}); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
    thrown = false;
    try { mkp::make_instance("tam", {1, 2}, {{1}}, {3}); } catch (const std::runtime_error&) { thrown = true; }
    CHECK(thrown);
}

#include "reference.hpp"

TEST(leitura_reference_csv) {
    const auto ref = mkp::load_reference(data_path("reference.csv"));
    CHECK(ref.size() == 270);
    const auto it = ref.find("5.100-00");
    CHECK(it != ref.end());
    if (it != ref.end()) {
        CHECK(it->second.bks_cb == 24381);
        CHECK_NEAR(it->second.lp, 24585.902722, 1e-6);
    }
    for (const auto& kv : ref) CHECK(kv.second.bks_cb <= kv.second.lp);
}
