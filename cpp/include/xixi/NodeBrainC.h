// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  xixiC.h — 跨语言 C ABI（JNI / 任意语言可调）
//  所有返回的 char* 由库 malloc，调用方必须用 xixi_free_str 释放。
// ============================================================================
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) && defined(XIXI_BUILD_SHARED)
#define XIXI_EXPORT __declspec(dllexport)
#elif defined(_WIN32) && defined(XIXI_USE_SHARED)
#define XIXI_EXPORT __declspec(dllimport)
#else
#define XIXI_EXPORT
#endif

// 生命周期
XIXI_EXPORT void* xixi_new(uint32_t seed);
XIXI_EXPORT void  xixi_free(void* brain);

// 训练 / 知识
XIXI_EXPORT void   xixi_hear(void* brain, const char* sentence);
XIXI_EXPORT void   xixi_weld(void* brain, const char* a, const char* b, double w);
XIXI_EXPORT void   xixi_weld_causal(void* brain, const char* a, const char* b, double w);

// 认知（返回 malloc 字符串，用 xixi_free_str 释放）
XIXI_EXPORT char*  xixi_ask(void* brain, const char* question);   // 填空问答（语义联想）
XIXI_EXPORT char*  xixi_cloze(void* brain, const char* stem);     // 情景填空（回忆：整句库检索）
XIXI_EXPORT char*  xixi_think(void* brain, const char* start);    // 联想集合（空格分隔）

// 查询
XIXI_EXPORT double xixi_rule(void* brain, const char* a, const char* b);
XIXI_EXPORT double xixi_edge(void* brain, const char* a, const char* b);

// 存档
XIXI_EXPORT int    xixi_save(void* brain, const char* path);
XIXI_EXPORT int    xixi_load(void* brain, const char* path);

// 内存
XIXI_EXPORT void   xixi_free_str(char* s);

#ifdef __cplusplus
}
#endif
