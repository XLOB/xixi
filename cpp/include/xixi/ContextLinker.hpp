// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  ContextLinker.hpp — 上下文联系器（LanguageCenter 七零件之一）
//
//  设计（来自 NodeTalk 图）：
//    栈：他说[他要去[那家[新开的]店]]   → 嵌套结构，后进先出
//    队列：流（顺序、时间、叙事走向）    → 叙事推进，先进先出
//
//  解耦：只记"说了什么"，不认识脑核、不认识词性。
//        代词消解只给"候选实体"，是否已知由调用方（LanguageCenter）判断。
// ============================================================================
#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <unordered_set>
#include <vector>

namespace xixi {
namespace talk {

class ContextLinker {
public:
    // ---- 队列：叙事流（最近 kMaxTurns 轮）----
    void pushTurn(const std::vector<std::string>& tokens) {
        turns_.push_back(tokens);
        while (turns_.size() > kMaxTurns) turns_.pop_front();
    }

    // 上文最近提到的"实体"（≥2 个汉字、不是代词、不是问词）；没有就返回空
    // 每轮取【第一个】实体（主语/话题），不是最后一个（最后往往是动词/宾语）
    std::string lastEntity() const {
        static const std::unordered_set<std::string> kPron = {
            "我", "你", "您", "他", "她", "它", "咱",
            "我们", "你们", "他们", "她们", "它们", "咱们"};
        static const std::unordered_set<std::string> kQw = {
            "什么", "谁", "哪", "哪里", "哪儿", "怎么", "为什么"};
        for (auto it = turns_.rbegin(); it != turns_.rend(); ++it) {
            for (auto jt = it->begin(); jt != it->end(); ++jt) {
                const std::string& t = *jt;
                if (t.size() >= 6 && !kPron.count(t) && !kQw.count(t)) return t;
            }
        }
        return {};
    }

    // ---- 栈：当前话题 / 嵌套主体 ----
    void pushSubject(const std::string& s) {
        if (s.empty()) return;
        subjects_.push_back(s);
        if (subjects_.size() > kMaxSubjects) subjects_.erase(subjects_.begin());
    }
    void popSubject() {
        if (!subjects_.empty()) subjects_.pop_back();
    }
    std::string subject() const {
        return subjects_.empty() ? std::string() : subjects_.back();
    }

    void clear() {
        turns_.clear();
        subjects_.clear();
    }

    std::size_t turnCount() const { return turns_.size(); }

private:
    static constexpr std::size_t kMaxTurns = 4;   // 只记最近 4 轮（工作记忆）
    static constexpr std::size_t kMaxSubjects = 8;
    std::deque<std::vector<std::string>> turns_;
    std::vector<std::string> subjects_;
};

}  // namespace talk
}  // namespace xixi
