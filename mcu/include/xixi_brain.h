// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_brain.h — xixi 脑核（MCU 纯 C 头文件版，概念级）
 *
 *  脑只认"墨迹"（概念序列），不碰语言。零 malloc、全定长、inline static。
 *  语言中枢（xixi_talk.h）import 本文件，把话切成概念喂进来。
 *
 *  用法：
 *      #define XIXI_MAX_RULES 512
 *      #define XIXI_MAX_WORDS 256
 *      #include "xixi_brain.h"
 *      XIXI XIXI; xixi_init(&XIXI);
 *      char* toks[] = {"猴子","尾巴","长"};          // 墨迹（任何感官产出）
 *      xixi_hear_tokens(&XIXI, toks, 3);
 *      xixi_weld(&XIXI, "吃", "鱼", 5);
 *      char out[64]; xixi_think(&XIXI, "吃", out, sizeof out);
 * ==========================================================================*/
#ifndef XIXI_BRAIN_H
#define XIXI_BRAIN_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---------------- 配置宏（include 前可覆盖） ---------------- */
#ifndef XIXI_MAX_WORDS
#define XIXI_MAX_WORDS 256
#endif
#ifndef XIXI_MAX_RULES
#define XIXI_MAX_RULES 512
#endif
#ifndef XIXI_MAX_WLEN
#define XIXI_MAX_WLEN 12
#endif
#ifndef XIXI_MAX_EP
#define XIXI_MAX_EP 256      /* 情景记忆：最多整句条数 */
#endif
#ifndef XIXI_MAX_ELEN
#define XIXI_MAX_ELEN 64     /* 情景记忆：单句最长字节 */
#endif

typedef struct {
    char     words[XIXI_MAX_WORDS][XIXI_MAX_WLEN];
    uint16_t nwords;
    uint16_t ra[XIXI_MAX_RULES];
    uint16_t rb[XIXI_MAX_RULES];
    int16_t  rw[XIXI_MAX_RULES];   /* 存活值：共现 + 先天弧 */
    uint8_t  rdir[XIXI_MAX_RULES]; /* bit0 = a 在 b 前（因果位） */
    uint16_t nrules;
    char     episodes[XIXI_MAX_EP][XIXI_MAX_ELEN];  /* 情景记忆：整句痕迹 */
    uint16_t neps;
} XIXI;

/* ---------------- 生命周期 ---------------- */
static void xixi_init(XIXI* b) { memset(b, 0, sizeof(XIXI)); }

/* ---------------- 词表 ---------------- */
static int xixi_word(const XIXI* b, const char* w) {
    for (uint16_t i = 0; i < b->nwords; ++i)
        if (strcmp(b->words[i], w) == 0) return (int)i;
    return -1;
}
static int xixi_add_word(XIXI* b, const char* w) {
    int i = xixi_word(b, w);
    if (i >= 0) return i;
    if (b->nwords >= XIXI_MAX_WORDS) return -1;
    strncpy(b->words[b->nwords], w, XIXI_MAX_WLEN - 1);
    b->words[b->nwords][XIXI_MAX_WLEN - 1] = '\0';
    return (int)b->nwords++;
}

/* ---------------- 边（规律） ---------------- */
static int16_t xixi_rule_w(const XIXI* b, uint16_t a, uint16_t c) {
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == a && b->rb[i] == c) return b->rw[i];
    return 0;
}
static void xixi_bump(XIXI* b, uint16_t a, uint16_t c, uint8_t forward) {
    for (uint16_t i = 0; i < b->nrules; ++i) {
        if (b->ra[i] == a && b->rb[i] == c) {
            if (b->rw[i] < 32000) b->rw[i] += 1;
            if (forward) b->rdir[i] |= 1;
            return;
        }
    }
    if (b->nrules >= XIXI_MAX_RULES) return;
    b->ra[b->nrules] = a; b->rb[b->nrules] = c;
    b->rw[b->nrules] = 1; b->rdir[b->nrules] = forward ? 1 : 0;
    ++b->nrules;
}
static void xixi_weld(XIXI* b, const char* a, const char* c, int16_t w) {
    int ia = xixi_add_word(b, a), ic = xixi_add_word(b, c);
    if (ia < 0 || ic < 0) return;
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == (uint16_t)ia && b->rb[i] == (uint16_t)ic) { b->rw[i] += w; return; }
    if (b->nrules >= XIXI_MAX_RULES) return;
    b->ra[b->nrules] = (uint16_t)ia; b->rb[b->nrules] = (uint16_t)ic;
    b->rw[b->nrules] = w; b->rdir[b->nrules] = 0;
    ++b->nrules;
}
static void xixi_penalty(XIXI* b, const char* a, const char* c, int16_t p) {
    int ia = xixi_word(b, a), ic = xixi_word(b, c);
    if (ia < 0 || ic < 0) return;
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == (uint16_t)ia && b->rb[i] == (uint16_t)ic) { b->rw[i] -= p; return; }
}

