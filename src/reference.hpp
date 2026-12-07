#pragma once
// Leitura de data/reference.csv (BKS e LP de Chu & Beasley).
#include <map>
#include <string>

namespace mkp {

struct Reference {
    double bks_cb = 0;
    double lp = 0;
};

// Mapa instancia -> (bks_cb, lp). Lança std::runtime_error se o arquivo faltar
// ou estiver mal formado.
std::map<std::string, Reference> load_reference(const std::string& path);

}  // namespace mkp
