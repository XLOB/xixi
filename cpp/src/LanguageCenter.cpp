// Copyright (C) 2026 XLOB
// 本文件以 GPL-3.0-or-later 授权，完整条款见仓库根目录 LICENSE。

// ============================================================================
//  LanguageCenter.cpp — 语言中枢实现：切词 / 语气 / 意图(填空)，全在语言层。
// ============================================================================
#include "xixi/LanguageCenter.hpp"

#include <algorithm>
#include <fstream>

namespace xixi {
namespace talk {

namespace {
const std::unordered_set<std::string> kXuci = {
    "的", "了", "呢", "吧", "吗", "嘛", "啊", "呀", "哦", "嗯", "在", "把", "被",
    "是", "着", "能", "会", "要", "让", "有", "来", "去", "上", "下", "里",
    "和", "与", "跟", "就", "从", "向", "对", "为", "给", "于", "因为", "所以",
    "但是", "可是", "然而", "却", "但", "而", "并", "或者", "以及", "且", "如果",
    "那么", "只要", "就", "才", "都", "还", "也", "又", "再", "更", "最", "很",
    "太", "只", "不", "没", "别", "这", "那", "罢了", "倒是", "难道",
    "？", "。", "！", "，", "、", "：", "；"};
const std::unordered_set<std::string> kStop = {};   // 代词（我/你/他）是原语·概念，不删
const std::unordered_set<std::string> kGreeting = {
    "你好", "您好", "大家好", "早上好", "中午好", "晚上好", "早", "晚安",
    "嗨", "哈喽", "hello", "在吗", "在不在"};
const std::vector<std::string> kReserved = {
    "为什么", "哪里", "哪儿", "多少", "什么", "怎么"};
const std::unordered_set<std::string> kReserved2 = {"什么", "怎么", "哪里", "哪儿", "多少"};
const std::unordered_set<std::string> kQw = {
    "什么", "谁", "哪", "哪里", "怎么", "为什么", "哪儿"};
const std::unordered_set<std::string> kMod = {
    "不", "没", "别", "都", "只", "很", "太", "最", "更"};   // 修饰词：并入后接词
const std::unordered_set<std::string> kTime = {
    "今天", "昨天", "明天", "现在", "早上", "晚上", "刚才", "每天", "天天"};
const std::unordered_set<std::string> kPerson = {
    "小猫", "妈妈", "爸爸", "乌龟", "猴子", "老师", "朋友", "小兔", "老鼠", "弟弟", "妹妹"};
const std::unordered_set<std::string> kPlace = {
    "公园", "家里", "河边", "学校", "天上", "床上", "树下", "外面", "屋里"};
}  // namespace

LanguageCenter::LanguageCenter(std::uint32_t seed) : brain_(seed) { seedVocab(); }

void LanguageCenter::seedVocab() {
    for (const char* w : {"苹果", "香蕉", "西瓜", "葡萄", "面条", "鱼", "饭", "米饭",
                          "食物", "水果", "好吃", "爱吃", "甜", "睡觉", "睡着", "起床",
                          "床", "春天", "夏天", "秋天", "冬天", "下雨", "阳光", "小猫",
                          "小狗", "小鸡", "小鸭", "小马", "猴子", "兔子", "松鼠", "公鸡",
                          "鸭子", "孔雀", "乌龟", "青蛙", "妈妈", "爸爸", "爷爷", "小树",
                          "黄牛", "尾巴", "竹叶", "梅花", "枫叶", "月牙", "伞", "小船",
                          "白云", "火", "水", "汤", "歌", "书", "电视", "衣服", "游戏",
                          "玩具", "僵尸", "黑暗", "害怕", "吃", "喝", "唱", "看", "穿",
                          "玩", "画", "像", "变成", "参加", "不热", "肚子", "朋友"})
        vocab_.insert(w);
}

Brain& LanguageCenter::brain() { return brain_; }
const Brain& LanguageCenter::brain() const { return brain_; }

void LanguageCenter::loadVocab(const std::string& path) {
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty()) vocab_.insert(line);
    }
}

std::string LanguageCenter::cleanStr(const std::string& s) {
    std::string r;
    for (const char c : s) if (static_cast<unsigned char>(c) >= 0x80) r += c;
    return r;
}
std::vector<std::string> LanguageCenter::charsOf(const std::string& cs) {
    std::vector<std::string> v;
    for (std::size_t i = 0; i + 2 < cs.size(); i += 3) v.push_back(cs.substr(i, 3));
    return v;
}
std::string LanguageCenter::backward(const std::vector<std::string>& ch, std::size_t i) const {
    if (i >= 2 && candidates_.count(ch[i - 2] + ch[i - 1] + ch[i]))
        return ch[i - 2] + ch[i - 1] + ch[i];
    if (i >= 1 && candidates_.count(ch[i - 1] + ch[i]))
        return ch[i - 1] + ch[i];
    return ch[i];
}
std::string LanguageCenter::forward(const std::vector<std::string>& ch, std::size_t i) const {
    if (i + 1 < ch.size() && candidates_.count(ch[i] + ch[i + 1]))
        return ch[i] + ch[i + 1];
    return ch[i];
}
double LanguageCenter::pmi(const std::string& a, const std::string& b, double N) const {
    const double pab = co_.count(a + b) ? co_.at(a + b) / N : 0.0;
    const double pa = freq_.count(a) ? freq_.at(a) / N : 0.0;
    const double pb = freq_.count(b) ? freq_.at(b) / N : 0.0;
    return (pab > 0 && pa > 0 && pb > 0) ? std::log(pab / (pa * pb)) : -99.0;
}
double LanguageCenter::ent(const std::unordered_map<std::string, double>& c) const {
    double t = 0.0; for (const auto& kv : c) t += kv.second;
    if (t == 0.0) return 0.0;
    double e = 0.0;
    for (const auto& kv : c) { const double p = kv.second / t; e -= p * std::log(p); }
    return e;
}
double LanguageCenter::totalFreq() const {
    double n = 0.0; for (const auto& kv : freq_) n += kv.second; return n;
}

