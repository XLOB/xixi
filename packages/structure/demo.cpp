// 结构库 demo（工具 demo，不是产品 demo）
// 用法：demo [结构.tsv] [词性.tsv]
#include "xixi/StructureLibrary.hpp"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
#ifdef _WIN32
    std::system("chcp 65001 >nul");
#endif
    const std::string sp = argc > 1 ? argv[1] : "data/结构.tsv";
    const std::string pp = argc > 2 ? argv[2] : "data/词性.tsv";

    xixi::talk::StructureLibrary lib;
    if (!lib.load(sp, pp)) {
        std::cout << "加载失败：" << sp << " / " << pp << "\n";
        return 1;
    }
    std::cout << "结构库：" << lib.structCount() << " 个结构\n   ";
    for (const auto& n : lib.names()) std::cout << n << " ";
    std::cout << "\n\n";

    std::cout << "=== 生成：定结构 + 填词 ===\n";
    std::string out;
    lib.build("主谓宾", {"妈妈", "讲", "故事"}, out);
    std::cout << "  主谓宾 + 妈妈/讲/故事  → " << out << "\n";
    lib.build("定中", {"可爱", "猫"}, out);
    std::cout << "  定中   + 可爱/猫       → " << out << "\n";
    lib.build("主谓宾", {"妈妈", "讲", "很"}, out);
    std::cout << "  主谓宾 + 妈妈/讲/很    → " << out << "  （槽位约束直接拦）\n";

    std::cout << "\n=== 认：这串词属于哪个结构 ===\n";
    auto show = [&](const std::vector<std::string>& ws) {
        std::string s;
        for (const auto& w : ws) s += w;
        std::cout << "  " << s << "  →  " << lib.match(ws) << "\n";
    };
    show({"妈妈", "讲", "故事"});
    show({"母亲", "被", "收"});
    show({"可爱", "的", "猫"});
    show({"妈妈", "给", "孩子", "讲"});
    show({"很", "桌子"});   // 未覆盖 —— 工具不下判，错的判断归逻辑脑
    return 0;
}
