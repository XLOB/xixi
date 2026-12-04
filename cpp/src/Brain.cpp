// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  Brain.cpp — 脑核实现。机制与 Python 原型逐一对应（2026-12-03 验证版）。
//  只做概念级：共现 / PMI / 联想 / 因果 / 比较 / 留痕。不碰语言。
// ============================================================================
#include "xixi/Brain.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace xixi {
namespace brain {

namespace {
constexpr double kThetaConf = 0.25;   // 三态判定阈值（确定/犹豫）
constexpr int    kMaxLaps   = 3;      // 基底节门：最多再转 3 圈
}

// ----------------------------------------------------------------------------
Brain::Brain(std::uint32_t seed) : rng_(seed) {}

// ----------------------------------------------------------------------------
void Brain::hear(const std::vector<std::string>& concepts) {
    for (const auto& t : concepts) { ++freq_[t]; ++totalTokens_; }
    for (std::size_t i = 0; i + 1 < concepts.size(); ++i) {
        const auto& a = concepts[i];
        const auto& b = concepts[i + 1];
        raw_[a][b] += 1.0;         // 双向共现（联想不辨方向）
        raw_[b][a] += 1.0;
        causal_[a][b] += 1.0;      // 有向时序（先因后果——档案）
        totalPairs_ += 2;
    }
    finalize();
    summarize();
}

int Brain::distance(const std::string& a, const std::string& b, int maxHops) const {
    if (a == b) return 0;
    std::vector<std::string> frontier{a};
    std::unordered_set<std::string> visited{a};
    for (int hop = 1; hop <= maxHops; ++hop) {
        std::vector<std::string> next;
        for (const auto& cur : frontier) {
            const auto it = pmi_.find(cur);
            if (it == pmi_.end()) continue;
            for (const auto& [nb, w] : it->second) {
                (void)w;
                if (nb == b) return hop;
                if (visited.insert(nb).second) next.push_back(nb);
            }
        }
        frontier.swap(next);
        if (frontier.empty()) break;
    }
    return -1;
}

bool Brain::cooccur(const std::string& a, const std::string& b) const {
    const auto it = raw_.find(a);
    if (it == raw_.end()) return false;
    return it->second.find(b) != it->second.end();
}

// ----------------------------------------------------------------------------
void Brain::hearEpisodic(const std::string& sentence) {
    if (!sentence.empty()) episodes_.push_back(sentence);
}

static std::string stripPunct(const std::string& s) {
    std::string out;
    for (const char c : s) {
        if (static_cast<unsigned char>(c) < 0x80) continue;   // 丢 ASCII 标点
        out += c;
    }
    return out;
}

std::string Brain::recall(const std::string& stem) const {
    // 全角（）或半角() 都认
    auto lp = stem.find("（");
    std::string open = "（", close = "）";
    if (lp == std::string::npos) { lp = stem.find("("); open = "("; close = ")"; }
    if (lp == std::string::npos) return {};
    const auto rp = stem.find(close, lp + open.size());
    if (rp == std::string::npos) return {};
    const std::string left = stripPunct(stem.substr(0, lp));
    const std::string right = stripPunct(stem.substr(rp + close.size()));

    // 候选打分：所有匹配句里，填空越紧（gap 越短）越优先
    std::string best;
    std::size_t bestLen = std::string::npos;
    for (const auto& s : episodes_) {
        const std::string cs = stripPunct(s);
        std::string cand;
        if (left.empty()) {
            const auto ri = cs.find(right);
            if (ri != std::string::npos) cand = cs.substr(0, ri);
        } else if (right.empty()) {
            const auto li = cs.find(left);
            if (li != std::string::npos) cand = cs.substr(li + left.size());
        } else {
            const auto li = cs.find(left);
            if (li != std::string::npos) {
                const auto ri = cs.find(right, li + left.size());
                if (ri != std::string::npos && ri > li + left.size())
                    cand = cs.substr(li + left.size(), ri - li - left.size());
            }
        }
        if (!cand.empty() && cand.size() < bestLen) {
            best = cand;
            bestLen = cand.size();
        }
    }
    return best;
}

// 故事层：从话题出发走"因果弧 → 叙事弧 → 因果弧"，产出事件序列
//   脑核只管"发生什么"（人物/走向/事件），不管"怎么说"（语序/修饰/语气）
std::vector<Brain::Event> Brain::story(const std::string& topic, int maxEvents) const {
    std::vector<Event> events;
    if (topic.empty()) return events;
    // 判据：动作必须是"动词性"的（词性表里有动词前缀），否则不许当事件
    auto isVerbish = [&](const std::string& w) {
        if (w.empty()) return false;
        for (const auto& v : verbWords_)
            if (v.size() <= w.size() && w.compare(0, v.size(), v) == 0) return true;
        return false;
    };

    std::unordered_set<std::string> used{topic};
    std::string cur = topic;
    for (int k = 0; k < maxEvents; ++k) {
        const auto it = causal_.find(cur);
        if (it == causal_.end()) break;
        std::string best, fallback;
        double bw = 0.0, fbw = 0.0;
        for (const auto& kv : it->second) {
            if (used.count(kv.first) || kv.second < 1.5) continue;
            double score = kv.second;
            const auto jt = narrative_.find(kv.first);
            if (jt != narrative_.end() && !jt->second.empty()) score += 5.0;  // 能接上叙事
            if (score > fbw) { fbw = score; fallback = kv.first; }
            if (!isVerbish(kv.first)) continue;          // ← 判据：动作必须是动词
            if (score > bw) { bw = score; best = kv.first; }
        }
        if (best.empty()) {
            if (fallback.empty()) break;
            best = fallback;      // 没有符合判据的，才退回最强边（并标记）
        }
        Event e;
        e.subject = cur;
        e.action = best;
        events.push_back(e);
        used.insert(best);
        // 句末走叙事弧，进入下一句开头
        const auto jt = narrative_.find(best);
        if (jt == narrative_.end()) break;
        std::string nxt;
        double nb = 0.0;
        for (const auto& kv : jt->second)
            if (!used.count(kv.first) && kv.second > nb) { nb = kv.second; nxt = kv.first; }
        if (nxt.empty()) break;
        cur = nxt;
        used.insert(cur);
    }
    return events;
}
void Brain::finalize() {
    pmi_.clear();
    const double nTok = static_cast<double>(std::max<std::uint64_t>(1, totalTokens_));
    const double nPair = static_cast<double>(std::max<std::uint64_t>(1, totalPairs_));
    for (const auto& [a, d] : raw_) {
        const double pa = freq_[a] / nTok;
        for (const auto& [b, c] : d) {
            const double p_ab = c / nPair;
            const double pb = freq_[b] / nTok;
            const double mi = p_ab > 0 ? std::log(p_ab / (pa * pb)) : -99.0;
            if (mi > 0) pmi_[a][b] = mi;
        }
    }
    for (auto& [a, d] : causal_) {
        for (auto& [b, c] : d) {
            const double p_ab = c / nPair;
            const double pa = freq_[a] / nTok;
            const double pb = freq_[b] / nTok;
            const double mi = p_ab > 0 ? std::log(p_ab / (pa * pb)) : -99.0;
            c = mi > 0 ? mi : 0.0;
        }
    }
}

void Brain::summarize(double threshold) {
    // 总结：PMI 强边 = 规律候选 → 写进账本（学习 = 找规律，机器自己总结）
    for (const auto& [a, d] : pmi_)
        for (const auto& [b, m] : d)
            if (m >= threshold && ledger_[a].find(b) == ledger_[a].end())
                ledger_[a][b] = 1.0;
}

// ----------------------------------------------------------------------------
void Brain::weld(const std::string& a, const std::string& b, double w) {
    ledger_[a][b] += w;   // 先天弧：出生就有，免总结、免稀释
}
void Brain::weldCausal(const std::string& a, const std::string& b, double w) {
    causal_[a][b] += w;
}

// ----------------------------------------------------------------------------
std::string Brain::nextStep(const std::string& cur,
                            const std::unordered_set<std::string>& visited) const {
    const auto it = pmi_.find(cur);
    if (it == pmi_.end()) return {};
    std::normal_distribution<double> n(0.0, 0.3);
    std::vector<std::pair<std::string, double>> cands;
    for (const auto& [b, w] : it->second) {
        if (visited.count(b)) continue;
        const double z = n(rng_);
        cands.emplace_back(b, w * (2.0 / (1.0 + std::exp(-z))));
    }
    if (cands.empty()) return {};
    std::sort(cands.begin(), cands.end(),
              [](const auto& x, const auto& y) { return x.second > y.second; });
    std::uniform_real_distribution<double> u(0.0, 1.0);
    return (u(rng_) < 0.9) ? cands.front().first
                           : cands[static_cast<std::size_t>(u(rng_) * cands.size()) % cands.size()].first;
}

std::vector<std::string> Brain::think(const std::string& start,
                                      std::vector<std::string>* trace) {
    std::vector<std::string> pool;
    std::string cur = start;
    std::string prevTop;
    for (int lap = 1; lap <= kMaxLaps + 1; ++lap) {
        std::unordered_set<std::string> visited{cur};
        std::vector<std::string> path{cur};
        for (int step = 0; step < 4; ++step) {
            const std::string nx = nextStep(cur, visited);
            if (nx.empty()) break;
            visited.insert(nx);
            path.push_back(nx);
            cur = nx;
        }
        if (trace) trace->insert(trace->end(), path.begin(), path.end());
        for (const auto& p : path) pool.push_back(p);
        std::string top;
        int topN = 0;
        {
            std::unordered_map<std::string, int> cnt;
            for (const auto& p : pool) ++cnt[p];
            for (const auto& [w, c] : cnt)
                if (c > topN) { topN = c; top = w; }
        }
        const double share = pool.empty() ? 0.0
                            : static_cast<double>(topN) / static_cast<double>(pool.size());
        if (lap == 1 && share >= kThetaConf) break;
        if (lap > 1 && top == prevTop) break;
        prevTop = top;
        cur = top;
    }
    return pool;
}

// ----------------------------------------------------------------------------
std::vector<std::pair<std::string, double>> Brain::why(const std::string& effect) const {
    std::vector<std::pair<std::string, double>> inc;
    for (const auto& [a, d] : causal_)
        if (const auto it = d.find(effect); it != d.end())
            inc.emplace_back(a, it->second);
    std::sort(inc.begin(), inc.end(),
              [](const auto& x, const auto& y) { return x.second > y.second; });
    return inc;
}

std::vector<std::pair<std::string, double>>
Brain::whySubject(const std::string& subject, const std::string& effect,
                  bool negated) const {
    if (!negated) {
        auto direct = why(effect);
        if (!direct.empty()) return direct;
    }
    std::vector<std::pair<std::string, double>> via;
    if (const auto it = causal_.find(subject); it != causal_.end())
        for (const auto& [x, v] : it->second) via.emplace_back(x, v);
    std::sort(via.begin(), via.end(),
              [](const auto& x, const auto& y) { return x.second > y.second; });
    return via;
}

std::string Brain::whoMost(const std::string& attr,
                           const std::vector<std::string>& subjects) const {
    std::string best;
    double bestV = -1e9;
    for (const auto& s : subjects) {
        const double v = rule(s, attr);
        if (v > bestV) { bestV = v; best = s; }
    }
    return best;
}

// ----------------------------------------------------------------------------
void Brain::apply(const std::vector<std::string>& path, double delta) {
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        ledger_[path[i]][path[i + 1]] += delta;
        ledger_[path[i + 1]][path[i]] += delta;
    }
}
void Brain::correct(const std::vector<std::string>& path, double penalty) {
    apply(path, penalty);
}