void LanguageCenter::learnWordClass() {
    candidates_.clear(); adj_.clear(); verb_.clear(); result_.clear();
    const double N = totalFreq();
    static const std::string XUCI_TAIL = "了吧吗呢啊哦呀么";
    // 候选词（记忆轨原料）= 2字 PMI≥1.5 + 左右熵≥0.6 + 虚词尾过滤
    for (const auto& kv : co_) {
        if (kv.second < 2.0 || kv.first.size() != 6) continue;
        const std::string a = kv.first.substr(0, 3), b = kv.first.substr(3, 3);
        if (XUCI_TAIL.find(b) != std::string::npos) continue;
        if (pmi(a, b, N) >= 1.5 && ent(left_[kv.first]) >= 0.6 && ent(right_[kv.first]) >= 0.6)
            candidates_.insert(kv.first);
    }
    // 词级标记：X的/X了/X得/X地 归属到候选词整体（闪电的→闪电，不是电）
    std::unordered_map<std::string, double> adjC, verbC, advC;
    for (const auto& s : sentences_) {
        const auto ch = charsOf(s);
        for (std::size_t i = 0; i < ch.size(); ++i) {
            if (i + 1 < ch.size() && ch[i + 1] == "的")
                adjC[backward(ch, i)] += 1.0;
            if (i + 1 < ch.size() && ch[i + 1] == "地")     // X地 = 状语（修饰动词）
                advC[backward(ch, i)] += 1.0;
            if (i + 2 < ch.size() && (ch[i + 1] == "了" || ch[i + 1] == "着" || ch[i + 1] == "过"))
                verbC[backward(ch, i)] += 1.0;
            if (i > 0 && ch[i - 1] == "得") {
                if (backward(ch, i - 1) != ch[i - 1]) continue;   // 得归属检查（觉得/恨不得）
                result_.insert(forward(ch, i));
            }
        }
    }
    for (const auto& kv : adjC) if (kv.second >= 2.0) adj_.insert(kv.first);
    for (const auto& kv : advC) if (kv.second >= 1.0) adv_.insert(kv.first);
    for (const auto& kv : verbC) if (kv.second >= 2.0) verb_.insert(kv.first);
    for (const auto& w : adj_) verb_.erase(w);   // adj ∩ verb = ∅（动词赢平局）
}

// ============================================================================
//  向量：从话题出发，沿有向边走一条"目的"路径（A→B→C），再渲染成句。
//  设计（2026-12-04 用户定）：一句话 = 主语经谓语到宾语；段/篇 = 小向量聚合成大向量。
// ============================================================================
Vector LanguageCenter::speakVector(const std::string& topic, std::string* trace) const {
    // 先走因果弧（有向、真时序；A→B→C 三个点，边要够强）
    Vector v = vectorizer_.fromStart(topic, brain_.causal(), 2, 1.5);
    if (trace) *trace = "向量(因果) " + vectorizer_.purpose(v);
    if (!v.valid()) {          // 走不通再走账本（规律）
        v = vectorizer_.fromStart(topic, brain_.ledger(), 2, 1.0);
        if (trace) *trace = "向量(账本) " + vectorizer_.purpose(v);
    }
    return v;
}

std::string LanguageCenter::speak(const std::string& topic) {
    const Vector v = speakVector(topic);
    if (!v.valid()) return "（不知道）";
    return vectorizer_.render(v);
}

// 长篇（基础版）：小向量 → 大向量
//   ① 每句一个小向量（A 经 B 到 C）
//   ② 小向量按叙事弧顺序排好
//   ③ 拼成一个大向量（起点=首句起点，终点=末句终点）
//   ④ 渲染大向量 = 一段话；多个大向量再拼 = 一篇（aggregate 可递归）
// 语言层：把脑核给的事件序列说成话
//   脑核负责"发生什么"（事件），这里只负责"怎么说"（组句/体裁槽/修饰）
std::string LanguageCenter::renderStory(const std::vector<Brain::Event>& events,
                                        const std::vector<std::string>& slots) const {
    std::string out;
    for (std::size_t i = 0; i < events.size(); ++i) {
        const auto& e = events[i];
        if (e.subject.empty() || e.action.empty()) continue;
        std::string sent = e.subject + e.action;
        if (!e.object.empty()) sent += e.object;
        sent += "。";
        if (!slots.empty()) out += "〔" + slots[i % slots.size()] + "〕" + sent;
        else out += sent;
    }
    return out.empty() ? "（不知道）" : out;
}
std::string LanguageCenter::write(const std::string& topic) {
    return renderStory(brain_.story(topic, 4));   // 脑核想故事，语言中枢说话
}

