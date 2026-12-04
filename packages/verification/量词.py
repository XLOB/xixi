# -*- coding: utf-8 -*-
"""思考脑/量词.py —— 量词学习 = 语法版化学实验（共现 → 类别归纳）
量词（个/只/条/朵/粒/道/棵）是"名词的分类器"：
  "一只猫/一只兔/一只狗" → 只 = 动物类
  跟化学实验"元素共现 → 金属/非金属"是同一个机制
判据：量词分组出来的名词类别，是不是语义一致的（只→动物、条→长条）
"""
import os
import re
import sys
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
UP = os.path.dirname(BASE)
sys.path.insert(0, BASE)

from 训练 import load_sentences

SHUCI = set('一两三四五六七八九十')


def learn_liangci(sentences):
    before = defaultdict(Counter)
    after = defaultdict(Counter)
    for s in sentences:
        s = re.sub(r'[^\u4e00-\u9fff]', '', s)
        for i in range(len(s)):
            if i > 0:
                before[s[i]][s[i - 1]] += 1
            if i + 1 < len(s):
                after[s[i]][s[i + 1]] += 1

    # 虚词判词性：动词 = X了/着/过，形容词 = X的
    verb = {w for w in after if after[w]['了'] + after[w]['着'] + after[w]['过'] >= 2}
    adj = {w for w in after if after[w]['的'] >= 2}

    liangci = defaultdict(Counter)   # 量词 → 它修饰的名词
    for s in sentences:
        s = re.sub(r'[^\u4e00-\u9fff]', '', s)
        for i in range(len(s) - 2):
            if s[i] in SHUCI and s[i + 1] not in SHUCI and s[i + 2] not in SHUCI:
                liangci[s[i + 1]][s[i + 2]] += 1    # 数词+量词+名词

    # 滤假：量词后面跟的该是名词（不是动词/形容词）
    real = {}
    for x, nouns in liangci.items():
        good = [(n, c) for n, c in nouns.items() if n not in verb and n not in adj]
        if len(good) >= 2 and sum(c for _, c in good) >= 0.6 * sum(nouns.values()):
            real[x] = Counter(dict(good))
    return real


def main():
    corpus = load_sentences([os.path.join(UP, 'sentences_小学.txt'),
                             os.path.join(UP, 'sentences_小2.txt'),
                             os.path.join(UP, 'sentences_小3.txt'),
                             os.path.join(UP, 'sentences_小4.txt'),
                             os.path.join(UP, 'sentences_小5.txt'),
                             os.path.join(UP, 'sentences_小6.txt'),
                             os.path.join(UP, 'sentences_幼儿.txt')])
    lc = learn_liangci(corpus)

    print('=== 量词长出来的"名词类别" ===')
    for liang, nouns in sorted(lc.items(), key=lambda kv: -sum(kv[1].values())):
        top = [n for n, c in nouns.most_common(6)]
        print(f'  {liang} → {" ".join(top)}')


if __name__ == '__main__':
    main()
