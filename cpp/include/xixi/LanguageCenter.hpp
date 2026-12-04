// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  LanguageCenter.hpp — 语言中枢（LC，NodeNeuron·Talk 项目产出的模块）
//
//  语言层掌握：字词表、语气、意图（填空问答）。吃"话"、出"话"。
//  内部把话切成"墨迹"（概念序列）喂给脑核，再把脑的联想/结论组回话。
//  脑核不认识切词、问词、语气——语言知识全在 LanguageCenter 这一层。
// ============================================================================
#pragma once

#include "xixi/Brain.hpp"
#include "xixi/ContextLinker.hpp"
#include "xixi/Vectorizer.hpp"

#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace xixi {
namespace talk {

using Brain = ::xixi::brain::Brain;   // 语言中枢依赖脑核（只喂概念序列）

class LanguageCenter {
public:
    explicit LanguageCenter(std::uint32_t seed = 7);

    // 脑核直通（语言层是脑核的"嘴"）
    Brain& brain();
    const Brain& brain() const;

    // ---- 语言层：吃"话" ----
    void hear(const std::string& sentence);                     // 切词 → 脑核 hear(概念)
    std::vector<std::string> tokenize(const std::string& s) const;
    std::string ask(const std::string& question,
                    std::vector<std::string>* reason = nullptr); // 语气定目标 → 意图(填空) → 脑联想
    std::string cloze(const std::string& stem) const { return brain_.recall(stem); } // 情景填空（回忆）
    std::string judge(const std::string& statement) const;          // 判断对/错（多跳连通）
    void loadVocab(const std::string& path);                    // 从文件加载字词表（每行一词）
    void learnWordClass();                                     // 词性学习：虚词标记判 形容词/动词
    std::string wordClass(const std::string& w) const;         // 返回 形容词/动词/名词
    std::vector<std::string> compose(const std::string& s) const; // 组词：DP 词典切分（双轨）

    // ---- 语气解析（七零件之一）：语气词 + 标点 → 语气标签（铁律23：虚词是语法标记）----
    struct Tone {
        bool question = false;    // 疑问（吗 / 呢 / ？）
        bool exclaim  = false;    // 感叹（啊 / 呀 / ！）
        bool confirm  = false;    // 确认 / 商量（吧）
        bool greeting = false;    // 招呼（招呼原语）
        bool rhetorical = false;  // 反问（难道 / 岂 / 怎 + 疑问）
        bool imperative = false;  // 祈使（请 / 别 / 不要 / 吧）
        std::string particle;     // 句尾语气词
    };
    Tone parseTone(const std::string& s) const;
    // 句子类型（语文的句子分类）：陈述 / 疑问 / 反问 / 感叹 / 祈使
    std::string sentenceType(const std::string& s) const;

    // ---- 句层评分树：主干（谁在干什么）+ 枝叶（定/状/补）+ 句类，每项 ✓/✗ ----
    struct ScoreNode {
        std::string name;                  // 判据名
        bool ok = true;
        std::string detail;                // 为什么 ✓/✗
        std::vector<ScoreNode> children;   // 可再分层（树是长的）
    };
    ScoreNode scoreSentence(const std::string& s) const;

    // 上下文联系器（栈 + 队列）：多轮记忆 / 代词消解
    ContextLinker& context() { return context_; }
    const ContextLinker& context() const { return context_; }

    // 自我概念（思维链的起点）：兮兮知道自己是谁
    void setSelf(const std::string& s) { self_ = s; }
    const std::string& self() const { return self_; }

    // 向量（七零件之一）：从话题出发走一条目的路径，并渲染成句
    Vector speakVector(const std::string& topic, std::string* trace = nullptr) const;
    std::string speak(const std::string& topic);
    // 长篇（基础版）：总分总 —— 总（主向量）+ 分（各点展开）+ 总（收回话题）
    std::string write(const std::string& topic);
    // 长篇的向量结构（可递归）：段向量 → 句向量
    Vector writeVector(const std::string& topic) const;
    // 扩写（小学的"把一句话扩成一段"）：给基础句挂时间/定语/宾语具体化
    //   level 0 = 基础句；1 = 加时间状语；2 = 时间具体化；3 = 宾语具体化
    std::string expand(const std::string& topic, int level = 3);
    // 起承转合（段落四拍）：起 → 承（推进）→ 转（换方向）→ 合（回扣）
    std::string writeParagraph(const std::string& topic);
    // 体裁槽（篇章层）：读体裁结构表（记叙文/小说/新闻/论文 各自的槽），按槽写
    void loadGenres(const std::string& p);
    std::string writeByGenre(const std::string& genre, const std::string& topic);
    // 语言层：把脑核给的事件序列说成话（只负责选词/组句/体裁槽）
    std::string renderStory(const std::vector<Brain::Event>& events,
                           const std::vector<std::string>& slots = {}) const;
    std::vector<std::string> genreNames() const;

    // ---- 脑核代理（语言层往上透传，外部少依赖一层）----
    void weld(const std::string& a, const std::string& b, double w = 5.0);
    void weldCausal(const std::string& a, const std::string& b, double w = 10.0);
    std::vector<std::string> think(const std::string& start) { return brain_.think(start); }
    void save(const std::string& p) const { brain_.save(p); }
    void load(const std::string& p) { brain_.load(p); }
    void loadBin(const std::string& p) {
        brain_.loadBin(p);
        vocab_ = brain_.words();   // 词表字典从 bin 里拿，不必另读 vocab.txt
    }

private:
    Brain brain_;
    ContextLinker context_;   // 上下文联系器（栈 + 队列）
    Vectorizer vectorizer_;   // 向量器（句向量 / 目的向量 / 出句）
    std::string self_;        // 自我概念（"我是谁"；空 = 还没自我）
    std::unordered_map<std::string, std::vector<std::string>> genres_;  // 体裁 → 槽序列
    std::unordered_set<std::string> vocab_;   // 字词表（语言知识，脑核没有）
    // v5 组词：候选词(PMI+熵+虚词尾过滤) + 词级标记 + DP 词典切分（双轨，铁律26）
    std::vector<std::string> sentences_;                    // 听的整句（词级标记原料）
    std::unordered_map<std::string, double> freq_, co_;     // 字频 + 字对共现
    std::unordered_map<std::string, std::unordered_map<std::string, double>> left_, right_; // 左右语境
    std::unordered_set<std::string> candidates_;            // 候选词（记忆轨）
    std::unordered_set<std::string> adj_, verb_, result_;   // 词级词性（语法轨）
    std::unordered_set<std::string> adv_;                    // 状语（X地，修饰动词）
    void seedVocab();
    // v5 辅助
    static std::string cleanStr(const std::string& s);
    static std::vector<std::string> charsOf(const std::string& cs);
    std::string backward(const std::vector<std::string>& ch, std::size_t i) const;
    std::string forward(const std::vector<std::string>& ch, std::size_t i) const;
    double pmi(const std::string& a, const std::string& b, double N) const;
    double ent(const std::unordered_map<std::string, double>& c) const;
    double totalFreq() const;
};

}  // namespace talk
}  // namespace xixi
