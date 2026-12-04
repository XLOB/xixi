// ============================================================================
//  wordcompose.h — 组词模块 v5（独立包，解耦，与 Python 组词v3 对齐）
//
//  双轨（铁律26）：候选词 = 凝合度(PMI) + 自由度(左右熵) + 虚词尾过滤
//  词级标记（铁律23/27）：X的/X了/X得 归属到候选词整体（闪电的→闪电，不是电）
//  组词 = 词典切分（DP 选候选词），带词性标签
//
//  自包含：不依赖脑核/语言中枢。用法见文件尾 demo。
// ============================================================================
#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cmath>
#include <utility>

namespace xixi {
namespace talk {
namespace compose {

class WordCompose {
public:
    // ---- 学：存句子 + 字级共现 + 左右语境（PMI/熵原料）----
    void hear(const std::string& sentence) {
        std::string cs = clean(sentence);
        if (cs.size() < 3) return;
        sentences_.push_back(cs);
        for (std::size_t i = 0; i + 2 < cs.size(); i += 3)
            freq_[cs.substr(i, 3)] += 1.0;
        for (std::size_t i = 0; i + 5 < cs.size(); i += 3) {
            const std::string ab = cs.substr(i, 6);
            co_[ab] += 1.0;
            if (i >= 3) left_[ab][cs.substr(i - 3, 3)] += 1.0;
            if (i + 8 < cs.size()) right_[ab][cs.substr(i + 6, 3)] += 1.0;
        }
    }

    // ---- 候选词（双轨的记忆轨原料）+ 词级标记（语法轨判据）----
    void learnWordClass() {
        candidates_.clear(); adj_.clear(); verb_.clear(); result_.clear();
        const double N = totalFreq();
        static const std::string XUCI_TAIL = "了吧吗呢啊哦呀么";

        // 候选词 = 2 字 PMI≥1.5 + 左右熵≥0.6 + 虚词尾过滤（词+语气词不是词）
        for (const auto& kv : co_) {
            if (kv.second < 2.0 || kv.first.size() != 6) continue;
            const std::string a = kv.first.substr(0, 3), b = kv.first.substr(3, 3);
            if (XUCI_TAIL.find(b) != std::string::npos) continue;
            if (pmi(a, b, N) >= 1.5 && ent(left_[kv.first]) >= 0.6 && ent(right_[kv.first]) >= 0.6)
                candidates_.insert(kv.first);
        }

        // 词级标记：归属到候选词整体
        std::unordered_map<std::string, double> adjC, verbC;
        for (const auto& s : sentences_) {
            const auto ch = charsOf(s);
            for (std::size_t i = 0; i < ch.size(); ++i) {
                if (i + 1 < ch.size() && ch[i + 1] == "的")
                    adjC[backward(ch, i)] += 1.0;
                if (i + 2 < ch.size() && (ch[i + 1] == "了" || ch[i + 1] == "着" || ch[i + 1] == "过"))
                    verbC[backward(ch, i)] += 1.0;
                if (i > 0 && ch[i - 1] == "得") {
                    // 得归属检查：得 若归属到更长候选词（觉得/恨不得）就跳过
                    if (backward(ch, i - 1) != ch[i - 1]) continue;
                    result_.insert(forward(ch, i));
                }
            }
        }
        for (const auto& kv : adjC) if (kv.second >= 2.0) adj_.insert(kv.first);
        for (const auto& kv : verbC) if (kv.second >= 2.0) verb_.insert(kv.first);
        for (const auto& w : adj_) verb_.erase(w);   // adj ∩ verb = ∅（动词赢平局）
    }

    // ---- 组词 = 词典切分（DP 选候选词，带词性标签）----
    std::vector<std::pair<std::string, std::string>> composeTagged(const std::string& s,
                                                                    double pmiTh = 1.5) const {
        const auto ch = charsOf(clean(s));
        const std::size_t n = ch.size();
        const double N = totalFreq();
        using Seg = std::vector<std::pair<std::string, std::string>>;
        std::vector<double> dp(n + 1, -1e18);
        std::vector<Seg> path(n + 1);
        dp[0] = 0.0;

        for (std::size_t i = 1; i <= n; ++i) {
            double best = dp[i - 1];
            Seg bestPath = path[i - 1]; bestPath.emplace_back(ch[i - 1], "未知");
            if (i >= 2) {
                const std::string w = ch[i - 2] + ch[i - 1];
                if (candidates_.count(w)) {
                    const double pm = pmi(ch[i - 2], ch[i - 1], N);
                    if (pm >= pmiTh) {
                        const std::string tag = adj_.count(w) ? "形容词"
                                               : (verb_.count(w) ? "动词" : "名词");
                        const double sc = dp[i - 2] + pm;
                        if (sc > best) {
                            best = sc;
                            bestPath = path[i - 2]; bestPath.emplace_back(w, tag);
                        }
                    }
                }
            }
            if (i >= 3) {
                const std::string w = ch[i - 3] + ch[i - 2] + ch[i - 1];
                if (candidates_.count(w)) {
                    const double pm3 = std::min(pmi(ch[i - 3], ch[i - 2], N),
                                                pmi(ch[i - 2], ch[i - 1], N));
                    if (pm3 >= pmiTh) {
                        const double sc = dp[i - 3] + pm3;
                        if (sc > best) {
                            best = sc;
                            bestPath = path[i - 3]; bestPath.emplace_back(w, "名词");
                        }
                    }
                }
            }
            dp[i] = best;
            path[i] = bestPath;
        }
        return path[n];
    }

