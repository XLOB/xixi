// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  Vectorizer.hpp — 向量（LanguageCenter 七零件之一）
//
//  设计（2026-12-04 用户定）：
//    一句话 = 一个小向量：从【主语】经过【谓语】走向【宾语】—— A → B → C，
//             表达一个"目的"。
//    一段话 = 多个小向量串成一个向量（段首中心句、段末总结句）。
//    一篇文章 = 总分：总是一个大向量，无数小向量聚合成大向量，
//               大向量还能继续合成大向量 —— 一种表示"目的"的方法。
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

// 向量：一条有方向的路径（A → B → C …），表达一个目的
struct Vector {
    std::vector<std::string> path;   // 经过的点（按顺序）
    double score = 0.0;              // 强度 = 路径上边的权重和
    bool valid() const { return path.size() >= 2; }
};

class Vectorizer {
public:
    using Edges = std::unordered_map<std::string, std::unordered_map<std::string, double>>;

    // ---- 句向量：从一串词里，沿有向边抽出最长的一条路径 ----
    Vector extract(const std::vector<std::string>& tokens, const Edges& edges) const {
        Vector best;
        const int steps = static_cast<int>(tokens.size());
        for (const auto& t : tokens) {
            Vector v = fromStart(t, edges, steps);
            int covered = 0;
            for (const auto& p : v.path)
                for (const auto& tk : tokens)
                    if (p == tk) { ++covered; break; }
            if (covered >= 2 &&
                (v.path.size() > best.path.size() ||
                 (v.path.size() == best.path.size() && v.score > best.score)))
                best = v;
        }
        return best;
    }

    // ---- 目的向量：从起点出发，沿最强的有向边走（A → B → C …）----
    //  maxSteps：还能走几步（默认 2 = 主语→谓语→宾语，三个点）
    //  minEdge ：边太弱就不跟（防止走进噪声链）
    Vector fromStart(const std::string& start, const Edges& edges,
                     int maxSteps = 2, double minEdge = 1.0) const {
        Vector v;
        if (start.empty()) return v;
        v.path.push_back(start);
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
            v.path.push_back(best);
            v.score += bw;
            visited.insert(best);
            cur = best;
        }
        return v;
    }

    // ---- 聚合：把小向量串成大向量（首尾相接、去重）----
    //  段向量 = 多个句向量聚合；篇向量 = 多个段向量聚合（递归）
    Vector aggregate(const std::vector<Vector>& parts) const {
        Vector big;
        std::unordered_set<std::string> seen;
        for (const auto& p : parts) {
            for (const auto& w : p.path)
                if (seen.insert(w).second) big.path.push_back(w);
            big.score += p.score;
        }
        return big;
    }

    // ---- 出句：把向量的路径渲染成一句话 ----
    std::string render(const Vector& v, const std::string& end = "。") const {
        if (v.path.empty()) return {};
        std::string s;
        for (const auto& w : v.path) s += w;
        return s + end;
    }
};

}  // namespace talk
}  // namespace xixi