// 长篇的向量结构：小向量（句）→ 大向量（段）→ 可继续往上（篇）
Vector LanguageCenter::writeVector(const std::string& topic) const {
    // 句内走一步；有叙事弧接续的候选加权，让路径留在"故事世界"里
    auto step = [&](const std::string& cur) -> std::string {
        const auto it = brain_.causal().find(cur);
        if (it == brain_.causal().end()) return {};
        const auto& nar = brain_.narrative();
        std::string best;
        double bestScore = 0.0;
        for (const auto& kv : it->second) {
            if (kv.second < 1.5) continue;
            double score = kv.second;
            const auto jt = nar.find(kv.first);
            if (jt != nar.end() && !jt->second.empty()) score += 5.0;   // 能接上叙事
            if (score > bestScore) { bestScore = score; best = kv.first; }
        }
        return best;
    };

    std::vector<Vector> sentences;          // 小向量们
    std::string cur = topic;
    std::unordered_set<std::string> used;
    for (int k = 0; k < 4; ++k) {
        const std::string next = step(cur);
        if (next.empty() || used.count(next)) break;
        Vector sent;                        // 一句 = 一个小向量
        sent.from = cur;
        sent.to = next;
        sentences.push_back(sent);
        used.insert(cur); used.insert(next);
        // 句末走叙事弧，进入下一句开头
        const auto it = brain_.narrative().find(next);
        if (it == brain_.narrative().end() || it->second.empty()) break;
        std::string nxt;
        double bw = 0.0;
        for (const auto& kv : it->second)
            if (kv.second > bw) { bw = kv.second; nxt = kv.first; }
        if (nxt.empty() || used.count(nxt)) break;
        cur = nxt;
    }
    if (sentences.empty()) return {};
    return vectorizer_.aggregate(sentences);   // 小向量 → 大向量（起点=首，终点=末）
}

// 扩写（小学"把一句话扩成一段"）：
//   L0 小猫去钓鱼。
//   L1 有一天，小猫去钓鱼。            ← 加时间状语
//   L2 在风和日丽的一天，小猫去钓鱼。   ← 时间具体化
//   L3 在风和日丽的一天，小猫去钓小黄鱼。← 宾语具体化
// 时间词/天气词是"原语"（铁律2：设计者给定）；宾语具体化从词表里找。
std::string LanguageCenter::expand(const std::string& topic, int level) {
    const Vector base = speakVector(topic);
    if (!base.valid()) return "（不知道）";

    std::string subj = base.from;
    std::string po = base.to;                  // 谓语+宾语（分词常粘在一起）

    // 拆 谓语 / 宾语：
    //   ① 先查"动宾搭配表"（用户给的 100 句标注）——能在表里找到就信表
    //   ② 找不到再退回"最长动词前缀"（词性启发）
    std::string verb, obj = po;
    {
        const auto& pairs = brain_.objectPairs();
        for (std::size_t cut = 3; cut + 3 <= po.size(); cut += 3) {
            const std::string v = po.substr(0, cut);
            const std::string o = po.substr(cut);
            const auto it = pairs.find(v);
            if (it != pairs.end() && it->second.count(o)) { verb = v; obj = o; break; }
        }
    }
    if (verb.empty()) {
        const auto& verbs = brain_.verbWords();
        std::size_t bl = 0;
        for (const auto& v : verbs)
            if (v.size() < po.size() && po.compare(0, v.size(), v) == 0 && v.size() > bl) bl = v.size();
        if (bl) { verb = po.substr(0, bl); obj = po.substr(bl); }
        else { obj.clear(); }
    }                      // 没拆出动词 → po 整个当谓语，宾语为空

    // 定语（L3+）：与主语强关联的形容词（阈值 2.0，不是"沾边就挂"）
    std::string attr;
    if (level >= 3) {
        double bw = 2.0;
        for (const auto& a : brain_.adjWords()) {
            const double w = brain_.edge(subj, a);
            if (w > bw) { bw = w; attr = a; }
        }
    }
    // 状语 / 补语（L4+）：与谓语强关联（阈值 2.0）
    std::string adv, res;
    if (level >= 4 && !verb.empty()) {
        double bw = 2.0;
        for (const auto& a : brain_.advWords()) {
            const double w = brain_.edge(verb, a);
            if (w > bw) { bw = w; adv = a; }
        }
        bw = 2.0;
        for (const auto& b : brain_.resultWords()) {
            const double w = brain_.edge(verb, b);
            if (w > bw) { bw = w; res = b; }
        }
    }

    std::string s;
    if (level >= 2) s += "在风和日丽的一天，";
    else if (level >= 1) s += "有一天，";
    if (!attr.empty()) s += attr + "的";
    s += subj;
    if (!adv.empty()) s += adv + "地";
    s += verb.empty() ? po : verb;
    if (!res.empty()) s += res + "了";
    if (!obj.empty()) s += obj;
    s += "。";
    return s;
}

