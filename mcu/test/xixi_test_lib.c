// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* mcu_test_lib.c — 验证 .c 实现版（xixi_mcu_lib.h + xixi_mcu.c） */
#include "xixi_talk_lib.h"
#include <stdio.h>
#include <string.h>

static int fails = 0;
static void expect(const char* got, const char* want, const char* what) {
    const int ok = got && want && strstr(got, want) != NULL;
    if (!ok) ++fails;
    printf("%s %-12s got=%-12s want=%s\n", ok ? "[OK]" : "[XX]", what, got ? got : "(null)", want);
}

int main(void) {
    XIXI b;
    xixi_init(&b);

    xixi_hear(&b, "猴子的尾巴长");
    xixi_hear(&b, "小鸡画竹叶");
    xixi_hear(&b, "青蛙为什么没参加他在洞里睡着了");
    xixi_weld(&b, "吃", "鱼", 5);
    xixi_weld(&b, "怕", "僵尸", 5);
    xixi_weld(&b, "小鸡", "竹叶", 5);
    xixi_weld(&b, "画", "竹叶", 5);

    char out[64];
    out[0] = 0; xixi_ask(&b, "今天吃什么", out, sizeof out); expect(out, "吃", "今天吃什么");
    out[0] = 0; xixi_ask(&b, "他怕什么", out, sizeof out);   expect(out, "怕僵尸", "他怕什么");
    out[0] = 0; xixi_ask(&b, "小鸡画什么", out, sizeof out); expect(out, "竹叶", "小鸡画什么");

    /* 存档往返（调用方缓冲） */
    char buf[4096];
    int n = xixi_serialize(&b, buf, sizeof buf);
    XIXI b2;
    int ok = xixi_deserialize(&b2, buf, n);
    printf("%s 存档往返: %d 字节, 恢复=%d, 词=%d 规律=%d\n",
           ok ? "[OK]" : "[XX]", n, ok, b2.nwords, b2.nrules);
    if (!ok) ++fails;

    out[0] = 0; xixi_ask(&b2, "他怕什么", out, sizeof out); expect(out, "怕僵尸", "加载后问答");

    printf("\n=== 判决：%s（失败 %d 项）===\n", fails == 0 ? "全过" : "有失败", fails);
    return fails == 0 ? 0 : 1;
}
