// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  cli.cpp — 兮兮 CLI 聊天机器人（最小形态）
//  编译：g++ -std=c++17 -Os -s -I include src/cli.cpp src/NodeBrain.cpp src/NodeTalk.cpp -o xixi
// ============================================================================
#include "xixi/LanguageCenter.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv) {
#ifdef _WIN32
    std::system("chcp 65001 >nul");
#endif
    xixi::talk::LanguageCenter x(7);

    if (argc > 1) {
        // 加载【编译好的】规律脑（brain.bin；文本版 brain.tsv 是中间产物，不入库）
        x.loadBin(argv[1]);                       // brain.bin（二进制，含词表字典）
        if (argc > 2) x.setSelf(argv[2]);         // 自我概念：兮兮是谁（默认小猫）
        else x.setSelf("小猫");
        std::cout << "已加载规律脑: " << argv[1] << "（自我：" << x.self() << "）\n";
    } else {
        // 内置最小芯（婴儿态：9 句 + 先天弧）
        for (const std::string& s : {
            "猴子的尾巴长。", "兔子的尾巴短。", "小鸡画竹叶，小狗画梅花。",
            "松鼠的尾巴好像一把伞。", "雪孩子变成了白云。", "雪孩子为什么化了？火把他化了。",
            "青蛙为什么没参加？他在洞里睡着了。", "我饿了想吃饭。", "小猫在睡觉。",
        }) x.hear(s);
        for (const auto& [a, g] : std::vector<std::pair<std::string, std::string>>{
                 {"吃", "鱼"}, {"吃", "饭"}, {"吃", "苹果"}, {"吃", "面条"},
                 {"怕", "僵尸"}, {"喝", "水"}, {"唱", "歌"}, {"看", "书"},
                 {"猴子", "长"}, {"兔子", "短"}, {"孔雀", "好看"}})
            x.weld(a, g, 5.0);
        for (const auto& [a, g] : std::vector<std::pair<std::string, std::string>>{
                 {"火", "化"}, {"青蛙", "睡觉"}, {"冬天", "睡觉"}})
            x.weldCausal(a, g, 10.0);
    }

    std::cout << "兮兮 (xixi) CLI · 输入 exit 退出\n> " << std::flush;
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line == "exit" || line == "quit" || line == "退出") break;
        if (line.empty()) { std::cout << "> " << std::flush; continue; }
        std::string ans;
        if (line.rfind("说", 0) == 0) {
            // "说 <话题>" → 向量出句（自由生成：主语经谓语到宾语）
            std::string t;
            for (const char c : line.substr(3))
                if (static_cast<unsigned char>(c) >= 0x80) t += c;
            while (t.size() >= 3) {   // 去掉末尾标点
                const std::string last = t.substr(t.size() - 3, 3);
                if (last == "。" || last == "！" || last == "？" || last == "，" ||
                    last == "、" || last == "；" || last == "：")
                    t.erase(t.size() - 3);
                else break;
            }
            ans = x.speak(t);
        } else if (line.find("（") != std::string::npos || line.find("(") != std::string::npos)
            ans = x.cloze(line);     // 情景填空（回忆）
        else
            ans = x.ask(line);       // 语义问答（联想）
        std::cout << "兮兮 > " << (ans.empty() ? "（不知道）" : ans) << "\n> " << std::flush;
    }
    return 0;
}