// ----------------------------------------------------------------------------
void Brain::save(const std::string& path) const {
    std::ofstream of(path, std::ios::binary);
    of << "#xixi-1\n";
    for (const auto& [a, d] : pmi_)
        for (const auto& [b, w] : d) of << "P\t" << a << '\t' << b << '\t' << w << '\n';
    for (const auto& [a, d] : causal_)
        for (const auto& [b, w] : d) of << "C\t" << a << '\t' << b << '\t' << w << '\n';
    for (const auto& [a, d] : narrative_)
        for (const auto& [b, w] : d) of << "N\t" << a << '\t' << b << '\t' << w << '\n';
    for (const auto& [a, d] : ledger_)
        for (const auto& [b, w] : d) of << "L\t" << a << '\t' << b << '\t' << w << '\n';
    for (const auto& [w, c] : freq_) of << "F\t" << w << '\t' << c << '\n';
    for (const auto& e : episodes_) of << "E\t" << e << '\n';   // 情景记忆：整句痕迹
}

void Brain::load(const std::string& path) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string kind, a, b;
        double w;
        ss >> kind >> a >> b >> w;
        if (kind == "E") {   // 情景记忆：E\t 后面的整句（可能含空格）
            const auto pos = line.find('\t');
            if (pos != std::string::npos) episodes_.push_back(line.substr(pos + 1));
        } else if (kind == "P") pmi_[a][b] = w;
        else if (kind == "R") raw_[a][b] = w;   // 原始共现（稠密边）
        else if (kind == "C") causal_[a][b] = w;
        else if (kind == "N") narrative_[a][b] = w;   // 叙事弧（写长篇）
        else if (kind == "L") ledger_[a][b] = w;
        else if (kind == "F") freq_[a] = w;
        else if (kind == "A") adjWords_.insert(a);       // 形容词
        else if (kind == "Y") advWords_.insert(a);       // 状语
        else if (kind == "V") verbWords_.insert(a);      // 动词
        else if (kind == "B") resultWords_.insert(a);    // 补语
        else if (kind == "O") objectPairs_[a].insert(b);   // 动宾搭配
    }
}