// 起承转合（段落四拍）：
//   起 = 第一句（话题 → 谓语/宾语）
//   承 = 沿叙事弧推进两句
//   转 = 换一条（第二强的）叙事弧，制造转折
//   合 = 回扣话题（首尾呼应）
std::string LanguageCenter::writeParagraph(const std::string& topic) {
    auto inStep = [&](const std::string& cur) -> std::string {
        const auto it = brain_.causal().find(cur);
        if (it == brain_.causal().end()) return {};
        const auto& nar = brain_.narrative();
        std::string best;
        double bs = 0.0;
        for (const auto& kv : it->second) {
            if (kv.second < 1.5) continue;
            double s = kv.second;
            const auto jt = nar.find(kv.first);
            if (jt != nar.end() && !jt->second.empty()) s += 5.0;
            if (s > bs) { bs = s; best = kv.first; }
        }
        return best;
    };
    auto narList = [&](const std::string& node) {
        std::vector<std::pair<std::string, double>> v;
        const auto it = brain_.narrative().find(node);
        if (it != brain_.narrative().end())
            for (const auto& kv : it->second) v.emplace_back(kv.first, kv.second);
        std::sort(v.begin(), v.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });
        return v;
    };

    const std::string first = inStep(topic);
    if (first.empty()) return "（不知道）";

    std::string out = "起：" + topic + first + "。";
    std::string cur = first;

    // 承：推进两句
    for (int i = 0; i < 2; ++i) {
        const auto v = narList(cur);
        if (v.empty()) break;
        const std::string nxt = v[0].first;
        const std::string b = inStep(nxt);
        if (b.empty()) break;
        out += "承：" + nxt + b + "。";
        cur = b;
    }

    // 转：换第二强的叙事弧（另一个方向）
    const auto v = narList(cur);
    if (v.size() >= 2) {
        const std::string nxt = v[1].first;
        const std::string b = inStep(nxt);
        if (!b.empty()) out += "转：" + nxt + b + "。";
    }

    // 合：回扣话题
    out += "合：所以说，" + topic + first + "。";
    return out;
}

// 体裁槽（篇章层）：从体裁结构表读"每种体裁有哪些槽"，按槽生成
void LanguageCenter::loadGenres(const std::string& p) {
    std::ifstream f(p);
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        const auto tab = line.find('\t');
        if (tab == std::string::npos) continue;
        const std::string genre = line.substr(0, tab);
        const auto rest = charsOf(line.substr(tab + 1));
        std::string cur;
        std::vector<std::string> slots;
        for (const auto& ch : rest) {
            if (ch == "｜") {
                if (!cur.empty()) { slots.push_back(cur); cur.clear(); }
            } else {
                cur += ch;
            }
        }
        if (!cur.empty()) slots.push_back(cur);
        if (!slots.empty()) genres_[genre] = slots;
    }
}

std::vector<std::string> LanguageCenter::genreNames() const {
    std::vector<std::string> v;
    for (const auto& kv : genres_) v.push_back(kv.first);
    return v;
}

std::string LanguageCenter::writeByGenre(const std::string& genre, const std::string& topic) {
    const auto it = genres_.find(genre);
    if (it == genres_.end()) return "（不知道这个体裁）";
    return renderStory(brain_.story(topic, static_cast<int>(it->second.size())), it->second);
}