    std::vector<std::string> compose(const std::string& s, double pmiTh = 1.5) const {
        std::vector<std::string> out;
        for (const auto& [w, t] : composeTagged(s, pmiTh)) out.push_back(w);
        return out;
    }

private:
    static std::string clean(const std::string& s) {
        std::string r;
        for (const char c : s) if (static_cast<unsigned char>(c) >= 0x80) r += c;
        return r;
    }
    static std::vector<std::string> charsOf(const std::string& cs) {
        std::vector<std::string> v;
        for (std::size_t i = 0; i + 2 < cs.size(); i += 3) v.push_back(cs.substr(i, 3));
        return v;
    }
    std::string backward(const std::vector<std::string>& ch, std::size_t i) const {
        if (i >= 2 && candidates_.count(ch[i - 2] + ch[i - 1] + ch[i]))
            return ch[i - 2] + ch[i - 1] + ch[i];
        if (i >= 1 && candidates_.count(ch[i - 1] + ch[i]))
            return ch[i - 1] + ch[i];
        return ch[i];
    }
    std::string forward(const std::vector<std::string>& ch, std::size_t i) const {
        if (i + 1 < ch.size() && candidates_.count(ch[i] + ch[i + 1]))
            return ch[i] + ch[i + 1];
        return ch[i];
    }
    double pmi(const std::string& a, const std::string& b, double N) const {
        const double pab = co_.count(a + b) ? co_.at(a + b) / N : 0.0;
        const double pa = freq_.count(a) ? freq_.at(a) / N : 0.0;
        const double pb = freq_.count(b) ? freq_.at(b) / N : 0.0;
        return (pab > 0 && pa > 0 && pb > 0) ? std::log(pab / (pa * pb)) : -99.0;
    }
    double ent(const std::unordered_map<std::string, double>& c) const {
        double t = 0.0; for (const auto& kv : c) t += kv.second;
        if (t == 0.0) return 0.0;
        double e = 0.0;
        for (const auto& kv : c) { const double p = kv.second / t; e -= p * std::log(p); }
        return e;
    }
    double totalFreq() const {
        double n = 0.0; for (const auto& kv : freq_) n += kv.second; return n;
    }

    std::vector<std::string> sentences_;
    std::unordered_map<std::string, double> freq_, co_;
    std::unordered_map<std::string, std::unordered_map<std::string, double>> left_, right_;
    std::unordered_set<std::string> candidates_, adj_, verb_, result_;
};

}  // namespace compose
}  // namespace talk
}  // namespace xixi

// ============================================================================
//  demo（删掉或注释掉再当库用）
// ============================================================================
#ifdef WORDCOMPOSE_DEMO
#include <iostream>
int main() {
    xixi::talk::compose::WordCompose wc;
    // 语境多样（左右熵才>0）：每个词 3+ 种左语境和右语境
    for (auto s : {"摘红花", "红花漂亮", "买红花", "红花谢了", "这朵红花", "红花开了",
                   "一棵大树", "大树倒了", "看大树", "大树高", "那棵大树", "大树下",
                   "一只小猫", "小猫叫", "抱小猫", "小猫跑", "这只小猫", "小猫睡",
                   "去吃饭", "吃饭了", "想吃饭", "吃饭去", "快吃饭", "吃饭后",
                   "爱看书", "看书了", "在看书", "看书去", "多看书", "看书后",
                   "爱唱歌", "唱歌了", "在唱歌", "唱歌去", "多唱歌",
                   "一朵白云", "白云飘", "看白云", "白云散", "这朵白云",
                   "地震了", "大地震", "怕地震", "地震来", "大地震了",
                   "要提高", "提高了", "想提高", "提高快", "提高点",
                   "我妈妈", "妈妈好", "爱妈妈", "妈妈笑", "找妈妈"})
        wc.hear(s);
    wc.learnWordClass();
    for (auto s : {"红花", "大树", "小猫", "吃饭", "看书", "唱歌", "白云", "地震", "提高", "妈妈", "小朋友"}) {
        std::cout << s << " →";
        for (auto& [w, t] : wc.composeTagged(s)) std::cout << " [" << w << ":" << t << "]";
        std::cout << "\n";
    }
    return 0;
}
#endif
