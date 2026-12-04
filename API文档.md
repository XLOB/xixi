# 兮兮 (xixi) API 文档

> 版本 1.0 · 2026-12-03
> 覆盖：C++ API（脑核 Brain + 语言中枢 Talk）、C ABI、MCU 纯 C（头文件版 + 工程版）。

---

## 1. 目录

| 层 | 位置 | 面向 |
|---|---|---|
| C++ 脑核 | `cpp/include/xixi/NodeBrain.hpp` | 概念级：共现/联想/因果/比较 |
| C++ 语言中枢 | `cpp/include/xixi/NodeTalk.hpp` | 语言级：切词/语气/填空问答 |
| C ABI | `cpp/include/xixi/NodeBrainC.h` | 任意语言（JNI/动态库导出） |
| MCU 脑核 | `mcu/include/xixi_brain.h`（头文件版）/ `xixi_brain_lib.h`（工程版） | 单片机 |
| MCU 语言中枢 | `mcu/include/xixi_talk.h` / `xixi_talk_lib.h` | 单片机 |

---

## 2. C++ API

命名空间 `xixi`。脑核不认识语言，语言层 import 脑核。

### 2.1 脑核 `xixi::Brain`（NodeBrain.hpp）

```cpp
class Brain {
public:
    explicit Brain(std::uint32_t seed = 7);

    // 训练（吃墨迹 = 概念序列，不碰语言）
    void hear(const std::vector<std::string>& concepts);
    void hearEpisodic(const std::string& sentence);   // 情景记忆：整句痕迹（回忆用）
    void finalize();                         // 裸计数 → PMI 惊讶度
    void summarize(double threshold = 1.5);  // PMI 强边升格账本规律

    // 先天弧（ROM：设计者的偏见直焊，人当真理）
    void weld(const std::string& a, const std::string& b, double w = 5.0);
    void weldCausal(const std::string& a, const std::string& b, double w = 10.0);

    // 联想（导虫 + CN 扰动 + 基底节门多圈）
    std::vector<std::string> think(const std::string& start,
                                   std::vector<std::string>* trace = nullptr);

    // 因果 / 两跳推理（否定句走主语状态弧）
    std::vector<std::pair<std::string, double>> why(const std::string& effect) const;
    std::vector<std::pair<std::string, double>> whySubject(
        const std::string& subject, const std::string& effect, bool negated) const;

    // 比较（属性边比重量）
    std::string whoMost(const std::string& attr,
                        const std::vector<std::string>& subjects) const;

    // 情景回忆：填空（整句库检索——回忆 ≠ 联想）
    std::string recall(const std::string& stem) const;

    // 留痕 / 纠错（铁律21：非召回不罚）
    void apply(const std::vector<std::string>& path, double delta);
    void correct(const std::vector<std::string>& path, double penalty = -3.0);

    // 存档 / 加载（PC 训练 → 手机加载）
    void save(const std::string& path) const;
    void load(const std::string& path);

    // 查询
    double edge(const std::string& a, const std::string& b) const;   // 惊讶边
    double rule(const std::string& a, const std::string& b) const;   // 账本存活
    std::size_t nodeCount() const;
    std::size_t ruleCount() const;
    const auto& freq() const;    // 词频表
    const auto& ledger() const;  // 规律账本
};
```

### 2.2 语言中枢 `xixi::Talk`（NodeTalk.hpp）

```cpp
class Talk {
public:
    explicit Talk(std::uint32_t seed = 7);

    Brain& brain();                      // 直达脑核
    const Brain& brain() const;

    void hear(const std::string& sentence);            // 切词 → 脑核 hear(墨迹)
    std::vector<std::string> tokenize(const std::string& s) const;
    std::string ask(const std::string& question,
                    std::vector<std::string>* reason = nullptr);   // 填空问答
    std::string cloze(const std::string& stem) const;              // 情景填空（回忆）
    void loadVocab(const std::string& path);                       // 从文件加载字词表

    void weld(const std::string& a, const std::string& b, double w = 5.0);
    void weldCausal(const std::string& a, const std::string& b, double w = 10.0);
    std::vector<std::string> think(const std::string& start);
    void save(const std::string& p) const;
    void load(const std::string& p);
};
```

**最小示例：**

