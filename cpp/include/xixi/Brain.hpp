// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  Brain.hpp — 脑核（NodeNeuron·Brain 项目，概念级，不碰语言）
//
//  脑只认"墨迹"（概念序列），不认识词、不认识语气、不认识切词。
//  语言中枢（LanguageCenter）是它的一个"感觉中枢"：把话切成概念序列喂进来。
//
//  三张表（一个图，多种算法）：
//    pmi_     惊讶边（PMI 双向共现）→ 联想/比较
//    causal_  有向时序弧（先因后果）→ 因果/推理
//    ledger_  规律账本（存活值）→ 先天弧 + 人筛 + 自说自话
// ============================================================================
#pragma once

#include "xixi/xixi_bin.h"   // 规律脑二进制格式（解耦：脑核消费格式，格式不认识脑核）

#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace xixi {
namespace brain {

class Brain {
public:
    explicit Brain(std::uint32_t seed = 7);

    // ---- 训练：听"墨迹"（概念序列），长边 ----
    void hear(const std::vector<std::string>& concepts);
    // 情景记忆：整句痕迹（不抽边，原样存——背书/回忆用）
    void hearEpisodic(const std::string& sentence);
    void finalize();                       // 裸计数 → PMI 惊讶度
    void summarize(double threshold = 1.5); // PMI 强边升格账本规律

    // ---- 先天弧（ROM：设计者的偏见直焊，人当真理）----
    void weld(const std::string& a, const std::string& b, double w = 5.0);
    void weldCausal(const std::string& a, const std::string& b, double w = 10.0);

    // ---- 思考：导虫联想（CN 扰动 + 90/10 + 基底节门多圈）----
    std::vector<std::string> think(const std::string& start,
                                   std::vector<std::string>* trace = nullptr);

    // ---- 多跳：BFS 最短距离（思考是多跳的），不可达返回 -1 ----
    int distance(const std::string& a, const std::string& b, int maxHops = 6) const;
    // 原始共现：a、b 是否直接搭过（判断用稠密边，不用 PMI 稀边）
    bool cooccur(const std::string& a, const std::string& b) const;

    // ---- 因果：有向入边；否定句走主语状态弧（两跳推理）----
    std::vector<std::pair<std::string, double>> why(const std::string& effect) const;
    std::vector<std::pair<std::string, double>> whySubject(const std::string& subject,
                                                           const std::string& effect,
                                                           bool negated) const;

    // ---- 比较：谁最"属性"（属性边比重量）----
    std::string whoMost(const std::string& attr,
                        const std::vector<std::string>& subjects) const;

    // ---- 情景回忆：填空（整句库检索——回忆 ≠ 联想）----
    std::string recall(const std::string& stem) const;
    const std::vector<std::string>& episodes() const { return episodes_; }

    // ---- 留痕 / 纠错（铁律 21：只罚走错的，不罚没想起来的）----
    void apply(const std::vector<std::string>& path, double delta);
    void correct(const std::vector<std::string>& path, double penalty = -3.0);

    // ---- 存档 / 加载（PC 训练 → 手机加载）----
    void save(const std::string& path) const;
    void load(const std::string& path);
    void loadBin(const std::string& path);   // 读二进制 brain.bin（经 xixi_bin 解耦格式）

    // ---- 查询 / 工具 ----
    double edge(const std::string& a, const std::string& b) const;
    double rule(const std::string& a, const std::string& b) const;
    std::size_t nodeCount() const { return freq_.size(); }
    std::size_t ruleCount() const { return ledger_.size(); }
    const std::unordered_map<std::string, double>& freq() const { return freq_; }
    const std::unordered_map<std::string,
                             std::unordered_map<std::string, double>>& ledger() const {
        return ledger_;
    }
    // ---- 故事层（脑核的职责：人物 + 走向 + 事件）----
    //   事件 = 主体｜动作｜客体（概念级，不含语序/修饰/语气）
    struct Event {
        std::string subject;   // 谁
        std::string action;    // 做了什么
        std::string object;    // 对谁（可空）
    };
    std::vector<Event> story(const std::string& topic, int maxEvents = 4) const;
    // 因果弧（有向时序）：向量出句用
    const std::unordered_map<std::string,
                             std::unordered_map<std::string, double>>& causal() const {
        return causal_;
    }
    // 原始共现计数（双向，未 PMI 化）：具身"经历"读它，避免 causal 被 PMI 磨没的 bug
    const std::unordered_map<std::string,
                             std::unordered_map<std::string, double>>& raw() const {
        return raw_;
    }
    // 叙事弧（上一句末词 → 下一句首词）：写长篇用
    const std::unordered_map<std::string,
                             std::unordered_map<std::string, double>>& narrative() const {
        return narrative_;
    }
    // 词性（A形容词 / Y状语 / V动词 / B补语）——扩写的定/状/补槽用
    const std::unordered_set<std::string>& adjWords() const { return adjWords_; }
    const std::unordered_set<std::string>& advWords() const { return advWords_; }
    const std::unordered_set<std::string>& verbWords() const { return verbWords_; }
    const std::unordered_set<std::string>& resultWords() const { return resultWords_; }
    // 动宾搭配（谓语 → 宾语）：主谓宾切分用
    const std::unordered_map<std::string, std::unordered_set<std::string>>& objectPairs() const {
        return objectPairs_;
    }
    // 词表字典（brain.bin 里的 D 段）：切词用，别让语言中枢另读一份词表
    const std::unordered_set<std::string>& words() const { return words_; }

private:
    std::string nextStep(const std::string& cur,
                         const std::unordered_set<std::string>& visited) const;

    std::unordered_map<std::string, std::unordered_map<std::string, double>> pmi_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> causal_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> narrative_;  // 叙事弧
    std::unordered_set<std::string> adjWords_, advWords_, verbWords_, resultWords_;  // 词性
    std::unordered_map<std::string, std::unordered_set<std::string>> objectPairs_;  // 动宾搭配
    std::unordered_set<std::string> words_;   // 词表字典（brain.bin 的 D 段）
    std::unordered_map<std::string, std::unordered_map<std::string, double>> ledger_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> raw_;
    std::unordered_map<std::string, double> freq_;
    std::vector<std::string> episodes_;   // 情景记忆：整句痕迹
    std::uint64_t totalTokens_ = 0;
    std::uint64_t totalPairs_ = 0;
    mutable std::mt19937 rng_;
};

}  // namespace brain
}  // namespace xixi