// 句层评分树：主干（谁在干什么）+ 枝叶（定/状/补）+ 句类，逐项 ✓/✗
LanguageCenter::ScoreNode LanguageCenter::scoreSentence(const std::string& s) const {
    ScoreNode root{"句子", true, s};
    auto ch = charsOf(cleanStr(s));
    while (!ch.empty() && (ch.back() == "。" || ch.back() == "！" || ch.back() == "？"))
        ch.pop_back();                       // 去掉句末标点（它是标点，不是成分）
    const Tone tone = parseTone(s);

    // ---- 主干：谁在干什么 ----
    ScoreNode trunk{"主干（谁在干什么）"};

    // 谓语消歧（"在/太/花"这类身兼多职的词，要在这句话里判它是不是谓语）
    static const std::unordered_set<std::string> kFunc = {
        "在", "太", "就", "都", "也", "很", "还", "只", "又", "才",
        "刚", "没", "不", "把", "被", "会", "要", "向", "从", "难道", "岂", "怎"};
    static const std::unordered_set<std::string> kPron = {
        "我", "你", "他", "她", "它", "咱", "您"};
    auto verbScore = [&](std::size_t i, const std::string& w) {
        int s = 0;
        if (w.size() >= 6) s += 2;                          // 双字动词更像谓语
        if (i > 0) s += 4;                                  // 不在句首（主语在前）
        const std::size_t ni = i + w.size() / 3;
        if (ni < ch.size() && !brain_.verbWords().count(ch[ni])) s += 2;  // 后面接名词=带宾语
        return s;
    };
    std::string verb;
    std::size_t vi = ch.size();
    int best = -1;
    for (std::size_t i = 0; i < ch.size(); ++i) {
        const std::string cand2 = (i + 1 < ch.size()) ? ch[i] + ch[i + 1] : std::string();
        for (const std::string& w : {cand2, ch[i]}) {
            if (w.empty() || !brain_.verbWords().count(w)) continue;
            if (kFunc.count(w)) continue;                   // 功能词永远不当谓语
            if (w.size() == 3 && i > 0 && !kPron.count(ch[i - 1]) &&
                (brain_.adjWords().count(ch[i - 1]) || vocab_.count(ch[i - 1] + w)))
                continue;   // 前字是形容词（且不是代词）或 前字+候选=词 → 候选是名词尾
            const int sc = verbScore(i, w);
            if (sc > best) { best = sc; verb = w; vi = i; }
        }
    }
    trunk.children.push_back({"谓语", !verb.empty(),
                              verb.empty() ? "找不到动词" : "动词：" + verb});

    // 主语：动词前第一个"非动词、非虚词"的词
    std::string subj;
    for (std::size_t i = 0; i < vi; ++i) {
        if (kFunc.count(ch[i]) || ch[i] == "的" || ch[i] == "地" || ch[i] == "得") continue;
        subj = ch[i];
        if (i + 1 < vi && ch[i + 1] != "的" && ch[i + 1] != "地") subj += ch[i + 1];
        break;
    }
    trunk.children.push_back({"主语", !subj.empty(),
                              subj.empty() ? "动词前找不到主语" : "主语：" + subj});

    // 宾语：动词后有没有词；动词在动宾表里 = 及物，缺宾语就是 ✗
    std::string obj;
    const std::size_t oi = verb.empty() ? ch.size() : vi + verb.size() / 3;
    if (!verb.empty() && oi < ch.size()) {
        obj = ch[oi];
        if (oi + 1 < ch.size()) obj += ch[oi + 1];
    }
    const bool transitive = !verb.empty() && brain_.objectPairs().count(verb);
    trunk.children.push_back({"宾语", transitive ? !obj.empty() : obj.empty(),
                              transitive ? (obj.empty() ? "及物动词缺宾语" : "宾语：" + obj)
                                         : (obj.empty() ? "不及物，不需要" : "宾语：" + obj)});

    // ---- 枝叶：定/状/补（没有不等于错；有则粗查位置：标记不能在句首句尾）----
    ScoreNode leaf{"枝叶（修饰）"};
    auto leafItem = [&](const std::string& name, const std::string& marker) {
        const std::size_t pos = s.find(marker);
        if (pos == std::string::npos)
            return ScoreNode{name, true, "无（可选，不算错）"};
        bool ok = pos > 0 && pos + 3 < s.size();
        return ScoreNode{name, ok, ok ? "位置看起来对" : "位置可疑（句首或句尾）"};
    };
    leaf.children.push_back(leafItem("定语(的)", "的"));
    leaf.children.push_back(leafItem("状语(地)", "地"));
    leaf.children.push_back(leafItem("补语(得)", "得"));

    // ---- 句类与标点一致 ----
    ScoreNode toneNode{"句类·标点", true, sentenceType(s)};
    const std::string ty = sentenceType(s);
    toneNode.detail = ty;
    if (ty == "疑问句" || ty == "反问句") {
        toneNode.ok = s.find("？") != std::string::npos || s.find("?") != std::string::npos;
        if (!toneNode.ok) toneNode.detail = ty + "，却没用问号";
    } else if (ty == "感叹句") {
        toneNode.ok = s.find("！") != std::string::npos || s.find("!") != std::string::npos;
        if (!toneNode.ok) toneNode.detail = "感叹句，却没用感叹号";
    }

    root.children.push_back(trunk);
    root.children.push_back(leaf);
    root.children.push_back(toneNode);
    return root;
}

std::string LanguageCenter::wordClass(const std::string& w) const {
    if (adj_.count(w)) return "形容词";
    if (verb_.count(w)) return "动词";
    return "名词";
}

// 语气解析：语气词 + 标点 → 语气标签（铁律23：虚词是语法标记，不是噪声）
LanguageCenter::Tone LanguageCenter::parseTone(const std::string& s) const {
    Tone t;
    // 1) 标点
    if (s.find("？") != std::string::npos || s.find("?") != std::string::npos) t.question = true;
    if (s.find("！") != std::string::npos || s.find("!") != std::string::npos) t.exclaim = true;
    // 2) 句尾语气词（虚词当语法标记；先跳过句末标点）
    const auto ch = charsOf(cleanStr(s));
    std::size_t last = ch.size();
    while (last > 0) {
        const std::string& c = ch[last - 1];
        if (c == "。" || c == "！" || c == "？" || c == "，" ||
            c == "、" || c == "；" || c == "：" || c == "…")
            --last;
        else break;
    }
    if (last > 0) {
        const std::string& tail = ch[last - 1];
        if (tail == "吗" || tail == "么") t.question = true;
        else if (tail == "呢") t.question = true;              // 追问 / 反问
        else if (tail == "吧") t.confirm = true;               // 确认 / 商量
        else if (tail == "啊" || tail == "呀" || tail == "哇" || tail == "呐") t.exclaim = true;
        else if (tail == "哦" || tail == "噢") t.exclaim = true;  // 领悟
        t.particle = tail;
    }
    // 3) 反问：难道/岂/怎/怎么能 + 疑问
    if (t.question && (s.find("难道") != std::string::npos || s.find("岂") != std::string::npos ||
                       s.find("怎") != std::string::npos))
        t.rhetorical = true;
    // 4) 祈使：请/别/不要/吧
    if (s.find("请") != std::string::npos || s.find("别") != std::string::npos ||
        s.find("不要") != std::string::npos || t.confirm)
        t.imperative = true;
    // 5) 招呼原语（设计者给定的社会脚本原语，铁律2）
    for (const auto& g : kGreeting)
        if (s.find(g) != std::string::npos) { t.greeting = true; break; }
    return t;
}

