# 兮兮（xixi）

> 一个 58KB 的仿生脑——稀疏共现图 + 混沌扰动。**不是大语言模型。**

兮兮不是"更大的 LLM"，是"另一种智能"：它从**共现 + 时间**里自己长出规律，而不是背万亿参数。它小到能塞进单片机，可指认每一步，会说"我不知道"，会因自己的需求拒绝。

**中文原生**：虚词当语法标记、字级共现、组词省略——从中文骨头上长出来，不是英文模型汉化。

## 论文

这些想法不是空降的，背后有两篇论文打底：

- **NodeNeuron：基于图拓扑与扩散检索的轻量认知模型**（xhympg，2026-09）
  [DOI: 10.5281/zenodo.22975265](https://doi.org/10.5281/zenodo.22975265)
  节点 + 边、元概念、绑定、扩散检索、睡眠修剪。认知不必是矩阵乘法，可以像生物一样用信号扩散来思考。
- **ChaosNeuron：熵增作为认知动力学——一种产生新颖性与容忍不确定性的范式**
  [DOI: 10.5281/zenodo.22972712](https://doi.org/10.5281/zenodo.22972712)
  给这套结构提供"动力"：熵增让系统产生新颖性、容忍不确定性。

> 结构（NodeNeuron）+ 动力（ChaosNeuron）= 兮兮。

## 命名三层

| 层 | 名字 | 说明 |
|---|---|---|
| 家族 | **兮兮**（xixi） | 仿生脑家族 |
| 项目 | **NodeNeuron·Talk**（代码里是 `LanguageCenter`） | 大语言模型项目（中文友好语言模型） |
| 项目 | **NodeNeuron·Brain** | 脑核项目（hub + 六感官中枢） |
| 模块 | **LanguageCenter** | 语言中枢：NodeNeuron·Talk 产出，插进 Brain 当六感官之一 |

## 架构：一个 hub + 六个感官

```
NodeNeuron·Brain（hub）
  ├─ LanguageCenter 语言  ✅ 已实现（= NodeNeuron·Talk 主体）
  ├─ VisualCenter 视觉  ⬜ 占位      ├─ AuditoryCenter 听觉  ⬜ 占位
  ├─ TactileCenter 触觉  ⬜ 占位      ├─ OlfactoryCenter 嗅觉  ⬜ 占位
  └─ GustatoryCenter 味觉  ⬜ 占位
```

**六个中枢往同一个 hub 喂 = 多模态共现 = 语义的来源（铁律 25）。**
所以"缺语义"的精确说法：只实现了 LanguageCenter 一路，还缺另外五路感官。

## 核心理念（详见 [docs/铁律.md](docs/铁律.md)）

- **共现 + 时间 = 思维的根本**——规律自己长，不写死（铁律 18）
- **惊讶 = 学习之母**——哪个搭配让它意外，就记住哪个（铁律 4）
- **词分两轨**——有章法的走语法，没章法的整词背（铁律 26）
- **对错是学来的**——50% = 抛硬币 = 不知道标准，标准从"结果判决"来（铁律 24）
- **语义 = 多模态共现**——具身，才有语义和自主（铁律 25）
- **解耦**——每个接口只传自己的信息，不全传（铁律 27）

## 模块文档

每份含：是什么 / 负责什么 / 接口 / 机制 / 状态（含占位项）：[docs/README.md](docs/README.md)

**模块总索引（哪些稳定、哪些在验证、怎么配合）：[docs/模块索引.md](docs/模块索引.md)**

**设计稿（边聊边记的 25 条决策）：[docs/设计稿_语言结构.md](docs/设计稿_语言结构.md)**

## 目录

```
cpp/
  include/xixi/Brain.hpp  脑核：概念级共现图（pmi/causal/ledger）
  include/xixi/LanguageCenter.hpp   LanguageCenter：切词/组词/词性/问答
  include/xixi/NodeBrainC.h   C 接口
  include/xixi/xixi_bin.h     规律脑二进制格式（解耦）
  src/                        实现 + cli
mcu/
  include/ xixi_brain.h, xixi_talk.h   嵌入式纯 C
packages/
  wordcompose/wordcompose.h   组词独立模块（双轨）
```

## 编译

```bash
# 桌面版（g++ C++17）
g++ -std=c++17 -O2 -I cpp/include \
    cpp/src/cli.cpp cpp/src/LanguageCenter.cpp \
    cpp/src/Brain.cpp cpp/src/NodeBrainC.cpp -o xixi

# 组词模块 demo
g++ -std=c++17 -O2 -I packages/wordcompose packages/wordcompose/demo.cpp -o wc_demo
```

## 现在能做什么 / 还缺什么（诚实）

| 能力 | 状态 | 说明 |
|------|------|------|
| 组词 | 91% 召回（35/36） | 双轨：语法 + 记忆 |
| 情景填空 | 100% | 整句库回忆 |
| 因果 | 3/4 | 因果弧两跳推理 |
| 判断对/错 | 50% | 根因：对错是学来的，且只有语言一路感官 |
| 自由生成 | 5% | 缺 向量 / 上下文联系器 / 语气解析器 |
| 拒绝（自主） | 未测 | 需"目标/动机" |
| 视觉/听觉/触觉/嗅觉/味觉 | ⬜ 占位 | 设计如此，未实现 |

## 铁律

设计原则全在 [docs/铁律.md](docs/铁律.md)（铁律 1-27）。这是"根"，比代码值钱。

## License

**GPL-3.0-or-later** —— 完整法律正文见 [LICENSE](LICENSE)。

Copyright (C) 2026 XLOB

> This program is free software: you can redistribute it and/or modify it under
> the terms of the GNU General Public License as published by the Free Software
> Foundation, either version 3 of the License, or (at your option) any later version.

简单说：欢迎随便用、随便改、随便商用，只希望大家守一件事——开源的东西继续开源，这样所有人都能站在彼此的肩膀上往前走。
