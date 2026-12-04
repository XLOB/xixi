// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  main_c.c — 纯 C 调用测试：证明跨语言 ABI 可用（不用 C++ 也能调）
// ============================================================================
#include "xixi/NodeBrainC.h"

#include <stdio.h>
#include <string.h>

static int check(const char* got, const char* want) {
    const int ok = strstr(got, want) != NULL;
    printf("%s %s → %s\n", ok ? "[OK]" : "[XX]", want, got);
    return ok;
}

int main(void) {
    void* b = xixi_new(7);

    xixi_hear(b, "猴子的尾巴长。");
    xixi_hear(b, "小鸡画竹叶，小狗画梅花。");
    xixi_hear(b, "雪孩子为什么化了？火把他化了。");
    xixi_hear(b, "青蛙为什么没参加？他在洞里睡着了。");

    xixi_weld(b, "吃", "鱼", 5.0);
    xixi_weld(b, "吃", "面条", 5.0);
    xixi_weld(b, "猴子", "长", 5.0);
    xixi_weld(b, "怕", "僵尸", 5.0);
    xixi_weld(b, "小鸡", "竹叶", 5.0); xixi_weld(b, "画", "竹叶", 5.0); xixi_weld(b, "小鸡", "画", 4.0);
    xixi_weld_causal(b, "火", "化", 10.0);
    xixi_weld_causal(b, "青蛙", "睡觉", 10.0);

    int ok = 0;
    char* a = xixi_ask(b, "今天吃什么？");    ok += check(a, "吃");   xixi_free_str(a);
    a = xixi_ask(b, "谁的尾巴长？");           ok += check(a, "猴子"); xixi_free_str(a);
    a = xixi_ask(b, "小鸡画什么？");           ok += check(a, "竹叶"); xixi_free_str(a);
    a = xixi_think(b, "吃");                  printf("联想: %s\n", a); xixi_free_str(a);

    printf("规则(吃,鱼)=%.1f  因果(火,化)=%.1f\n",
           xixi_rule(b, "吃", "鱼"), xixi_edge(b, "火", "化"));

    xixi_save(b, "c_export.tsv");

    void* b2 = xixi_new(0);
    xixi_load(b2, "c_export.tsv");
    a = xixi_ask(b2, "他怕什么？");            ok += check(a, "怕");   xixi_free_str(a);
    xixi_free(b2);
    xixi_free(b);

    printf("\nC ABI 判决: %d/4\n", ok);
    return ok == 4 ? 0 : 1;
}
