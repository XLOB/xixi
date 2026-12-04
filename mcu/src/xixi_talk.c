// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_talk.c — NodeTalk 语言中枢实现：切词 / 语气 / 意图(填空)，全在语言层。
 *  调脑核（xixi_brain_lib.h）。
 * ==========================================================================*/
#include "xixi_talk_lib.h"

#include <stdio.h>
#include <string.h>

static const char* XIXI_QW[] = {"什么", "谁", "哪", "怎么", "为什么", "哪儿"};
#define XIXI_QW_N 6

static const char* XIXI_SKIP[] = {"的", "了", "呢", "吧", "吗", "在", "和", "是",
                                "我", "你", "他", "她", "它", "不", "没", "这", "那"};

static int skip_word(const char* w) {
    for (size_t i = 0; i < sizeof(XIXI_SKIP) / sizeof(XIXI_SKIP[0]); ++i)
        if (strcmp(w, XIXI_SKIP[i]) == 0) return 1;
    return 0;
}
static int skip_char(const char* p) {
    char c[4] = {p[0], p[1], p[2], 0};
    return skip_word(c);
}
static int match_word(const XIXI* b, const char* s, int len) {
    int best = 0;
    for (uint16_t i = 0; i < b->nwords; ++i) {
        const int wl = (int)strlen(b->words[i]);
        if (wl > best && wl <= len && memcmp(s, b->words[i], (size_t)wl) == 0) best = wl;
    }
    return best;
}

int xixi_tokenize(const XIXI* b, const char* s, char toks[][XIXI_MAX_WLEN], int maxn) {
    int n = 0;
    const int len = (int)strlen(s);
    int i = 0;
    while (i + 2 < len && n < maxn) {
        if ((uint8_t)s[i] < 0x80) { ++i; continue; }
        char w[XIXI_MAX_WLEN] = {0};
        int wl = 0;
        for (int q = 0; q < XIXI_QW_N; ++q) {
            const int ql = (int)strlen(XIXI_QW[q]);
            if (i + ql <= len && memcmp(s + i, XIXI_QW[q], ql) == 0) { wl = ql; memcpy(w, XIXI_QW[q], ql); break; }
        }
        if (wl == 0) wl = match_word(b, s + i, len - i);
        if (wl == 0 && skip_char(s + i)) { i += 3; continue; }
        if (wl == 0) {
            if (len - i >= 6) { wl = 6; memcpy(w, s + i, 6); }
            else { wl = 3; memcpy(w, s + i, 3); }
        }
        if (!w[0] && wl) memcpy(w, s + i, (size_t)wl);
        if (!skip_word(w)) {
            strncpy(toks[n], w, XIXI_MAX_WLEN - 1);
            toks[n][XIXI_MAX_WLEN - 1] = '\0';
            ++n;
        }
        i += wl;
    }
    return n;
}

void xixi_hear(XIXI* b, const char* sentence) {
    char toks[XIXI_MAX_WLEN][XIXI_MAX_WLEN];
    int n = xixi_tokenize(b, sentence, toks, XIXI_MAX_WLEN);
    char* ptr[XIXI_MAX_WLEN];
    for (int i = 0; i < n; ++i) ptr[i] = toks[i];
    xixi_hear_tokens(b, ptr, n);
    xixi_hear_episodic(b, sentence);   /* 情景记忆：整句痕迹 */
}

int xixi_ask(const XIXI* b, const char* question, char* out, int outsz) {
    char toks[XIXI_MAX_WLEN][XIXI_MAX_WLEN];
    int n = xixi_tokenize(b, question, toks, XIXI_MAX_WLEN);
    int qi = -1;
    for (int i = 0; i < n; ++i)
        for (int q = 0; q < XIXI_QW_N; ++q)
            if (strcmp(toks[i], XIXI_QW[q]) == 0) { qi = i; break; }
    if (qi < 0) return (n > 0) ? xixi_think(b, toks[n - 1], out, outsz) : -1;
    int anchor = qi > 0 ? qi - 1 : (qi + 1 < n ? qi + 1 : -1);
    if (anchor < 0) return -1;
    int a = xixi_word(b, toks[anchor]);
    if (a < 0) return -1;
    int best = -1, bestw = 0;
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == (uint16_t)a && b->rw[i] > bestw) { bestw = b->rw[i]; best = b->rb[i]; }
    if (best < 0) return -1;
    return snprintf(out, outsz, "%s%s", toks[anchor], b->words[best]);
}