// 句子类型（语文的句子分类）
std::string LanguageCenter::sentenceType(const std::string& s) const {
    const Tone t = parseTone(s);
    if (t.rhetorical) return "反问句";
    if (t.imperative) return "祈使句";
    if (t.question) return "疑问句";
    if (t.exclaim) return "感叹句";
    return "陈述句";
}

std::vector<std::string> LanguageCenter::compose(const std::string& s) const {
    // 词典切分（DP 选候选词，双轨·铁律26）：3字/2字/单字，得分=PMI，取总和最优
    const auto ch = charsOf(cleanStr(s));
    const std::size_t n = ch.size();
    const double N = totalFreq();
    using Seg = std::vector<std::string>;
    std::vector<double> dp(n + 1, -1e18);
    std::vector<Seg> path(n + 1);
    dp[0] = 0.0;
    for (std::size_t i = 1; i <= n; ++i) {
        double best = dp[i - 1];
        Seg bestPath = path[i - 1]; bestPath.push_back(ch[i - 1]);
        if (i >= 2) {
            const std::string w = ch[i - 2] + ch[i - 1];
            if (candidates_.count(w)) {
                const double pm = pmi(ch[i - 2], ch[i - 1], N);
                if (pm >= 1.5) {
                    const double sc = dp[i - 2] + pm;
                    if (sc > best) { best = sc; bestPath = path[i - 2]; bestPath.push_back(w); }
                }
            }
        }
        if (i >= 3) {
            const std::string w = ch[i - 3] + ch[i - 2] + ch[i - 1];
            if (candidates_.count(w)) {
                const double pm3 = std::min(pmi(ch[i - 3], ch[i - 2], N), pmi(ch[i - 2], ch[i - 1], N));
                if (pm3 >= 1.5) {
                    const double sc = dp[i - 3] + pm3;
                    if (sc > best) { best = sc; bestPath = path[i - 3]; bestPath.push_back(w); }
                }
            }
        }
        dp[i] = best; path[i] = bestPath;
    }
    return path[n];
}

std::vector<std::string> LanguageCenter::tokenize(const std::string& s) const {
    std::string cs;
    for (const char c : s)
        if (static_cast<unsigned char>(c) >= 0x80) cs += c;   // 保 UTF-8 多字节，丢 ASCII 标点
    std::vector<std::string> chars;
    for (std::size_t i = 0; i + 2 < cs.size(); i += 3) chars.push_back(cs.substr(i, 3));

    std::vector<std::string> out;
    for (std::size_t i = 0; i < chars.size();) {
        const auto& ch = chars[i];
        std::string hit;
        // 1. 先查问词（为什么/哪里/什么…）——"为"虽在虚词表，但"为什么"整体是问词
        for (const auto& w : kReserved) {
            const std::size_t n = w.size() / 3;
            if (i + n <= chars.size()) {
                std::string seg;
                for (std::size_t k = 0; k < n; ++k) seg += chars[i + k];
                if (seg == w) { hit = w; break; }
            }
        }
        if (hit.empty() && i + 2 < chars.size()) {
            const std::string nx2 = chars[i + 1] + chars[i + 2];
            if (kReserved2.count(nx2)) { out.push_back(ch); ++i; continue; }
        }
        // 修饰词并入：不/没/很/太/最/更 + 后接词 = 一个词（"不热"→"不热"）
        if (hit.empty() && kMod.count(ch) && i + 1 < chars.size()) {
            std::string nxt = chars[i + 1];
            if (i + 2 < chars.size() && vocab_.count(chars[i + 1] + chars[i + 2]))
                nxt = chars[i + 1] + chars[i + 2];
            out.push_back(ch + nxt);
            i += 1 + nxt.size() / 3;
            continue;
        }
        // 2. 虚词/停用字跳过
        if (hit.empty() && (kXuci.count(ch) || kStop.count(ch))) { ++i; continue; }
        // 3. 词表最长匹配：先 3 字，再 2 字
        if (hit.empty() && i + 2 < chars.size() && vocab_.count(chars[i] + chars[i + 1] + chars[i + 2]))
            hit = chars[i] + chars[i + 1] + chars[i + 2];
        if (hit.empty() && i + 1 < chars.size() && vocab_.count(chars[i] + chars[i + 1]))
            hit = chars[i] + chars[i + 1];
        if (!hit.empty()) { out.push_back(hit); i += hit.size() / 3; }
        else { out.push_back(ch); ++i; }
    }
    std::vector<std::string> filtered;
    for (const auto& t : out)
        if (!kTime.count(t)) filtered.push_back(t);
    return filtered;
}

