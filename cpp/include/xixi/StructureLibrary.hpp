// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  StructureLibrary.hpp — 结构库（相当于语言的 BNF / 结构化存储）
//
//  设计（2026-12-04 用户定）：
//    结构是【给的】（像 C 的语法），词是【选的】（共现图里挑）——
//    兮兮不再"从共现里猜结构"。
//    句子结构 = 槽位序列：w:词性 = 词槽（要填词且词性要合）；
//                        l:字   = 字面槽（固定虚词，如 的/把/吗）。
//    加一行数据 = 加一个结构，不改代码。
//
//  工具只管存：认识就认出来；不认识的 → "未覆盖"，绝不判"错"。
//  判断（对错/好坏）归逻辑脑，不归工具。
// ============================================================================
#pragma once

#include <cstddef>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace xixi {
namespace talk {

class StructureLibrary {
public:
    struct Slot {
        char kind = 'w';        // 'w' 词槽 / 'l' 字面槽
        std::string req;        // 词槽要求的词性（名/动/形/副）
        std::string literal;    // 字面槽的固定虚词
    };
    struct Struct {
        std::string name;
        std::vector<Slot> slots;
    };

    // ---- 加载（文件都是 UTF-8，tab 分隔，# 开头是注释）----
    bool loadPos(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        std::string line;
        while (std::getline(f, line)) {
            trim(line);
            if (line.empty() || line[0] == '#') continue;
            const auto tab = line.find('\t');
            if (tab == std::string::npos) continue;
            pos_[line.substr(0, tab)] = line.substr(tab + 1);
        }
        return true;
    }

    bool loadStructs(const std::string& path) {
        std::ifstream f(path);
        if (!f) return false;
        std::string line;
        while (std::getline(f, line)) {
            trim(line);
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ss(line);
            Struct s;
            ss >> s.name;
            std::string tok;
            while (ss >> tok) {
                Slot slot;
                if (tok.rfind("w:", 0) == 0) {
                    slot.kind = 'w';
                    slot.req = tok.substr(2);
                } else if (tok.rfind("l:", 0) == 0) {
                    slot.kind = 'l';
                    slot.literal = tok.substr(2);
                } else {
                    continue;
                }
                s.slots.push_back(slot);
            }
            if (!s.name.empty() && !s.slots.empty()) lib_.push_back(s);
        }
        return true;
    }

    bool load(const std::string& structPath, const std::string& posPath) {
        const bool a = loadStructs(structPath);
        const bool b = loadPos(posPath);
        return a && b;
    }

    // ---- 查询 ----
    std::string posOf(const std::string& w) const {
        const auto it = pos_.find(w);
        return it == pos_.end() ? std::string("?") : it->second;
    }
    bool knows(const std::string& w) const { return pos_.count(w) > 0; }
    std::size_t structCount() const { return lib_.size(); }
    std::vector<std::string> names() const {
        std::vector<std::string> v;
        for (const auto& s : lib_) v.push_back(s.name);
        return v;
    }

    // ---- 生成：定结构 + 填词 ----
    //  槽位词性不符时，该槽渲染成 [词≠要求的词性]，直接暴露约束
    bool build(const std::string& name, const std::vector<std::string>& fills,
               std::string& out) const {
        for (const auto& s : lib_) {
            if (s.name != name) continue;
            std::size_t need = 0;
            for (const auto& sl : s.slots)
                if (sl.kind == 'w') ++need;
            if (fills.size() < need) return false;
            std::size_t k = 0;
            out.clear();
            for (const auto& slot : s.slots) {
                if (slot.kind == 'l') {
                    out += slot.literal;
                } else {
                    const std::string& w = fills[k];
                    if (posOf(w) != slot.req) {
                        out += "[" + w + "≠" + slot.req + "]";
                    } else {
                        out += w;
                    }
                    ++k;
                }
            }
            return true;
        }
        return false;
    }

    // ---- 认：这串词属于哪个结构（不认识 → "未覆盖"）----
    std::string match(const std::vector<std::string>& words) const {
        for (const auto& s : lib_) {
            if (words.size() != s.slots.size()) continue;
            bool ok = true;
            for (std::size_t i = 0; i < words.size() && ok; ++i) {
                const auto& slot = s.slots[i];
                if (slot.kind == 'l') {
                    if (words[i] != slot.literal) ok = false;
                } else if (posOf(words[i]) != slot.req) {
                    ok = false;
                }
            }
            if (ok) return s.name;
        }
        return "未覆盖";   // 工具不说"错"，只说"我不认识"
    }

private:
    static void trim(std::string& s) {
        while (!s.empty() && (s.back() == '\r' || s.back() == ' ' || s.back() == '\t'))
            s.pop_back();
    }

    std::unordered_map<std::string, std::string> pos_;
    std::vector<Struct> lib_;
};

}  // namespace talk
}  // namespace xixi
