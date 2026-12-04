# -*- coding: utf-8 -*-
"""思考脑/组词验证.py —— 组词 = 结构(词性) + 凝合度(PMI) + 自由度(左右熵) 三重判据
真判决：召回 + 误组率，vocab 当 oracle，阈值扫描
"""
import json
import math
import os
import re
import sys
from collections import Counter, defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
UP = os.path.dirname(BASE)
sys.path.insert(0, BASE)

from 训练 import load_sentences


def learn(corpus):
    c1, c2, N = Counter(), Counter(), 0
    after = defaultdict(Counter)
    left, right = defaultdict(Counter), defaultdict(Counter)
    verb_mark, result_mark = Counter(), Counter()
    for s in corpus:
        s = re.sub(r'[^\u4e00-\u9fff]', '', s)
        for ch in s:
            c1[ch] += 1
            N += 1
        for i in range(len(s) - 1):
            c2[s[i:i + 2]] += 1
            after[s[i]][s[i + 1]] += 1
            if i > 0:
                left[s[i:i + 2]][s[i - 1]] += 1
            if i + 2 < len(s):
                right[s[i:i + 2]][s[i + 2]] += 1
        for i in range(len(s) - 2):
            mid = s[i + 1]
            if mid in '了着过':
                verb_mark[s[i]] += 1
            if mid == '得':
                verb_mark[s[i]] += 1
                result_mark[s[i + 2]] += 1
    adj = {w for w, n in after.items() if n['的'] >= 2}
    verb = {w for w, n in verb_mark.items() if n >= 2}
    result = {w for w, n in result_mark.items() if n >= 2}
    return adj, verb, result, c1, c2, left, right, N


def pmi_ab(a, b, c1, c2, N):
    p_ab = c2.get(a + b, 0) / N
    pa, pb = c1[a] / N, c1[b] / N
    return math.log(p_ab / (pa * pb)) if p_ab > 0 and pa > 0 and pb > 0 else -99.0


def entropy(counter):
    t = sum(counter.values())
    return -sum(c / t * math.log(c / t) for c in counter.values()) if t else 0.0


def compose(s, adj, verb, result, c1, c2, left, right, N, pmi_th, ent_th):
    chars = list(s)
    out, i = [], 0
    while i < len(chars):
        if i + 1 >= len(chars):
            out.append(chars[i]); i += 1; continue
        a, b = chars[i], chars[i + 1]
        aA, aV = a in adj, a in verb; aN = not aA and not aV
        bA, bV = b in adj, b in verb; bN = not bA and not bV
        structure = (a == b or (aA and bN) or (aV and bN) or (aN and bV)
                     or (aV and (bA or b in result)) or (aN and bN))
        # 三重判据：结构 + 凝合度(PMI) + 自由度(左右熵)
        cohesion = pmi_ab(a, b, c1, c2, N) >= pmi_th
        freedom = entropy(left[a + b]) >= ent_th and entropy(right[a + b]) >= ent_th
        if structure and cohesion and freedom:
            out.append(a + b); i += 2
        else:
            out.append(a); i += 1
    return out


def main():
    corpus = load_sentences([os.path.join(UP, 'sentences_口语.txt'),
                             os.path.join(UP, 'sentences_小学.txt'),
                             os.path.join(UP, 'sentences_小2.txt'),
                             os.path.join(UP, 'sentences_小3.txt'),
                             os.path.join(UP, 'sentences_小4.txt'),
                             os.path.join(UP, 'sentences_小5.txt'),
                             os.path.join(UP, 'sentences_小6.txt'),
                             os.path.join(UP, 'sentences_幼儿.txt')])[:50000]
    adj, verb, result, c1, c2, left, right, N = learn(corpus)
    vocab = set(open(r'C:\Users\lenovo\Desktop\xixi\data\vocab.txt', encoding='utf-8')
                .read().splitlines())
    # gold：日常口语的真词（不是课文词）
    gold = {'头发', '冰棍', '冰箱', '电影', '觉得', '喜欢', '知道', '吃饭', '睡觉',
            '昨天', '明天', '今天', '现在', '马上', '快点', '真的', '谢谢', '没事',
            '东西', '朋友', '帮忙', '上班', '下班', '回家', '出去', '超市', '手机',
            '微信', '快递', '外卖', '天气', '衣服', '鞋子', '孩子', '妈妈', '爸爸'}
    all_sent = [re.sub(r'[^\u4e00-\u9fff]', '', s) for s in corpus]

    print(f'真词 {len(gold)} | oracle {len(vocab)}\n')
    print('PMI阈 | 熵阈 | 召回 | 误组率')
    for pmi_th in [0.5, 1.0, 1.5, 2.0]:
        for ent_th in [0.0, 0.3, 0.6, 1.0]:
            hit = sum(1 for w in gold
                      if compose(w, adj, verb, result, c1, c2, left, right, N,
                                 pmi_th, ent_th) == [w])
            mt = fp = 0
            for s in all_sent:
                for w in compose(s, adj, verb, result, c1, c2, left, right, N,
                                 pmi_th, ent_th):
                    if len(w) == 2:
                        mt += 1
                        if w not in vocab:
                            fp += 1
            print(f'  {pmi_th:.1f} | {ent_th:.1f} | {hit}/{len(gold)}={100*hit//len(gold)}% '
                  f'| {fp}/{mt}={100*fp//max(1,mt)}%')


if __name__ == '__main__':
    main()
