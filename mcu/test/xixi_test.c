// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

/* ============================================================================
 *  mcu_test.c — xixi_mcu.h 纯 C 头文件版验证（gcc -std=c11，零 C++）
 * ==========================================================================*/
#include "xixi_talk.h"

static int fails = 0;
static void expect(const char* got, const char* want, const char* what) {
    const int ok = got && want && strstr(got, want) != NULL;
    if (!ok) ++fails;
    printf("%s %-12s got=%-12s want=%s\n", ok ? "[OK]" : "[XX]", what, got ? got : "(null)", want);
}

int main(void) {
    XIXI XIXI;
    xixi_init(&XIXI);

    /* 训练：听句子（墨迹入口，任何感官都能喂） */
    xixi_hear(&XIXI, "猴子的尾巴长");
    xixi_hear(&XIXI, "兔子的尾巴短");
    xixi_hear(&XIXI, "小鸡画竹叶");
    xixi_hear(&XIXI, "雪孩子为什么化了火把他化了");
    xixi_hear(&XIXI, "青蛙为什么没参加他在洞里睡着了");

    /* 先天弧（人当真理） */
    xixi_weld(&XIXI, "吃", "鱼", 5);
    xixi_weld(&XIXI, "吃", "面条", 5);
    xixi_weld(&XIXI, "怕", "僵尸", 5);
    xixi_weld(&XIXI, "小鸡", "竹叶", 5);
    xixi_weld(&XIXI, "画", "竹叶", 5);

    char out[64];

    /* 填空问答 */
    out[0] = 0; xixi_ask(&XIXI, "今天吃什么", out, sizeof out); expect(out, "吃", "今天吃什么");
    out[0] = 0; xixi_ask(&XIXI, "他怕什么", out, sizeof out);   expect(out, "怕僵尸", "他怕什么");
    out[0] = 0; xixi_ask(&XIXI, "小鸡画什么", out, sizeof out); expect(out, "竹叶", "小鸡画什么");
    out[0] = 0; xixi_ask(&XIXI, "谁的尾巴长", out, sizeof out); expect(out, "猴子", "谁的尾巴长");

    /* 不知道 = 不编 */
    out[0] = 0;
    const int n = xixi_ask(&XIXI, "宇宙的边缘在哪里", out, sizeof out);
    const int ok_unk = (n < 0);
    if (!ok_unk) ++fails;
    printf("%s 不知道句: n=%d %s\n", ok_unk ? "[OK]" : "[XX]", n, ok_unk ? "(诚实拒绝)" : out);

    /* 联想 */
    out[0] = 0; xixi_think(&XIXI, "吃", out, sizeof out);
    printf("[--] 联想(吃): %s\n", out);

    /* 纠错：错答惩罚（铁律21 只罚走错的） */
    xixi_penalty(&XIXI, "吃", "面条", 3);

    printf("\n=== 判决：%s（失败 %d 项）===\n", fails == 0 ? "全过" : "有失败", fails);
    return fails == 0 ? 0 : 1;
}