/* ---------------- 情景记忆：整句痕迹（回忆 ≠ 联想） ---------------- */
static void xixi_hear_episodic(XIXI* b, const char* sentence) {
    if (!sentence || !*sentence || b->neps >= XIXI_MAX_EP) return;
    strncpy(b->episodes[b->neps], sentence, XIXI_MAX_ELEN - 1);
    b->episodes[b->neps][XIXI_MAX_ELEN - 1] = '\0';
    ++b->neps;
}
static int xixi_recall(const XIXI* b, const char* stem, char* out, int outsz) {
    const char* lp = strstr(stem, "\xEF\xBC\x88");          /* （ */
    if (!lp) return -1;
    const char* rp = strstr(lp + 3, "\xEF\xBC\x89");        /* ） */
    if (!rp) return -1;
    char left[XIXI_MAX_ELEN], right[XIXI_MAX_ELEN];
    size_t llen = (size_t)(lp - stem);
    if (llen >= sizeof(left)) return -1;
    memcpy(left, stem, llen); left[llen] = '\0';
    strncpy(right, rp + 3, sizeof(right) - 1); right[sizeof(right) - 1] = '\0';
    for (uint16_t i = 0; i < b->neps; ++i) {
        const char* cs = b->episodes[i];
        if (left[0] == '\0') {                    /* 空在句首 */
            const char* hit = strstr(cs, right);
            if (hit && (size_t)(hit - cs) < (size_t)outsz) {
                size_t n = (size_t)(hit - cs);
                memcpy(out, cs, n); out[n] = '\0'; return (int)n;
            }
        } else if (right[0] == '\0') {            /* 空在句尾 */
            const char* hit = strstr(cs, left);
            if (hit) {
                strncpy(out, hit + strlen(left), outsz - 1); out[outsz - 1] = '\0';
                return (int)strlen(out);
            }
        } else {                                   /* 空在中 */
            const char* li = strstr(cs, left);
            if (li) {
                const char* ri = strstr(li + strlen(left), right);
                if (ri) {
                    size_t n = (size_t)(ri - (li + strlen(left)));
                    if (n < (size_t)outsz) {
                        memcpy(out, li + strlen(left), n); out[n] = '\0'; return (int)n;
                    }
                }
            }
        }
    }
    return -1;
}

/* ---------------- 训练：墨迹入口（任何感官喂词序列） ---------------- */
static void xixi_hear_tokens(XIXI* b, char* const* toks, int n) {
    int idx[XIXI_MAX_WLEN];
    for (int i = 0; i < n; ++i) idx[i] = xixi_add_word(b, toks[i]);
    for (int i = 0; i < n - 1; ++i) {
        if (idx[i] < 0 || idx[i + 1] < 0) continue;
        xixi_bump(b, (uint16_t)idx[i], (uint16_t)idx[i + 1], 1);
        xixi_bump(b, (uint16_t)idx[i + 1], (uint16_t)idx[i], 0);
    }
}

/* ---------------- 联想：最强边走（导虫，无 malloc） ---------------- */
static int xixi_think(const XIXI* b, const char* start, char* out, int outsz) {
    int cur = xixi_word(b, start);
    if (cur < 0) return -1;
    int olen = 0;
    for (int step = 0; step < 4 && olen < outsz - 8; ++step) {
        int best = -1, bestw = 0;
        for (uint16_t i = 0; i < b->nrules; ++i)
            if (b->ra[i] == (uint16_t)cur && b->rw[i] > bestw) { bestw = b->rw[i]; best = b->rb[i]; }
        if (best < 0) break;
        olen += snprintf(out + olen, outsz - olen, "%s%s", olen ? " " : "", b->words[best]);
        cur = best;
    }
    return olen;
}

#endif /* XIXI_BRAIN_H */
