#pragma once
// Framework mínimo de testes: registra funções e conta falhas.
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace mkptest {

struct Case {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

inline int run_all() {
    int failed_cases = 0;
    for (const auto& c : registry()) {
        const int before = failures();
        c.fn();
        const bool ok = failures() == before;
        if (!ok) ++failed_cases;
        std::cout << (ok ? "[ok]   " : "[FAIL] ") << c.name << "\n";
    }
    std::cout << registry().size() - failed_cases << "/" << registry().size() << " testes passaram\n";
    return failed_cases == 0 ? 0 : 1;
}

}  // namespace mkptest

#define MKP_CONCAT_(a, b) a##b
#define MKP_CONCAT(a, b) MKP_CONCAT_(a, b)
#define TEST(name)                                                              \
    static void name();                                                         \
    static ::mkptest::Registrar MKP_CONCAT(reg_, name)(#name, name);            \
    static void name()

#define CHECK(cond)                                                             \
    do {                                                                        \
        if (!(cond)) {                                                          \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond ") falhou\n"; \
            ++::mkptest::failures();                                            \
        }                                                                       \
    } while (0)

#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) <= (tol))
