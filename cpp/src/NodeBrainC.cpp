// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  xixiC.cpp — C ABI 实现：薄封装，把"语言中枢 + 脑核"藏在 void* 后面。
//  对外就是"会聊天的脑"：xixi_ask/xixi_hear/xixi_think 走语言层，xixi_rule/xixi_edge 直达脑核。
// ============================================================================
#include "xixi/NodeBrainC.h"
#include "xixi/LanguageCenter.hpp"

#include <cstdlib>
#include <cstring>

namespace {
inline xixi::talk::LanguageCenter* T(void* p) { return static_cast<xixi::talk::LanguageCenter*>(p); }
char* dup(const std::string& s) {
    char* p = static_cast<char*>(std::malloc(s.size() + 1));
    if (p) { std::memcpy(p, s.c_str(), s.size() + 1); }
    return p;
}
}  // namespace

void* xixi_new(uint32_t seed) {
    return new xixi::talk::LanguageCenter(seed);
}

void xixi_free(void* brain) {
    delete T(brain);
}

void xixi_hear(void* brain, const char* sentence) {
    T(brain)->hear(sentence ? sentence : "");
}

void xixi_weld(void* brain, const char* a, const char* b, double w) {
    T(brain)->weld(a ? a : "", b ? b : "", w);
}

void xixi_weld_causal(void* brain, const char* a, const char* b, double w) {
    T(brain)->weldCausal(a ? a : "", b ? b : "", w);
}

char* xixi_ask(void* brain, const char* question) {
    return dup(T(brain)->ask(question ? question : ""));
}

char* xixi_cloze(void* brain, const char* stem) {
    return dup(T(brain)->cloze(stem ? stem : ""));
}

char* xixi_think(void* brain, const char* start) {
    const auto pool = T(brain)->think(start ? start : "");
    std::string out;
    for (const auto& p : pool) { out += p; out += " "; }
    return dup(out);
}

double xixi_rule(void* brain, const char* a, const char* b) {
    return T(brain)->brain().rule(a ? a : "", b ? b : "");
}

double xixi_edge(void* brain, const char* a, const char* b) {
    return T(brain)->brain().edge(a ? a : "", b ? b : "");
}

int xixi_save(void* brain, const char* path) {
    try {
        T(brain)->save(path ? path : "brain.tsv");
        return 1;
    } catch (...) { return 0; }
}

int xixi_load(void* brain, const char* path) {
    try {
        T(brain)->load(path ? path : "brain.tsv");
        return 1;
    } catch (...) { return 0; }
}

void xixi_free_str(char* s) {
    std::free(s);
}