void Brain::loadBin(const std::string& path) {
    const xixi::bin::BrainBin bin = xixi::bin::read(path);   // 解耦：格式层读，脑核映射
    for (const auto& [t, vec] : bin.sections) {
        if (t == 'D' || t == 'E') continue;
        for (const auto& e : vec) {
            if (t == 'P') pmi_[e.a][e.b] = e.value;
            else if (t == 'R') raw_[e.a][e.b] = e.value;
            else if (t == 'C') causal_[e.a][e.b] = e.value;
            else if (t == 'N') narrative_[e.a][e.b] = e.value;   // 叙事弧
            else if (t == 'L') ledger_[e.a][e.b] = e.value;
            else if (t == 'F') freq_[e.a] = e.value;
            else if (t == 'A') adjWords_.insert(e.a);
            else if (t == 'Y') advWords_.insert(e.a);
            else if (t == 'V') verbWords_.insert(e.a);
            else if (t == 'B') resultWords_.insert(e.a);
            else if (t == 'O') objectPairs_[e.a].insert(e.b);
        }
    }
    const auto it = bin.sections.find('E');
    if (it != bin.sections.end())
        for (const auto& e : it->second) episodes_.push_back(e.a);
    // 词表字典（D 段）：存进 words_，语言中枢切词用它，不再另读 vocab.txt
    for (const auto& w : bin.dict) words_.insert(w);
}

double Brain::edge(const std::string& a, const std::string& b) const {
    const auto it = pmi_.find(a);
    if (it == pmi_.end()) return 0.0;
    const auto jt = it->second.find(b);
    return jt == it->second.end() ? 0.0 : jt->second;
}
double Brain::rule(const std::string& a, const std::string& b) const {
    const auto it = ledger_.find(a);
    if (it == ledger_.end()) return 0.0;
    const auto jt = it->second.find(b);
    return jt == it->second.end() ? 0.0 : jt->second;
}

}  // namespace brain
}  // namespace xixi
