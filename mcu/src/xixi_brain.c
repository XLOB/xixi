// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_brain.c — xixi 脑核实现（概念级，配合 xixi_brain_lib.h）
 * ==========================================================================*/
#include "xixi_brain_lib.h"

#include <stdio.h>
#include <string.h>

void xixi_init(XIXI* b) { memset(b, 0, sizeof(XIXI)); }

int xixi_word(const XIXI* b, const char* w) {
    for (uint16_t i = 0; i < b->nwords; ++i)
        if (strcmp(b->words[i], w) == 0) return (int)i;
    return -1;
}
int xixi_add_word(XIXI* b, const char* w) {
    int i = xixi_word(b, w);
    if (i >= 0) return i;
    if (b->nwords >= XIXI_MAX_WORDS) return -1;
    strncpy(b->words[b->nwords], w, XIXI_MAX_WLEN - 1);
    b->words[b->nwords][XIXI_MAX_WLEN - 1] = '\0';
    return (int)b->nwords++;
}
int16_t xixi_rule_w(const XIXI* b, uint16_t a, uint16_t c) {
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == a && b->rb[i] == c) return b->rw[i];
    return 0;
}
void xixi_bump(XIXI* b, uint16_t a, uint16_t c, uint8_t forward) {
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == a && b->rb[i] == c) {
            if (b->rw[i] < 32000) b->rw[i] += 1;
            if (forward) b->rdir[i] |= 1;
            return;
        }
    if (b->nrules >= XIXI_MAX_RULES) return;
    b->ra[b->nrules] = a; b->rb[b->nrules] = c;
    b->rw[b->nrules] = 1; b->rdir[b->nrules] = forward ? 1 : 0;
    ++b->nrules;
}
void xixi_weld(XIXI* b, const char* a, const char* c, int16_t w) {
    int ia = xixi_add_word(b, a), ic = xixi_add_word(b, c);
    if (ia < 0 || ic < 0) return;
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == (uint16_t)ia && b->rb[i] == (uint16_t)ic) { b->rw[i] += w; return; }
    if (b->nrules >= XIXI_MAX_RULES) return;
    b->ra[b->nrules] = (uint16_t)ia; b->rb[b->nrules] = (uint16_t)ic;
    b->rw[b->nrules] = w; b->rdir[b->nrules] = 0;
    ++b->nrules;
}
void xixi_penalty(XIXI* b, const char* a, const char* c, int16_t p) {
    int ia = xixi_word(b, a), ic = xixi_word(b, c);
    if (ia < 0 || ic < 0) return;
    for (uint16_t i = 0; i < b->nrules; ++i)
        if (b->ra[i] == (uint16_t)ia && b->rb[i] == (uint16_t)ic) { b->rw[i] -= p; return; }
}
void xixi_hear_tokens(XIXI* b, char* const* toks, int n) {
    int idx[XIXI_MAX_WLEN];
    for (int i = 0; i < n; ++i) idx[i] = xixi_add_word(b, toks[i]);
    for (int i = 0; i < n - 1; ++i) {
        if (idx[i] < 0 || idx[i + 1] < 0) continue;
        xixi_bump(b, (uint16_t)idx[i], (uint16_t)idx[i + 1], 1);
        xixi_bump(b, (uint16_t)idx[i + 1], (uint16_t)idx[i], 0);
    }
}
void xixi_hear_episodic(XIXI* b, const char* sentence) {
    if (!sentence || !*sentence || b->neps >= XIXI_MAX_EP) return;
    strncpy(b->episodes[b->neps], sentence, XIXI_MAX_ELEN - 1);
    b->episodes[b->neps][XIXI_MAX_ELEN - 1] = '\0';
    ++b->neps;
}
int xixi_recall(const XIXI* b, const char* stem, char* out, int outsz) {
    const char* lp = strstr(stem, "\xEF\xBC\x88");
    if (!lp) return -1;
    const char* rp = strstr(lp + 3, "\xEF\xBC\x89");
    if (!rp) return -1;
    char left[XIXI_MAX_ELEN], right[XIXI_MAX_ELEN];
    size_t llen = (size_t)(lp - stem);
    if (llen >= sizeof(left)) return -1;
    memcpy(left, stem, llen); left[llen] = '\0';
    strncpy(right, rp + 3, sizeof(right) - 1); right[sizeof(right) - 1] = '\0';
    for (uint16_t i = 0; i < b->neps; ++i) {
        const char* cs = b->episodes[i];
        if (left[0] == '\0') {
            const char* hit = strstr(cs, right);
            if (hit && (size_t)(hit - cs) < (size_t)outsz) {
                size_t n = (size_t)(hit - cs);
                memcpy(out, cs, n); out[n] = '\0'; return (int)n;
            }
        } else if (right[0] == '\0') {
            const char* hit = strstr(cs, left);
            if (hit) {
                strncpy(out, hit + strlen(left), outsz - 1); out[outsz - 1] = '\0';
                return (int)strlen(out);
            }
        } else {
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
int xixi_think(const XIXI* b, const char* start, char* out, int outsz) {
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
int xixi_serialize(const XIXI* b, char* buf, int bufsz) {
    int off = 0;
    memcpy(buf + off, &b->nwords, 2); off += 2;
    for (uint16_t i = 0; i < b->nwords; ++i) {
        int l = (int)strlen(b->words[i]) + 1;
        if (off + l > bufsz) return -1;
        memcpy(buf + off, b->words[i], l); off += l;
    }
    memcpy(buf + off, &b->nrules, 2); off += 2;
    for (uint16_t i = 0; i < b->nrules; ++i) {
        if (off + 6 > bufsz) return -1;
        memcpy(buf + off, &b->ra[i], 2); off += 2;
        memcpy(buf + off, &b->rb[i], 2); off += 2;
        memcpy(buf + off, &b->rw[i], 2); off += 2;
    }
    memcpy(buf + off, &b->neps, 2); off += 2;         /* 情景记忆整句 */
    for (uint16_t i = 0; i < b->neps; ++i) {
        int l = (int)strlen(b->episodes[i]) + 1;
        if (off + l > bufsz) return -1;
        memcpy(buf + off, b->episodes[i], l); off += l;
    }
    return off;
}
int xixi_deserialize(XIXI* b, const char* buf, int len) {
    xixi_init(b);
    int off = 0;
    if (off + 2 > len) return 0;
    memcpy(&b->nwords, buf + off, 2); off += 2;
    for (uint16_t i = 0; i < b->nwords; ++i) {
        int l = 0;
        while (off + l < len && buf[off + l] != '\0') ++l;
        if (l == 0 || l >= XIXI_MAX_WLEN) return 0;
        memcpy(b->words[i], buf + off, l + 1);
        off += l + 1;
    }
    if (off + 2 > len) return 0;
    memcpy(&b->nrules, buf + off, 2); off += 2;
    for (uint16_t i = 0; i < b->nrules; ++i) {
        if (off + 6 > len) return 0;
        memcpy(&b->ra[i], buf + off, 2); off += 2;
        memcpy(&b->rb[i], buf + off, 2); off += 2;
        memcpy(&b->rw[i], buf + off, 2); off += 2;
    }
    if (off + 2 > len) return 0;
    memcpy(&b->neps, buf + off, 2); off += 2;         /* 情景记忆整句 */
    for (uint16_t i = 0; i < b->neps; ++i) {
        int l = 0;
        while (off + l < len && buf[off + l] != '\0') ++l;
        if (l == 0 || l >= XIXI_MAX_ELEN) return 0;
        memcpy(b->episodes[i], buf + off, l + 1);
        off += l + 1;
    }
    return 1;
}
