// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  Vectorizer.hpp — 向量（LanguageCenter 七零件之一）
//
//  设计（2026-12-04 用户定）：
//    一句话   = 一个小向量：主语 → 谓语 → 宾语（A 经 B 到 C），表达一个"目的"
//    一段话   = 好多个小向量拼成一个大向量
//    一篇文章 = 好多个大向量拼成一个更大的向量（递归，可一直往上）
//
//  聚合的规矩：大向量的【起点 = 首向量的起点】、【终点 = 末向量的终点】，
//              中间装着下级向量（parts）。
//
//  解耦：只吃"有向边表"，不认识脑核。
// ============================================================================
#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace xixi {
namespace talk {

// 向量：A 经 B 到 C，表达一个目的。
//   叶子向量：A/B/C 是词。
//   聚合向量：parts 非空 —— 由下级向量拼成，还可以再被拼成更大的。
struct Vector {
    std::string from;              // A 起点
    std::string via;               // B 经过（可空）
    std::string to;                // C 终点
    std::vector<Vector> parts;     // 下级向量（空 = 叶子）

    bool leaf() const { return parts.empty(); }
    bool valid() const { return !from.empty() && !to.empty(); }
    std::size_t depth() const {              // 递归深度：叶子=1
        std::size_t d = 1;
        for (const auto& p : parts) {
            const std::size_t pd = p.depth() + 1;
            if (pd > d) d = pd;
        }
        return d;
    }
};

class Vectorizer {
public:
    using Edges = std::unordered_map<std::string, std::unordered_map<std::string, double>>;

    // ---- 句向量：从起点沿有向边走 A → B → C ----
    Vector fromStart(const std::string& start, const Edges& edges,
                     int maxSteps = 2, double minEdge = 1.0) const {
        Vector v;
        if (start.empty()) return v;
        std::vector<std::string> path{start};
        std::unordered_set<std::string> visited{start};
        std::string cur = start;
        for (int i = 0; i < maxSteps; ++i) {
            const auto it = edges.find(cur);
            if (it == edges.end()) break;
            std::string best;
            double bw = 0.0;
            for (const auto& kv : it->second) {
                if (visited.count(kv.first)) continue;
                if (kv.second >= minEdge && kv.second > bw) { bw = kv.second; best = kv.first; }
            }
            if (best.empty()) break;
            path.push_back(best);
            visited.insert(best);
            cur = best;
        }
        v.from = path.front();
        if (path.size() >= 2) v.to = path.back();   // 只有一个点 → 不成向量（invalid）
        if (path.size() >= 3) v.via = path[1];
        return v;
    }

    // ---- 句向量提取：从一串词里抽最长的路径 ----
    Vector extract(const std::vector<std::string>& tokens, const Edges& edges) const {
        Vector best;
        const int steps = static_cast<int>(tokens.size());
        for (const auto& t : tokens) {
            Vector v = fromStart(t, edges, steps, 1.0);
            if (!v.valid()) continue;
            int covered = 0;
            for (const auto& tk : tokens)
                if (tk == v.from || tk == v.via || tk == v.to) ++covered;
            if (covered < 2) continue;
            const std::size_t len = v.via.empty() ? 2 : 3;
            const std::size_t blen = best.valid() ? (best.via.empty() ? 2 : 3) : 0;
            if (len > blen) best = v;
        }
        return best;
    }

    // ---- 聚合：好多个向量 → 一个大向量（起点=首，终点=末，中间装下级）----
    //   段 = aggregate(句向量们)；篇 = aggregate(段向量们)；可以继续往上
    Vector aggregate(const std::vector<Vector>& parts) const {
        Vector big;
        if (parts.empty()) return big;
        big.from = parts.front().from;
        big.to = parts.back().to;
        big.parts = parts;
        return big;
    }

    // ---- 渲染：叶子 = A+B+C；聚合 = 下级依次渲染 ----
    std::string render(const Vector& v, const std::string& end = "。") const {
        if (v.leaf()) {
            if (v.from.empty()) return {};
            return v.from + v.via + v.to + end;
        }
        std::string s;
        for (const auto& p : v.parts) s += render(p, end);
        return s;
    }

    // ---- 报目的：这条向量"从哪到哪"（每一层都能报出来）----
    std::string purpose(const Vector& v) const {
        return v.from + "→" + (v.via.empty() ? std::string() : v.via + "→") + v.to;
    }
};

}  // namespace talk
}  // namespace xixi
