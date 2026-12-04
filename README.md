# 兮兮（xixi）

> 一个 58KB 的仿生脑——稀疏共现图 + 混沌扰动。**不是大语言模型。**

兮兮不是"更大的 LLM"，是"另一种智能"：它从**共现 + 时间**里自己长出规律，而不是背万亿参数。它小到能塞进单片机，可指认每一步，会说"我不知道"，会因自己的需求拒绝。

## 核心理念（详见 `docs/铁律.md`）

- **共现 + 时间 = 思维的根本**——规律从共现里自己长，不写死（铁律 18）
- **惊讶 = 学习之母**——哪个搭配让它意外，它就记住哪个（铁律 4）
- **词分两轨**——有章法的走语法，没章法的整词背（铁律 26）
- **对错是学来的**——50% = 抛硬币 = 它不知道对错标准，标准从"结果判决"来（铁律 24）
- **语义 = 多模态共现**——具身，才有语义和自主（铁律 25）
- **解耦**——脑接口每个接口只传自己的信息，不全传（铁律 27）

## 模块文档

每个模块一份文档（是什么 / 负责什么 / 接口 / 机制 / 状态）：[docs/README.md](docs/README.md)

## 模块结构

```
cpp/
  include/xixi/NodeBrain.hpp  脑核：概念级共现图（pmi/causal/ledger）
  include/xixi/NodeTalk.hpp   语言中枢：切词/组词/词性/问答
  include/xixi/NodeBrainC.h   C 接口
  include/xixi/xixi_bin.h     规律脑二进制格式（解耦）
  src/                        实现 + cli
mcu/
  include/ xixi_brain.h, xixi_talk.h   嵌入式纯 C 版
  src/                                 实现
packages/
  wordcompose/wordcompose.h   组词独立模块（双轨）
```

## 编译

```bash
# 桌面版（需要 g++ C++17）
g++ -std=c++17 -O2 -I cpp/include \
    cpp/src/cli.cpp cpp/src/NodeTalk.cpp \
    cpp/src/NodeBrain.cpp cpp/src/NodeBrainC.cpp -o xixi

# 组词模块单独跑 demo
g++ -std=c++17 -O2 -DWORDCOMPOSE_DEMO -I packages/wordcompose demo.cpp -o wc_demo
```

## 现在能做什么 / 还缺什么（诚实）

| 能力 | 状态 | 说明 |
|------|------|------|
| 组词 | 91% 召回（35/36） | 双轨：语法 + 记忆 |
| 情景填空 | 100% | 整句库回忆 |
| 因果 | 3/4 | 因果弧两跳推理 |
| 判断对/错 | 50% | 根因已定位：对错是学来的，缺"语义"层 |
| 自由生成 | 5% | 已知边界 |
| 拒绝（自主） | 未测 | 需"目标/动机" |

## 铁律

机制的设计原则全在 `docs/铁律.md`（铁律 1-27）。这是兮兮的"根"，比代码更值钱。

## License

GPL-3.0（传染式开源：改我的代码，你的改动也必须开源——防"偷跑独占"）。
