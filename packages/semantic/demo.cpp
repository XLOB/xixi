// 语义集合 demo：∈/∩/∪/容斥 全位运算
#include "xixi/SemanticSet.hpp"
#include <iostream>

int main() {
#ifdef _WIN32
    std::system("chcp 65001 >nul");
#endif
    xixi::sem::词典 d;
    d.教("猫", xixi::sem::活物);
    d.教("鱼", xixi::sem::活物 | xixi::sem::食物);   // 鱼：既是活物又是食物
    d.教("饭", xixi::sem::食物);
    d.教("书", xixi::sem::可见物);
    d.教("家里", xixi::sem::地点);
    d.教("一个", xixi::sem::数量);
    d.教("什么", xixi::sem::代词);

    std::cout << "=== ∈ 测试 ===\n";
    std::cout << "  猫是活物？            " << (d.是("猫", xixi::sem::活物) ? "✓" : "✗") << "\n";
    std::cout << "  鱼是活物又是食物？    " << (d.都是("鱼", xixi::sem::活物 | xixi::sem::食物) ? "✓" : "✗") << "\n";
    std::cout << "  鱼属于几类？          " << d.属几类("鱼") << " 类\n";

    std::cout << "\n=== 论元约束（查位）===\n";
    std::cout << "  猫吃鱼（鱼∈食物）？   " << (d.是("鱼", xixi::sem::食物) ? "✓ 合法" : "✗") << "\n";
    std::cout << "  猫吃书（书∉食物）？   " << (d.是("书", xixi::sem::食物) ? "✓" : "✗ 拦（书不是食物）") << "\n";

    std::cout << "\n=== 容斥原理 ===\n";
    int a, b, ab;
    d.统计(xixi::sem::活物, xixi::sem::食物, a, b, ab);
    std::cout << "  |活物|=" << a << "  |食物|=" << b << "  |活物∩食物|=" << ab
              << "  并集=" << (a + b - ab) << "\n";
    std::cout << "  词典大小=" << d.大小() << " 词\n";
    return 0;
}
