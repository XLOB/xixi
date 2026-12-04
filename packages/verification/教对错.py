# -*- coding: utf-8 -*-
"""思考脑/教对错.py —— 对错是"结果判决"学来的，不是"共现"算来的
教 = 对句焊弧(+1) / 错句罚弧(-1)（先天弧 + 负证据，铁律机制）
验证：教完之后，能不能判断对错
"""
import re
from collections import Counter

TSV = r'C:\Users\lenovo\Documents\deepseek-harness\default-workspace\判断.tsv'


def content_words(s):
    """内容词：按 2 字切，跳过虚词字"""
    s = re.sub(r'[^\u4e00-\u9fff]', '', s)
    XUCI = set('的了呢吧吗嘛啊呀哦嗯在把被是和着能会要让有来去上下里'
               '跟就对为给于所以就才都还也又再更最很太只没别这那')
    words, i = [], 0
    while i < len(s):
        if s[i] in XUCI:
            i += 1
            continue
        if i + 1 < len(s) and s[i + 1] not in XUCI:
            words.append(s[i:i + 2])
            i += 2
        else:
            words.append(s[i])
            i += 1
    return words


def main():
    data = []
    for line in open(TSV, encoding='utf-8'):
        line = line.strip()
        if '\t' in line:
            stem, label = line.split('\t')
            data.append((stem, label))

    # 教：对句焊弧，错句罚弧
    arc = Counter()
    for stem, label in data:
        w = content_words(stem)
        for i in range(len(w) - 1):
            arc[(w[i], w[i + 1])] += 1 if label == '对' else -1

    # 验证 1：教过的全 30 句，能不能判对（记忆）
    ok = 0
    for stem, label in data:
        w = content_words(stem)
        score = sum(arc[(w[i], w[i + 1])] for i in range(len(w) - 1))
        pred = '对' if score > 0 else '错'
        ok += pred == label
    print(f'教 30 句 → 判 30 句（记忆）：{ok}/30 = {100*ok//30}%')

    # 验证 2：教前 15 句，判后 15 句（能不能学到"标准"，不是背答案）
    arc2 = Counter()
    for stem, label in data[:15]:
        w = content_words(stem)
        for i in range(len(w) - 1):
            arc2[(w[i], w[i + 1])] += 1 if label == '对' else -1
    ok2 = 0
    for stem, label in data[15:]:
        w = content_words(stem)
        score = sum(arc2[(w[i], w[i + 1])] for i in range(len(w) - 1))
        pred = '对' if score > 0 else '错'
        ok2 += pred == label
    print(f'教前 15 句 → 判后 15 句（泛化）：{ok2}/15 = {100*ok2//15}%')


if __name__ == '__main__':
    main()