void LanguageCenter::hear(const std::string& sentence) {
    brain_.hear(tokenize(sentence));
    brain_.hearEpisodic(sentence);   // 情景记忆：整句痕迹（回忆用）
    // v5 组词原料：存整句 + 字频 + 字对共现 + 左右语境（PMI/熵原料）
    std::string cs = cleanStr(sentence);
    if (cs.size() < 3) return;
    sentences_.push_back(cs);
    for (std::size_t i = 0; i + 2 < cs.size(); i += 3)
        freq_[cs.substr(i, 3)] += 1.0;
    for (std::size_t i = 0; i + 5 < cs.size(); i += 3) {
        const std::string ab = cs.substr(i, 6);
        co_[ab] += 1.0;
        if (i >= 3) left_[ab][cs.substr(i - 3, 3)] += 1.0;
        if (i + 8 < cs.size()) right_[ab][cs.substr(i + 6, 3)] += 1.0;
    }
}

void LanguageCenter::weld(const std::string& a, const std::string& b, double w) { brain_.weld(a, b, w); }
void LanguageCenter::weldCausal(const std::string& a, const std::string& b, double w) { brain_.weldCausal(a, b, w); }

std::string LanguageCenter::judge(const std::string& statement) const {
    // 集合法：内容词两两都要"同句共现"过（整句库查，不是相邻）
    // "早上朝西边"错：因为"早上"和"西边"从没在同一句（早上配东边，西边配下午）
    auto toks = tokenize(statement);
    for (const auto& t : kTime)          // 加回时间词（判断的关键）
        if (statement.find(t) != std::string::npos) toks.push_back(t);
    if (toks.size() < 2) return "对";
    const auto& eps = brain_.episodes();
    for (std::size_t i = 0; i < toks.size(); ++i) {
        for (std::size_t j = i + 1; j < toks.size(); ++j) {
            bool together = false;
            for (const auto& ep : eps) {
                if (ep.find(toks[i]) != std::string::npos &&
                    ep.find(toks[j]) != std::string::npos) { together = true; break; }
            }
            if (!together) return "错";   // 这对词从没同句过
        }
    }
    return "对";
}

