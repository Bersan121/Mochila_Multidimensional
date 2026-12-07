#include <cstring>

#include "test_framework.hpp"
#include "version.hpp"

TEST(versao_definida) { CHECK(std::strlen(mkp::version()) > 0); }

int main() { return mkptest::run_all(); }
