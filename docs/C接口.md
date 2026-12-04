# C 接口（NodeBrainC）

## 是什么

脑核的 C ABI（`cpp/include/xixi/NodeBrainC.h` + `cpp/src/NodeBrainC.cpp`）。把 C++ 的 `Brain` 包成纯 C 函数，供 C 程序 / 其它语言（Python ctypes、Go、Rust）调用。

## 负责什么（解耦边界）

只做"C ↔ C++ 的桥"：一串 `extern "C"` 的薄函数，内部转给 `Brain`。**不含任何逻辑**。

```
NodeBrainC 管：C 调用约定、字符串生命周期、错误码
NodeBrainC 不管：语言处理、组词（那是 LanguageCenter（NodeNeuron·Talk）/ WordCompose 的事）
```

## 接口

```c
void*  xixi_new(uint32_t seed);              // 创建脑
void   xixi_free(void* brain);               // 销毁

void   xixi_hear(void* brain, const char* sentence);        // 吃话
void   xixi_weld(void* brain, const char* a, const char* b, double w);      // 先天弧
void   xixi_weld_causal(void* b, const char* x, const char* y, double w);   // 因果弧

char*  xixi_ask(void* brain, const char* question);  // 填空问答（返回 malloc 串）
char*  xixi_cloze(void* brain, const char* stem);    // 情景填空（回忆）
char*  xixi_think(void* brain, const char* start);   // 联想集合（空格分隔）

double xixi_rule(void* brain, const char* a, const char* b);  // 规律权重
double xixi_edge(void* brain, const char* a, const char* b);  // PMI 边

int    xixi_save(void* brain, const char* path);     // 存档
int    xixi_load(void* brain, const char* path);     // 加载

void   xixi_free_str(char* s);                       // 释放返回的字符串
```

## 机制

- **不透明句柄**：`void*` 指向内部 `Brain`，C 侧不碰内部结构（解耦）。
- **内存所有权明确**：返回 `char*` 都由库 `malloc`，调用方必须 `xixi_free_str`。
- **错误码**：`xixi_save/xixi_load` 返回 int（0 成功）。

## 状态（诚实）

| 项 | 状态 |
|----|------|
| 创建/销毁/吃话/联想/填空 | ✅ |
| 存档/加载（tsv） | ✅ |
| 规律脑二进制加载（brain.bin） | ❌ 未加（C ABI 还没暴露 `loadBin`） |

### Python 调用示例

```python
import ctypes
lib = ctypes.CDLL("./xixi.dll")
lib.xixi_new.restype = ctypes.c_void_p
b = lib.xixi_new(7)
lib.xixi_hear(b, "猴子的尾巴长".encode())
lib.xixi_ask.restype = ctypes.c_char_p
print(lib.xixi_ask(b, "尾巴最长的是什么".encode()).decode())
```

详见 `../铁律.md` 铁律 27（解耦）。