std::string LanguageCenter::ask(const std::string& question, std::vector<std::string>* reason) {
    auto toks = tokenize(question);
    auto push = [&](const std::string& s) { if (reason) reason->push_back(s); };
    push("听：" + question);

    // 上下文联系器：代词（它/他/她）→ 当前话题（栈顶优先，其次上文实体）
    static const std::unordered_set<std::string> kPron3 = {
        "它", "他", "她", "它们", "他们", "她们"};
    const std::string topic = context_.subject().empty() ? context_.lastEntity()
                                                         : context_.subject();
    for (auto& t : toks) {
        if (kPron3.count(t) && !topic.empty()) {
            push("代词「" + t + "」→「" + topic + "」(话题)");
            t = topic;
        }
    }
    // 自我概念：你/您 → 我自己（思维链的起点：兮兮知道"我是谁"）
    bool selfRef = false;
    if (!self_.empty()) {
        for (auto& t : toks) {
            if (t == "你" || t == "您") {
                push("你→我（自我：「" + self_ + "」）");
                t = self_;
                selfRef = true;
            }
        }
    }
    context_.pushTurn(toks);                       // 队列：记这一轮
    // 栈：只在引入【新实体】时更新话题（不是代词、≥2 字、不等于当前话题）
    if (!toks.empty()) {
        const std::string& first = toks.front();
        if (first.size() >= 6 && !kPron3.count(first) && first != context_.subject())
            context_.pushSubject(first);
    }

    // 语气解析：招呼 → 回招呼（不查账本，也不倒联想池）
    const Tone tone = parseTone(question);
    if (tone.greeting) {
        std::string g;
        for (const auto& w : kGreeting)
            if (question.find(w) != std::string::npos) { g = w; break; }
        push("语气：招呼（" + g + "）");
        if (g.find("在") != std::string::npos) return "在呀";
        if (g.find("早") != std::string::npos) return "早呀";
        if (g.find("晚") != std::string::npos) return "晚安";
        if (g == "嗨" || g == "哈喽") return "嗨呀";
        return "你好呀";
    }

    std::string qw;
    std::size_t qi = toks.size();
    for (std::size_t i = 0; i < toks.size(); ++i)
        if (kQw.count(toks[i])) { qw = toks[i]; qi = i; break; }
    if (qw.empty()) {
        if (tone.question) {          // 是非问（吗/呢/？）：现在答不了，诚实说不知道
            push("是非问 → 答不了");
            return "（不知道）";
        }
        std::vector<std::string> trace;
        const auto pool = brain_.think(toks.empty() ? std::string() : toks.back(), &trace);
        std::string out;
        for (const auto& p : pool) { out += p; out += " "; }
        push("无问词 → 联想集合");
        return out;
    }

    if (qw == "为什么") {
        // 因果：果 = 问词后面的词（为什么"化"）；主语 = 首词；否定句走主语状态弧
        const std::string subject = (qi > 0 && toks[0] != qw) ? toks[0] : std::string();
        std::string effect = qi + 1 < toks.size() ? toks[qi + 1] : (qi > 0 ? toks[qi - 1] : "");
        const bool negated = question.find("没") != std::string::npos;
        auto inc = brain_.whySubject(subject, effect, negated);
        if (inc.empty()) return "（不知道）";
        push("因果弧（指向「" + effect + "」）");
        return "因为" + inc.front().first;
    }

    // 是字句：X是什么（动物）→ X是[身份]
    if (qw == "什么" && question.find("是") != std::string::npos) {
        push("是字句：问身份");
        if (selfRef) return "我是" + self_;              // 你是什么 → 我是小猫
        // 非自我：主语是什么 → 查账本给个候选
        const std::string subj = toks.empty() ? std::string() : toks.front();
        const auto& lg = brain_.ledger();
        if (subj != qw && lg.count(subj)) {
            auto cs = std::vector<std::pair<std::string, double>>(lg.at(subj).begin(), lg.at(subj).end());
            std::sort(cs.begin(), cs.end(), [](auto& a, auto& b) { return a.second > b.second; });
            return subj + "是" + cs.front().first;
        }
        return "（不知道）";
    }

    // —— 填空（什么）：坍缩 ——
    //   从【主语】的出边直接坍缩：谓语=含问题动词的边；宾语=主语最强的"非谓语"出边
    //   小鸡 出边{竹叶:10, 画:6.25} → 谓语"画" + 宾语"竹叶" = 小鸡画竹叶
    if (qw == "什么") {
        std::string subj = toks.empty() ? std::string() : toks.front();
        if (subj == qw) subj.clear();
        const std::string verb = (qi > 0) ? toks[qi - 1] : std::string();
        if (!subj.empty()) {
            const auto& ce = brain_.causal();
            const auto it = ce.find(subj);
            if (it != ce.end()) {
                std::string v, o;
                double ov = -1.0;
                for (const auto& [to, w] : it->second) {
                    if (w < 1.5) continue;
                    if (v.empty() && !verb.empty() && to.find(verb) != std::string::npos) {
                        v = to;                 // 谓语：含问题动词
                        continue;
                    }
                    if (w > ov) { ov = w; o = to; }   // 宾语：主语最强的非谓语出边
                }
                if (!v.empty()) {
                    push("坍缩：谓语「" + v + "」宾语「" + o + "」");
                    const std::string ans = (v == verb && !o.empty()) ? v + o : v;   // 光杆谓语才补宾语
                    if (selfRef) return "我" + ans;
                    return subj + ans;
                }
            }
        }
    }

    std::string anchor = qi > 0 ? toks[qi - 1]
                         : (qi + 1 < toks.size() ? toks[qi + 1] : std::string());
    const std::string subject = (qi > 0 && toks[0] != qw) ? toks[0] : std::string();
    if (!subject.empty() && brain_.rule(subject, anchor) > 0.0) anchor = subject;
    push("目标：补「" + qw + "」；起点=「" + anchor + "」");
    if (anchor.empty()) return "（不知道）";

    const auto& ledger = brain_.ledger();
    std::vector<std::pair<std::string, double>> cands;
    if (const auto it = ledger.find(anchor); it != ledger.end())
        for (const auto& [x, v] : it->second) cands.emplace_back(x, v);
    std::sort(cands.begin(), cands.end(),
              [](const auto& x, const auto& y) { return x.second > y.second; });
    if (qw == "谁") {
        const auto keep = cands; cands.clear();
        for (const auto& [x, v] : keep) if (kPerson.count(x)) cands.emplace_back(x, v);
        if (cands.empty()) cands = keep;
    } else if (qw == "哪" || qw == "哪儿") {
        const auto keep = cands; cands.clear();
        for (const auto& [x, v] : keep) if (kPlace.count(x)) cands.emplace_back(x, v);
        if (cands.empty()) cands = keep;
    }
    if (cands.empty()) return "（不知道）";
    // 主语过滤（论元约束的共现版）：候选既要跟锚点共现，也要跟主语共现
    //   小猫 吃 → 猫粮（小猫∩吃都有）；草（只跟"吃"，不跟"小猫"）被滤掉
    if (!subject.empty() && subject != anchor) {
        const auto keep = cands; cands.clear();
        for (const auto& [x, v] : keep)
            if (brain_.edge(subject, x) > 0.0 || brain_.rule(subject, x) > 0.0)
                cands.emplace_back(x, v);
        if (cands.empty()) cands = keep;   // 交集为空就退回，别误伤
    }
    push("联想候选：" + cands.front().first);
    if (selfRef) {                                   // 从"我"出发回答（第一人称）
        if (qw == "谁") return "我是" + cands.front().first;   // 我是小猫
        return "我" + anchor + cands.front().first;            // 我爱吃猫粮
    }
    return anchor + cands.front().first;
}

}  // namespace talk
}  // namespace xixi
