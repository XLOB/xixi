# 兮兮 文档

## 命名三层（先读这个，不然会乱）

| 层 | 名字 | 说明 |
|---|---|---|
| **家族** | 兮兮（xixi） | 整个仿生脑家族：中文原生、共现 + 时间、具身 |
| **项目** | **NodeNeuron·Talk**（代码里是 `LanguageCenter`） | 大语言模型项目（中文友好语言模型） |
| **项目** | NodeNeuron·Brain | 脑核项目（hub + 六个感官中枢） |
| **模块** | LanguageCenter | 语言中枢：NodeNeuron·Talk 产出，插进 Brain 当六个感官之一 |

```
兮兮（家族）
├── NodeNeuron·Talk（大语言模型项目）──产出──► LanguageCenter 模块
└── NodeNeuron·Brain（脑核项目）
        hub ◄── LanguageCenter / VisualCenter / AuditoryCenter / TactileCenter / OlfactoryCenter / GustatoryCenter（六感官）
```

## 架构（按设计图，不是按现有文件）

**NodeNeuron·Brain = 一个 hub + 六个感官中枢，六路都往同一个 Brain 喂。**

| 中枢 | 模块 | 职责 | 状态 |
|---|---|---|---|
| 语言 | **LanguageCenter** | 文本 → 概念（墨迹） | ✅ 已实现（= NodeNeuron·Talk 主体） |
| 视觉 | VisualCenter | 图 → 概念 | ⬜ 占位（设计如此，未实现） |
| 听觉 | AuditoryCenter | 声 → 概念 | ⬜ 占位 |
| 触觉 | TactileCenter | 触 → 概念 | ⬜ 占位 |
| 嗅觉 | OlfactoryCenter | 味 → 概念 | ⬜ 占位 |
| 味觉 | GustatoryCenter | 嗅 → 概念 | ⬜ 占位 |

> **六个 center 往同一个 Brain 喂，就是"多模态共现"——语义的来源（铁律 25）。**
> 所以"缺语义"的精确说法是：**只实现了 LanguageCenter 一路，还缺另外五路感官。**

## LanguageCenter 的七个零件（NodeNeuron·Talk 设计图；旧图标题仍写 NodeTalk）

| # | 零件 | 状态 |
|---|---|---|
| 1 | 字词表（6000+ 汉字、常用词、成语词典、网络用语） | ✅（93K 词，成语/网络语覆盖不足） |
| 2 | 共现器 | ✅ |
| 3 | 向量（叙事箭：主语→宾语、文首→文末，多根不同长短） | ⬜ 占位（未实现） |
| 4 | 语法规律排布器 | 半 ✅（切词强、出句弱） |
| 5 | 意图解析器 | 半 ✅（填空/判断/回忆三种意图） |
| 6 | 上下文联系器（栈：他要去[那家[新开的]店]；队列：叙事流） | ⬜ 占位（未实现） |
| 7 | 语气解析器（啊哦嗯切…→语气；标点→语气） | 半 ⬜ |

详见 [语言中枢.md](语言中枢.md)。

## 模块文档

| 文档 | 对应 | 代码 |
|---|---|---|
| [脑核.md](脑核.md) | NodeNeuron·Brain（hub + 六感官） | `cpp/include/xixi/Brain.hpp` |
| [语言中枢.md](语言中枢.md) | LanguageCenter（七零件） | `cpp/include/xixi/LanguageCenter.hpp` |
| [组词.md](组词.md) | LanguageCenter 的语法规律排布器 + 字词表（独立包） | `packages/wordcompose/wordcompose.h` |
| [规律脑二进制.md](规律脑二进制.md) | 规律脑序列化格式 | `cpp/include/xixi/xixi_bin.h` |
| [MCU.md](MCU.md) | 嵌入式纯 C 版 | `mcu/` |
| [C接口.md](C接口.md) | C ABI | `cpp/include/xixi/NodeBrainC.h` |
| [铁律.md](铁律.md) | 机制设计原则（1-27） | — |

## 依赖方向（只许往下）

```
NodeNeuron·Talk（项目）→ 产出 LanguageCenter 模块
LanguageCenter ──只喂"概念序列"──► Brain hub ◄── VisualCenter/AuditoryCenter/TactileCenter/OlfactoryCenter/GustatoryCenter（占位）
                          │
                     xixi_bin（纯格式，不认识脑核）
```

**规则**：脑核不认识语言；格式不认识脑核；LanguageCenter 不认识组词内部。换掉任何一块，其它块不受影响（铁律 27）。

## 历史文档

- [API 文档](../API文档.md)（v1.0，2026-12-03）
- [技术文档](../cpp/docs/技术文档.md)、[用法说明](../cpp/docs/用法说明.md)

> 上述为 2026-12-03 版本。当前状态以本目录 + [铁律.md](铁律.md) 为准。