```cpp
xixi::Talk x(7);
x.hear("猴子的尾巴长。");
x.weld("吃", "鱼", 5.0);
std::cout << x.ask("今天吃什么？");   // → "吃鱼"
```

---

## 3. C ABI（NodeBrainC.h）

`extern "C"`，任何语言可调。返回的 `char*` 由库 malloc，用 `xixi_free_str` 释放。

```c
void*  xixi_new(uint32_t seed);
void   xixi_free(void* brain);

void   xixi_hear(void* brain, const char* sentence);
void   xixi_weld(void* brain, const char* a, const char* b, double w);
void   xixi_weld_causal(void* brain, const char* a, const char* b, double w);

char*  xixi_ask(void* brain, const char* question);     // 填空问答（语义联想）
char*  xixi_cloze(void* brain, const char* stem);       // 情景填空（回忆：整句库检索）
char*  xixi_think(void* brain, const char* start);      // 联想（空格分隔）

double xixi_rule(void* brain, const char* a, const char* b);   // 账本存活
double xixi_edge(void* brain, const char* a, const char* b);   // 惊讶边

int    xixi_save(void* brain, const char* path);        // 1 成功
int    xixi_load(void* brain, const char* path);

void   xixi_free_str(char* s);
```

---

## 4. MCU 纯 C API

零 malloc、全定长、inline static。配置宏（`#include` 前可覆盖）：

```c
#define XIXI_MAX_WORDS 256
#define XIXI_MAX_RULES 512
#define XIXI_MAX_WLEN  12
#include "xixi_talk.h"     // 头文件版（会连带 xixi_brain.h）
```

### 4.1 脑核（xixi_brain.h / xixi_brain_lib.h）

```c
typedef struct { ... } XIXI;          // 全定长：词表 + 规律账本 + 方向位

void   xixi_init(XIXI* b);
int    xixi_word(const XIXI* b, const char* w);
int    xixi_add_word(XIXI* b, const char* w);
int16_t xixi_rule_w(const XIXI* b, uint16_t a, uint16_t c);
void   xixi_bump(XIXI* b, uint16_t a, uint16_t c, uint8_t forward);
void   xixi_weld(XIXI* b, const char* a, const char* c, int16_t w);      // 先天弧
void   xixi_penalty(XIXI* b, const char* a, const char* c, int16_t p);   // 错答罚
void   xixi_hear_tokens(XIXI* b, char* const* toks, int n);              // 墨迹入口
void   xixi_hear_episodic(XIXI* b, const char* sentence);                // 情景记忆：整句痕迹
int    xixi_recall(const XIXI* b, const char* stem, char* out, int outsz); // 情景填空（回忆）
int    xixi_think(const XIXI* b, const char* start, char* out, int outsz);
```

工程版（`.c`）额外提供序列化：

```c
int xixi_serialize(const XIXI* b, char* buf, int bufsz);   // 返回字节数，-1 缓冲不足
int xixi_deserialize(XIXI* b, const char* buf, int len);   // 1 成功
```

### 4.2 语言中枢（xixi_talk.h / xixi_talk_lib.h）

```c
int  xixi_tokenize(const XIXI* b, const char* s,
                   char toks[][XIXI_MAX_WLEN], int maxn);
void xixi_hear(XIXI* b, const char* sentence);
int  xixi_ask(const XIXI* b, const char* question,
              char* out, int outsz);       // 返回写入长度，-1 = 不知道（不编）
```

**最小示例：**

```c
XIXI b; xixi_init(&b);
xixi_hear(&b, "猴子的尾巴长");
xixi_weld(&b, "吃", "鱼", 5);
char out[64];
xixi_ask(&b, "今天吃什么", out, sizeof out);   // → "吃鱼"
```

---

## 5. 约定

- **墨迹**：脑核只吃概念序列（`hear`/`xixi_hear_tokens`），语言层负责切词。
- **先天弧**：`weld` 是设计者的偏见直焊（ROM）；答错走错的路用 `correct`/`xixi_penalty` 罚。
- **铁律 21**：非召回不罚——没有全局衰减；没想起来 ≠ 错。
- **存档**：TSV（C++）/ 二进制（MCU），PC 训练 → 手机/单片机加载 → 继续 hear 增量。
- **线程**：一个实例单线程用；多线程各自 `xixi_new` 一个。
