// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_brain_lib.h — xixi 脑核声明头（配合 xixi_brain.c 链接，概念级）
 * ==========================================================================*/
#ifndef XIXI_BRAIN_LIB_H
#define XIXI_BRAIN_LIB_H

#include <stdint.h>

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
#define XIXI_MAX_EP 256
#endif
#ifndef XIXI_MAX_ELEN
#define XIXI_MAX_ELEN 64
#endif

typedef struct {
    char     words[XIXI_MAX_WORDS][XIXI_MAX_WLEN];
    uint16_t nwords;
    uint16_t ra[XIXI_MAX_RULES];
    uint16_t rb[XIXI_MAX_RULES];
    int16_t  rw[XIXI_MAX_RULES];
    uint8_t  rdir[XIXI_MAX_RULES];
    uint16_t nrules;
    char     episodes[XIXI_MAX_EP][XIXI_MAX_ELEN];
    uint16_t neps;
} XIXI;

void   xixi_init(XIXI* b);
int    xixi_word(const XIXI* b, const char* w);
int    xixi_add_word(XIXI* b, const char* w);
int16_t xixi_rule_w(const XIXI* b, uint16_t a, uint16_t c);
void   xixi_bump(XIXI* b, uint16_t a, uint16_t c, uint8_t forward);
void   xixi_weld(XIXI* b, const char* a, const char* c, int16_t w);
void   xixi_penalty(XIXI* b, const char* a, const char* c, int16_t p);
void   xixi_hear_tokens(XIXI* b, char* const* toks, int n);
void   xixi_hear_episodic(XIXI* b, const char* sentence);
int    xixi_recall(const XIXI* b, const char* stem, char* out, int outsz);
int    xixi_think(const XIXI* b, const char* start, char* out, int outsz);
int    xixi_serialize(const XIXI* b, char* buf, int bufsz);
int    xixi_deserialize(XIXI* b, const char* buf, int len);

#endif /* XIXI_BRAIN_LIB_H */
