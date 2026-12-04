#include "xixi/LanguageCenter.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

int main() {
    xixi::talk::LanguageCenter t(7);
    t.load(R"(C:\Users\lenovo\Desktop\xixi\data\brain.tsv)");
    t.loadVocab(R"(C:\Users\lenovo\Desktop\xixi\data\vocab.txt)");
    std::ifstream in(R"(C:\Users\lenovo\Documents\deepseek-harness\default-workspace\判断.tsv)");
    std::string line;
    int ok = 0, total = 0;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        const auto tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const std::string stem = line.substr(0, tab);
        const std::string ans = line.substr(tab + 1);
        const std::string got = t.judge(stem);
        ++total;
        const bool hit = got == ans;
        ok += hit;
        std::cout << (hit ? "[OK] " : "[XX] ") << stem.substr(0, 18)
                  << "… → " << got << "（标准 " << ans << "）\n";
    }
    std::cout << "判断: " << ok << "/" << total << " = "
              << (total ? 100 * ok / total : 0) << "%\n";
    return 0;
}
