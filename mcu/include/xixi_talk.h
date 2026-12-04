// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_talk.h — NodeTalk 语言中枢（MCU 纯 C 头文件版）
 *
 *  语言层掌握：字词表、问词（语气）、切词、意图（填空问答）。
 *  它 import 脑核（xixi_brain.h），把"话"切成"墨迹"喂脑核，再把联想组回话。
 *  脑核不认识切词/问词/语气——语言知识全在这一层。
 *
 *  用法：
 *      #define XIXI_MAX_RULES 512
 *      #include "xixi_talk.h"
 *      XIXI XIXI; xixi_init(&XIXI);
 *      xixi_hear(&XIXI, "猴子的尾巴长");
 *      char out[64]; xixi_ask(&XIXI, "今天吃什么", out, sizeof out);
 * ==========================================================================*/
#ifndef XIXI_TALK_H
#define XIXI_TALK_H

#include "xixi_brain.h"

/* ---------------- 问词（填空目标）与停用字 ---------------- */
static const char* XIXI_QW[] = {"什么", "谁", "哪", "怎么", "为什么", "哪儿"};
#define XIXI_QW_N 6

static const char* XIXI_SKIP[] = {"的", "了", "呢", "吧", "吗", "在", "和", "是",
                                "我", "你", "他", "她", "它", "不", "没", "这", "那"};

static int XIXI_SKIP_word(const char* w) {
    for (size_t i = 0; i < sizeof(XIXI_SKIP) / sizeof(XIXI_SKIP[0]); ++i)
        if (strcmp(w, XIXI_SKIP[i]) == 0) return 1;
    return 0;
}
static int XIXI_SKIP_char(const char* p) {
    char c[4] = {p[0], p[1], p[2], 0};
    return XIXI_SKIP_word(c);
}
static int xixi_match_word(const XIXI* b, const char* s, int len) {
    int best = 0;
    for (uint16_t i = 0; i < b->nwords; ++i) {
        const int wl = (int)strlen(b->words[i]);
        if (wl > best && wl <= len && memcmp(s, b->words[i], (size_t)wl) == 0) best = wl;
    }
    return best;
}

/* ---------------- 切词：问词优先 → 词表最长匹配 → 停用字跳过 → 2字窗 → 单字 ---------------- */
static int xixi_tokenize(const XIXI* b, const char* s, char toks[][XIXI_MAX_WLEN], int maxn) {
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
        if (wl == 0) wl = xixi_match_word(b, s + i, len - i);
        if (wl == 0 && XIXI_SKIP_char(s + i)) { i += 3; continue; }
        if (wl == 0) {
            if (len - i >= 6) { wl = 6; memcpy(w, s + i, 6); }
            else { wl = 3; memcpy(w, s + i, 3); }
        }
        if (!w[0] && wl) memcpy(w, s + i, (size_t)wl);
        if (!XIXI_SKIP_word(w)) {
            strncpy(toks[n], w, XIXI_MAX_WLEN - 1);
            toks[n][XIXI_MAX_WLEN - 1] = '\0';
            ++n;
        }
        i += wl;
    }
    return n;
}

/* ---------------- 训练：吃"话"（切词 → 脑核墨迹） ---------------- */
static void xixi_hear(XIXI* b, const char* sentence) {
    char toks[XIXI_MAX_WLEN][XIXI_MAX_WLEN];
    int n = xixi_tokenize(b, sentence, toks, XIXI_MAX_WLEN);
    char* ptr[XIXI_MAX_WLEN];
    for (int i = 0; i < n; ++i) ptr[i] = toks[i];
    xixi_hear_tokens(b, ptr, n);
    xixi_hear_episodic(b, sentence);   /* 情景记忆：整句痕迹（回忆用） */
}

/* ---------------- 问答：问词定目标 → 前词起点 → 最强出边填空 ---------------- */
static int xixi_ask(const XIXI* b, const char* question, char* out, int outsz) {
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
    if (best < 0) return -1;                        /* 不知道（不编） */
    return snprintf(out, outsz, "%s%s", toks[anchor], b->words[best]);
}

#endif /* XIXI_TALK_H */
