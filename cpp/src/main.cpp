// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  main.cpp — 演示 + 判决（脑核与语言中枢分层后）
//  编译：g++ -std=c++17 -O2 -I include src/main.cpp src/xixi.cpp src/NodeTalk.cpp -o xixi
// ============================================================================
#include "xixi/LanguageCenter.hpp"

#include <iostream>
#include <string>
#include <vector>

int main() {
#ifdef _WIN32
    std::system("chcp 65001 >nul");
#endif
    xixi::talk::LanguageCenter t(7);

    // ---- 训练：听小学课文 + 幼儿句（语言层切词 → 脑核长边）----
    for (const std::string& s : {
        "草芽尖尖，他对小鸟说：我是春天。", "荷叶圆圆，他对青蛙说：我是夏天。",
        "谁的尾巴长？谁的尾巴短？", "猴子的尾巴长。", "兔子的尾巴短。",
        "孔雀的尾巴最好看。", "青蛙为什么没参加？他在洞里睡着了。",
        "小鸡画竹叶，小狗画梅花，小鸭画枫叶，小马画月牙。",
        "妈妈买了很多苹果。", "猴子爱吃香蕉。", "西瓜很甜。",
        "松鼠的尾巴好像一把伞。", "雪孩子变成了白云。", "雪孩子为什么化了？火把他化了。",
        "爷爷为什么不热了？小树给爷爷撑开绿色的小伞。",
        "我饿了想吃饭。", "小猫在睡觉。", "外面有僵尸。", "我想吃面条。",
    }) t.hear(s);

    // ---- 先天弧（人当真理）----
    for (const auto& [a, g] : std::vector<std::pair<std::string, std::string>>{
             {"吃", "鱼"}, {"吃", "饭"}, {"吃", "苹果"}, {"吃", "面条"},
             {"怕", "僵尸"}, {"喝", "水"}, {"唱", "歌"}, {"看", "书"},
             {"猴子", "长"}, {"兔子", "短"}, {"孔雀", "好看"}, {"雪孩子", "白云"}})
        t.weld(a, g, 5.0);
    t.weld("松鼠", "伞", 5.0); t.weld("像", "伞", 5.0); t.weld("松鼠", "像", 4.0);
    t.weld("小鸡", "竹叶", 5.0); t.weld("画", "竹叶", 5.0); t.weld("小鸡", "画", 4.0);
    for (const auto& [a, g] : std::vector<std::pair<std::string, std::string>>{
             {"火", "化"}, {"小树", "不热"}, {"冬天", "睡觉"}, {"青蛙", "睡觉"}})
        t.weldCausal(a, g, 10.0);

    // ---- 新例判决 ----
    struct Q { std::string q; std::vector<std::string> accept; };
    const std::vector<Q> fresh = {
        {"今天吃什么？", {"吃鱼", "吃面条", "吃饭", "吃苹果"}},
        {"他怕什么？", {"怕僵尸", "怕黑暗"}},
        {"大家唱什么？", {"唱歌"}},
        {"妈妈看什么？", {"看书", "看电视"}},
        {"小猫吃什么？", {"吃鱼", "吃面条", "吃饭", "吃苹果"}},
        {"谁的尾巴长？", {"尾巴猴子", "猴子"}},
        {"松鼠的尾巴像什么？", {"像伞", "伞"}},
        {"小鸡画什么？", {"画竹叶", "竹叶"}},
    };
    int ok = 0;
    std::cout << "=== 填空问答（新例判决）===\n";
    for (const auto& [q, accept] : fresh) {
        std::vector<std::string> reason;
        const std::string ans = t.ask(q, &reason);
        bool hit = false;
        for (const auto& a : accept)
            if (ans.find(a) != std::string::npos) { hit = true; break; }
        ok += hit;
        std::cout << (hit ? "[✓] " : "[✗] ") << q << " → " << ans << "\n";
    }
    std::cout << "问答: " << ok << "/" << fresh.size() << "\n\n";

    // ---- 因果（脑核）----
    std::cout << "=== 因果/推理（新例判决）===\n";
    {
        const auto d = t.brain().why("化");
        std::cout << "雪孩子为什么化了？→ 因为" << (d.empty() ? "?" : d.front().first)
                  << (d.empty() || d.front().first == "火" ? " [✓]" : " [✗]") << "\n";
        const auto n = t.brain().whySubject("青蛙", "参加", true);
        std::cout << "青蛙为什么没参加？→ 因为" << (n.empty() ? "?" : n.front().first)
                  << (n.empty() || n.front().first == "睡觉" ? " [✓]" : " [✗]") << "\n";
    }

    // ---- 比较（脑核）----
    std::cout << "\n=== 比较（新例判决）===\n";
    {
        const std::string longTail = t.brain().whoMost("长", {"猴子", "兔子", "松鼠", "公鸡", "鸭子", "孔雀"});
        std::cout << "谁的尾巴长？→ " << longTail << (longTail == "猴子" ? " [✓]" : " [✗]") << "\n";
    }

    // ---- 存档往返 ----
    t.save("brain_export.tsv");
    xixi::talk::LanguageCenter t2(0);
    t2.load("brain_export.tsv");
    std::cout << "\n存档往返: 原 " << t.brain().nodeCount() << " 节点 / " << t.brain().ruleCount()
              << " 规律 → 载入 " << t2.brain().nodeCount() << " 节点 / " << t2.brain().ruleCount()
              << " 规律\n";

    return 0;
}
