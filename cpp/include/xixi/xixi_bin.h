// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  xixi_bin.h — 规律脑二进制格式（解耦：只认识"格式"，不认识脑核/语言中枢）
//
//  与 Python 序列化.py 对齐：
//    header(magic/version/flags/checksum/section数) + sections + XOR
//    词表字典(D) + P/R/C/L/F/E 各表，词用 2 字节 ID，PMI 用 int8 量化
//
//  自包含、零依赖：不 include 脑核，纯 IO + 格式。脑核想用，自己来读这张表。
// ============================================================================
#pragma once

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace xixi {
namespace bin {

struct BinEntry {
    std::string a, b;   // 词（F：只 a；E：a=整句）
    double value = 0.0; // 数值（E 不用）
};

struct BrainBin {
    std::uint32_t version = 0;
    std::vector<std::string> dict;                              // 词表字典
    std::unordered_map<char, std::vector<BinEntry>> sections;   // type → 条目
};

inline constexpr std::uint8_t KEY[] = "xixi-brain-v1";
inline constexpr std::size_t KLEN = sizeof(KEY) - 1;
inline constexpr double QUANT = 8.0;   // PMI int8 量化精度，与 Python 对齐

// CRC32（zlib 兼容，多项式 0xEDB88320）
inline std::uint32_t crc32(const std::uint8_t* d, std::size_t n) {
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= d[i];
        for (int k = 0; k < 8; ++k)
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

inline std::vector<std::uint8_t> readFile(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("打不开 " + p);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)),
                                     std::istreambuf_iterator<char>());
}

inline std::uint16_t u16(const std::uint8_t* p) { std::uint16_t v; std::memcpy(&v, p, 2); return v; }
inline std::uint32_t u32(const std::uint8_t* p) { std::uint32_t v; std::memcpy(&v, p, 4); return v; }
inline std::int8_t i8(const std::uint8_t* p) { std::int8_t v; std::memcpy(&v, p, 1); return v; }
inline std::int32_t i32(const std::uint8_t* p) { std::int32_t v; std::memcpy(&v, p, 4); return v; }

// 读：XOR 解 → CRC 校验 → 解析（不认脑核，只还一张表）
inline BrainBin read(const std::string& path) {
    const auto data = readFile(path);
    if (data.size() < 16 || std::memcmp(data.data(), "XIXI", 4) != 0)
        throw std::runtime_error("brain.bin magic 错");
    const std::uint16_t version = u16(data.data() + 4);
    const std::uint32_t checksum = u32(data.data() + 8);
    const std::uint32_t nsec = u32(data.data() + 12);

    std::vector<std::uint8_t> payload(data.begin() + 16, data.end());
    for (std::size_t i = 0; i < payload.size(); ++i)
        payload[i] ^= KEY[i % KLEN];
    if (crc32(payload.data(), payload.size()) != checksum)
        throw std::runtime_error("brain.bin CRC32 校验失败");

    BrainBin bin;
    bin.version = version;
    std::size_t off = 0;
    for (std::uint32_t s = 0; s < nsec; ++s) {
        const char t = static_cast<char>(payload[off++]);
        const std::uint32_t cnt = u32(payload.data() + off); off += 4;
        auto& vec = bin.sections[t];
        for (std::uint32_t k = 0; k < cnt; ++k) {
            BinEntry e;
            if (t == 'D') {
                const std::uint8_t ln = payload[off++];
                bin.dict.emplace_back(reinterpret_cast<const char*>(payload.data() + off), ln);
                off += ln;
                continue;
            }
            if (t == 'E') {
                const std::uint16_t ln = u16(payload.data() + off); off += 2;
                e.a.assign(reinterpret_cast<const char*>(payload.data() + off), ln);
                off += ln;
                e.b.clear();
            } else if (t == 'F' || t == 'A' || t == 'Y' || t == 'V' || t == 'B') {
                const std::uint16_t i = u16(payload.data() + off); off += 2;
                e.a = bin.dict[i];
                e.value = i32(payload.data() + off); off += 4;
            } else if (t == 'P' || t == 'C' || t == 'L' || t == 'N' || t == 'O') {
                const std::uint16_t ia = u16(payload.data() + off);
                const std::uint16_t ib = u16(payload.data() + off + 2);
                const std::int8_t iv = i8(payload.data() + off + 4); off += 5;
                e.a = bin.dict[ia]; e.b = bin.dict[ib];
                e.value = (iv == -128) ? -99.0 : (iv / QUANT);
            } else {   // R：计数 int32
                const std::uint16_t ia = u16(payload.data() + off);
                const std::uint16_t ib = u16(payload.data() + off + 2);
                e.a = bin.dict[ia]; e.b = bin.dict[ib];
                e.value = i32(payload.data() + off + 4); off += 8;
            }
            vec.push_back(std::move(e));
        }
    }
    return bin;
}

}  // namespace bin
}  // namespace xixi
