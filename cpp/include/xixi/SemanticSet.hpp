// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  SemanticSet.hpp — 语义集合（位掩码）
//
//  设计（2026-12-04 用户定）：大集合套小集合，维恩图 + 容斥原理。
//    集合 = 一位（enum Bit）
//    一个词 = 一个 bitmask（可属多个集合，如 鱼 = 活物 | 食物）
//    ∈ = 位与；∩ = AND；∪ = OR；容斥 = popcount
//
//  这是一个"小工具"，header-only，解耦：只认"词 → 位掩码"，不认识脑核。
// ============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace xixi {
namespace sem {

// 集合位（大集合下的语义类；需要新类就加一位）
enum Bit : uint32_t {
    活物   = 1u << 0,
    食物   = 1u << 1,
    可见物 = 1u << 2,
    地点   = 1u << 3,
    时间   = 1u << 4,
    事件   = 1u << 5,
    声音   = 1u << 6,
    数量   = 1u << 7,
    代词   = 1u << 8,
    语气   = 1u << 9,
};

class 词典 {
public:
    // 教：给词"加上"若干类（同词可多次教，位 OR 累加）
    void 教(const std::string& w, uint32_t bits) { m_[w] |= bits; }

    uint32_t 类(const std::string& w) const {
        const auto it = m_.find(w);
        return it == m_.end() ? 0u : it->second;
    }
    // ∈ 测试
    bool 是(const std::string& w, uint32_t bit) const { return 类(w) & bit; }
    // 属于 mask 里所有类（交集）
    bool 都是(const std::string& w, uint32_t mask) const { return (类(w) & mask) == mask; }
    // 一个词属几类（popcount）
    int 属几类(const std::string& w) const { return __builtin_popcount(类(w)); }

    // 容斥：|A∪B| = |A| + |B| − |A∩B|（数词）
    void 统计(uint32_t a, uint32_t b, int& ca, int& cb, int& cab) const {
        ca = cb = cab = 0;
        for (const auto& kv : m_) {
            if (kv.second & a) ca++;
            if (kv.second & b) cb++;
            if ((kv.second & a) && (kv.second & b)) cab++;
        }
    }

    std::size_t 大小() const { return m_.size(); }

private:
    std::unordered_map<std::string, uint32_t> m_;
};

}  // namespace sem
}  // namespace xixi
