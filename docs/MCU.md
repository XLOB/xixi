# MCU 版（嵌入式纯 C）

## 是什么

兮兮的嵌入式版本（`mcu/`）。纯 C，**零 malloc、全定长数组、inline static、零依赖**——一个头文件 import 就能跑，目标是最小的单片机。

## 负责什么（解耦边界）

与桌面版同样的分层，只是砍到最小：

```
mcu/include/xixi_brain.h   脑核：概念图 + 先天弧 + 情景记忆 + 联想
mcu/include/xixi_talk.h    语言中枢：切词 + 问答（import 脑核）
mcu/src/                   实现（lib 版：真正编译成 .o 的版本）
mcu/test/                  测试
```

脑核仍不碰语言；语言中枢 import 脑核。与桌面版同一套解耦边界。

## 接口

```c
/* 脑核 */
xixi_init(&X)                                    // 清空
xixi_hear_tokens(&X, toks, n)                    // 听概念序列（长边）
xixi_hear_episodic(&X, "春天来了。")              // 情景记忆：整句痕迹
xixi_weld(&X, "吃", "鱼", 5)                     // 先天弧
xixi_penalty(&X, a, b, p)                        // 纠错（铁律21）
xixi_think(&X, "吃", out, sizeof out)            // 联想
xixi_recall(&X, "春天的", out, sizeof out)        // 情景回忆（填空）

/* 语言中枢 */
xixi_hear(&X, "猴子的尾巴长")                     // 吃"话"（切词→脑核）
xixi_ask(&X, "今天吃什么", out, sizeof out)       // 问答
```

## 配置宏（include 前改）

```c
#define XIXI_MAX_WORDS 256    // 节点上限
#define XIXI_MAX_RULES 512    // 边上限
#define XIXI_MAX_WLEN  12     // 词内字节上限
#define XIXI_MAX_EP    256    // 情景句上限
#define XIXI_MAX_ELEN  64     // 单句字节上限
```

内存 = 静态数组，编译期定死，**运行时零分配**。

## 机制

- **定长数组替哈希表**：词表 = 数组线性查（`xixi_word`），边 = 数组线性查（`xixi_rule_w`）。MCU 上没有 malloc、缓存也小，线性查反而稳。
- **int16 存活值**：边的权重是 `int16_t`，共现 +1、先天弧直接赋、纠错减，和桌面版的 ledger 同构。
- **因果位**：`rdir` 的 bit0 记"a 在 b 前"，一条边数组同时承载共现与因果。
- **情景记忆**：`episodes[][]` 定长二维字符数组，整句原样存，`xixi_recall` 前缀检索。

## 状态（诚实）

| 项 | 状态 |
|----|------|
| 脑核 + 语言中枢（纯 C） | ✅ 可编译（`mcu/test/` 有测试） |
| 情景记忆 | ✅ 已接通（⑦ MCU 序列化收尾） |
| 组词（双轨） | ❌ 未移植（MCU 侧只有切词） |
| 规律脑二进制加载 | ❌ 未移植（`xixi_bin` 目前只有 C++ 版） |

详见 `../铁律.md` 铁律 21、26。
