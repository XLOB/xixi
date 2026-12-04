# -*- coding: utf-8 -*-
"""思考脑/语法.py —— 语法器学"结构关系表"（铁律18：结构自己长，不写死）
机制：位置共现 + 角色（邻居多样性）
  定语（修饰语）= 后面跟很多不同的字（红→花/叶/衣/旗）
  中心语 = 前面被很多不同的字修饰（花←红/白/小/大）
  动词 = 后面跟很多名词（宾语）；宾语 = 前面被很多动词支配
判据：能不能自己发现"红花/小草/大树/白云"这类偏正词
"""
import os
import re
import sys
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
UP = os.path.dirname(BASE)
sys.path.insert(0, BASE)

from 训练 import load_sentences


def learn_structures(sentences, min_div=3):
    before = defaultdict(Counter)   # 字 → 它前面的字
    after = defaultdict(Counter)    # 字 → 它后面的字
    for s in sentences:
        s = re.sub(r'[^\u4e00-\u9fff]', '', s)
        for i in range(len(s)):
            if i > 0:
                before[s[i]][s[i - 1]] += 1
            if i + 1 < len(s):
                after[s[i]][s[i + 1]] += 1

    def div(c):
        return len(c)

    # 角色：用虚词当"语法标记"判词性（比邻居多样性准）
    # 形容词 = 后面常跟"的"（红的/绿的）；动词 = 后面常跟"了/着/过"（吃了/看着）
    # 中心语/宾语 = 前面被很多字修饰（花←红/白/小）
    adj = {w for w in after if after[w].get('的', 0) >= 2}
    verb = {w for w in after if after[w].get('了', 0) + after[w].get('着', 0) + after[w].get('过', 0) >= 2}
    head = {w for w in before if div(before[w]) >= min_div}

    # 偏正（定中）：形容词 + 中心语
    pianzheng = set()
    for x, ys in after.items():
        if x not in adj:
            continue
        for y in ys:
            if y in head:
                pianzheng.add(x + y)

    # 动宾：动词 + 宾语
    dongbin = set()
    for x, ys in after.items():
        if x not in verb:
            continue
        for y in ys:
            if y in head:
                dongbin.add(x + y)

    # 联合（并列）：两个中心语共现
    lianhe = set()
    for x, ys in after.items():
        if x not in head:
            continue
        for y in ys:
            if y in head:
                lianhe.add(x + y)

    return adj, verb, head, pianzheng, dongbin, lianhe


def main():
    corpus = load_sentences([os.path.join(UP, 'sentences_小学.txt'),
                             os.path.join(UP, 'sentences_小2.txt'),
                             os.path.join(UP, 'sentences_小3.txt'),
                             os.path.join(UP, 'sentences_小4.txt'),
                             os.path.join(UP, 'sentences_小5.txt'),
                             os.path.join(UP, 'sentences_小6.txt'),
                             os.path.join(UP, 'sentences_幼儿.txt')])
    mod, verb, head, pianzheng, dongbin, lianhe = learn_structures(corpus)

    print(f'学到的形容词（样例）：{" ".join(sorted(mod)[:16])}')
    print(f'学到的动词（样例）：{" ".join(sorted(verb)[:16])}')
    print(f'学到的中心语（样例）：{" ".join(sorted(head)[:16])}')
    print(f'偏正 {len(pianzheng)} 个 | 动宾 {len(dongbin)} 个 | 联合 {len(lianhe)} 个')

    # 新例判决：这些结构，语法器该自己发现
    gold_pz = {'红花', '小草', '大树', '白云', '绿叶', '白花', '小马', '大蚂蚁',
               '青蛙', '小鱼', '高山', '蓝蓝', '长长'}
    gold_db = {'吃饭', '看书', '睡觉', '唱歌', '画画', '喝水', '开花', '下雨'}
    gold_lh = {'花草', '树木', '桌椅', '日月', '风雨', '山水'}
    hit_pz = gold_pz & pianzheng
    hit_db = gold_db & dongbin
    hit_lh = gold_lh & lianhe
    print(f'\n=== 偏正 {len(hit_pz)}/{len(gold_pz)} | 动宾 {len(hit_db)}/{len(gold_db)} | 联合 {len(hit_lh)}/{len(gold_lh)} ===')
    print('偏正漏：', sorted(gold_pz - pianzheng))
    print('动宾漏：', sorted(gold_db - dongbin))
    print('联合漏：', sorted(gold_lh - lianhe))
    print(f'\n三结构合计：{(len(hit_pz)+len(hit_db)+len(hit_lh))}/{(len(gold_pz)+len(gold_db)+len(gold_lh))} '
          f'= {(len(hit_pz)+len(hit_db)+len(hit_lh))*100//(len(gold_pz)+len(gold_db)+len(gold_lh))}%')


if __name__ == '__main__':
    main()
