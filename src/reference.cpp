#include "reference.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace mkp {
namespace {
void chomp(std::string& s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
}
}  // namespace

std::map<std::string, Reference> load_reference(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("não foi possível abrir " + path + " (rode scripts/parse_mkcbres.py)");
    std::string line;
    if (!std::getline(in, line)) throw std::runtime_error(path + ": arquivo vazio");
    chomp(line);

    std::vector<std::string> header;
    {
        std::stringstream ss(line);
        std::string col;
        while (std::getline(ss, col, ',')) header.push_back(col);
    }
    int c_name = -1, c_bks = -1, c_lp = -1;
    for (int c = 0; c < static_cast<int>(header.size()); ++c) {
        if (header[c] == "instancia") c_name = c;
        if (header[c] == "bks_cb") c_bks = c;
        if (header[c] == "lp") c_lp = c;
    }
    if (c_name < 0 || c_bks < 0 || c_lp < 0) throw std::runtime_error(path + ": cabeçalho sem instancia/bks_cb/lp");

    std::map<std::string, Reference> ref;
    while (std::getline(in, line)) {
        chomp(line);
        if (line.empty()) continue;
        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string col;
        while (std::getline(ss, col, ',')) f.push_back(col);
        if (f.size() != header.size()) throw std::runtime_error(path + ": linha mal formada: " + line);
        ref[f[c_name]] = Reference{std::stod(f[c_bks]), std::stod(f[c_lp])};
    }
    return ref;
}

}  // namespace mkp
