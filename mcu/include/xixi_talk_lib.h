// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  xixi_talk_lib.h — NodeTalk 语言中枢声明头（配合 xixi_talk.c 链接）
 *  语言层 import 脑核（xixi_brain_lib.h）。
 * ==========================================================================*/
#ifndef XIXI_TALK_LIB_H
#define XIXI_TALK_LIB_H

#include "xixi_brain_lib.h"

int  xixi_tokenize(const XIXI* b, const char* s, char toks[][XIXI_MAX_WLEN], int maxn);
void xixi_hear(XIXI* b, const char* sentence);
int  xixi_ask(const XIXI* b, const char* question, char* out, int outsz);

#endif /* XIXI_TALK_LIB_H */
