#include "Theme.h"
#include "ChordDetector.h"

const std::vector<Theme>& ThemeManager::themes()
{
    static const std::vector<Theme> t = {
        {   // 0 专业深色
            "Midnight",
            juce::Colour(0xff14171f), juce::Colour(0xff1d2230),
            juce::Colour(0xff2a3142), juce::Colour(0xff3b475e),
            juce::Colour(0xffe8ecf4), juce::Colour(0xff8b94a7),
            juce::Colour(0xff4fc3f7), juce::Colour(0xffffb74d),
            juce::Colour(0xff26303f), juce::Colour(0xff4fc3f7),   // arrow = noteActive
            juce::Colour(0xff4fc3f7), juce::Colour(0xff3a4358),
            juce::Colour(0xff4fc3f7), true
        },
        {   // 1 霓虹
            "Neon",
            juce::Colour(0xff0d0b1a), juce::Colour(0xff17122b),
            juce::Colour(0xff241b3d), juce::Colour(0xff3a2b5e),
            juce::Colour(0xfff3e9ff), juce::Colour(0xff9d8cc4),
            juce::Colour(0xff00e5ff), juce::Colour(0xffff2d95),
            juce::Colour(0xff1e1433), juce::Colour(0xffb388ff),
            juce::Colour(0xff00e5ff), juce::Colour(0xff2d2147),
            juce::Colour(0xffff2d95), true
        },
        {   // 2 浅色简洁
            "Paper",
            juce::Colour(0xfff4f5f8), juce::Colour(0xffffffff),
            juce::Colour(0xffe2e6ee), juce::Colour(0xffc4ccda),
            juce::Colour(0xff1f2733), juce::Colour(0xff6b7688),
            juce::Colour(0xff2f80ed), juce::Colour(0xff9b59b6),   // noteActive 蓝 / rootActive 紫
            juce::Colour(0xffeef2f8), juce::Colour(0xff27ae60),
            juce::Colour(0xff2f80ed), juce::Colour(0xffe4e9f2),
            juce::Colour(0xff2f80ed), false
        },
        {   // 3 蓝紫暮色
            "Dusk",
            juce::Colour(0xff1a1626), juce::Colour(0xff251e3a),
            juce::Colour(0xff332850), juce::Colour(0xff4a3a70),
            juce::Colour(0xffede5ff), juce::Colour(0xffa294c8),
            juce::Colour(0xff7c9cff), juce::Colour(0xffffa86b),
            juce::Colour(0xff2a2144), juce::Colour(0xffc58bff),
            juce::Colour(0xff7c9cff), juce::Colour(0xff382c58),
            juce::Colour(0xffffa86b), true
        },
        {   // 4 暖白
            "Warm",
            juce::Colour(0xfffaf6f0), juce::Colour(0xfffffdf9),
            juce::Colour(0xfff0e8dc), juce::Colour(0xffd9cfc0),
            juce::Colour(0xff4a4238), juce::Colour(0xff8d8377),
            juce::Colour(0xffe67e22), juce::Colour(0xff8d6e63),   // noteActive 橙 / rootActive 棕
            juce::Colour(0xfff7f0e6), juce::Colour(0xff2e86ab),
            juce::Colour(0xffe67e22), juce::Colour(0xfff0e8dc),
            juce::Colour(0xffe67e22), false
        },
        {   // 5 植物园：深绿底 + 白字
            "Botanica",
            juce::Colour(0xff0d1f14), juce::Colour(0xff14301f),
            juce::Colour(0xff1b3d28), juce::Colour(0xff2e5c3e),
            juce::Colour(0xffffffff), juce::Colour(0xff9fb8a6),
            juce::Colour(0xff6ddc8e), juce::Colour(0xfff4c95d),   // noteActive 新绿 / rootActive 金
            juce::Colour(0xff11291a), juce::Colour(0xff6ddc8e),   // arrow = noteActive
            juce::Colour(0xff8fe6ab), juce::Colour(0xff1f4930),
            juce::Colour(0xff2f7a4a), true
        },
    };
    return t;
}

int ThemeManager::defaultIndex() { return 0; }

const std::vector<int>& ThemeManager::circleSlotToPc()
{
    // 从顶部 C 开始顺时针纯五度：C G D A E B F# Db Ab Eb Bb F
    static const std::vector<int> v = { 0, 7, 2, 9, 4, 11, 6, 1, 8, 3, 10, 5 };
    return v;
}

int ThemeManager::pcToSlot(int pc)
{
    const auto& v = circleSlotToPc();
    for (int i = 0; i < (int) v.size(); ++i)
        if (v[i] == pc) return i;
    return -1;
}

const std::vector<int>& ThemeManager::chromaticSlotToPc()
{
    // 顶部 C 开始顺时针半音：C C# D D# E F F# G G# A A# B
    static const std::vector<int> v = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    return v;
}

const std::vector<int>& ThemeManager::slotToPcForMode(int circleMode)
{
    return circleMode == 1 ? chromaticSlotToPc() : circleSlotToPc();
}

int ThemeManager::pcToSlotForMode(int pc, int circleMode)
{
    const auto& v = slotToPcForMode(circleMode);
    for (int i = 0; i < (int) v.size(); ++i)
        if (v[i] == pc) return i;
    return -1;
}

juce::String ThemeManager::noteName(int pc, bool useFlats)
{
    static const char* sharps[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    static const char* flats[12]  = { "C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B" };
    return useFlats ? flats[pc] : sharps[pc];
}

juce::String ThemeManager::noteNameWithOctave(int midiNote, bool useFlats)
{
    return noteName(midiNote % 12, useFlats) + juce::String(midiNote / 12 - 1);
}

juce::String ThemeManager::romanDegree(int pc, int keyPc)
{
    // 以调式主音为 I，按大调音阶给罗马数字音级；非调内音用 b/# 前缀
    static const char* romans[12] = {
        "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"
    };
    const int k = (keyPc < 0) ? 0 : keyPc;   // “无”按 C 计算
    const int d = ((pc - k) % 12 + 12) % 12;
    return romans[d];
}

// 和弦性质 → 罗马数字后缀（大三和弦无后缀，小三和弦小写，减三加 °，半减加 ø）
struct RomanQuality { const char* suffix; const char* mark; bool lower; };
static const RomanQuality romanQualities[] =
{
    { "",       "",       false },   // 大三和弦      I
    { "m",      "",       true  },   // 小三和弦      i
    { "aug",    "+",      false },   // 增三和弦      III+
    { "dim",    "\xc2\xb0", true },  // 减三和弦      vii°      (U+00B0)
    { "sus2",   "sus2",   false },
    { "sus4",   "sus4",   false },
    { "5",      "5",      false },   // 强力和弦      I5
    { "maj7",   "maj7",   false },   // Imaj7
    { "m7",     "7",      true  },   // ii7
    { "7",      "7",      false },   // V7
    { "dim7",   "\xc2\xb0" "7", true }, // vii°7
    { "m7b5",   "\xc3\xb8" "7", true }, // viiø7     (U+00F8)
    { "maj6",   "6",      false },
    { "m6",     "6",      true  },
    { "7sus4",  "7sus4",  false },
    { "add9",   "add9",   false },
    { "madd9",  "add9",   true  },
    { "maj9",   "maj9",   false },
    { "m9",     "9",      true  },
    { "9",      "9",      false },
    { "11",     "11",     false },
    { "maj13",  "maj13",  false },
    { "m13",    "13",     true  },
    { "13",     "13",     false },
    // ---- 冷门 / 爵士类 ----
    { "mMaj7",   "maj7",     true  },  // i(maj7)
    { "maj7#5",  "maj7#5",   false },
    { "7#5",     "7#5",      false },
    { "7b5",     "7b5",      false },
    { "m7#5",    "7#5",      true  },
    { "dimMaj7", "\xc2\xb0" "(maj7)", true },  // vii°(maj7)
    { "maj7sus4","maj7sus4", false },
    { "7sus2",   "7sus2",    false },
    { "add11",   "add11",    false },
    { "madd11",  "add11",    true  },
    { "6/9",     "6/9",      false },
    { "m6/9",    "6/9",      true  },
    { "7b9",     "7b9",      false },
    { "7#9",     "7#9",      false },
    { "7#11",    "7#11",     false },
    { "maj9#11", "maj9#11",  false },
    { "9sus4",   "9sus4",    false },
    { "m11",     "11",       true  },
};

juce::String ThemeManager::chordName(int rootPc, int templateIndex, int bassPc,
                                     bool inversion, bool useFlats,
                                     int keyPc, int notation)
{
    // 单音不是和弦，两种记法下都用音名
    if (templateIndex == -2)
        return noteName(rootPc, useFlats);

    const auto& tpls = ChordDetector::getTemplates();
    if (templateIndex < 0 || templateIndex >= (int) tpls.size())
        return juce::String();  // 无法命名

    const juce::String suffix(tpls[templateIndex].suffix);

    // 级数记法：罗马数字 + 和弦性质符号 + 转位斜杠（I / ii7 / vii° / V7 / I/III）
    if (notation == 1)
    {
        juce::String r = romanDegree(rootPc, keyPc);
        bool lower = false;
        for (const auto& q : romanQualities)
        {
            if (suffix == q.suffix)
            {
                r += juce::String(juce::CharPointer_UTF8(q.mark));
                lower = q.lower;
                break;
            }
        }
        if (lower)
            r = r.toLowerCase();
        if (inversion && bassPc != rootPc)
            r += "/" + romanDegree(bassPc, keyPc);
        return r;
    }

    juce::String s = noteName(rootPc, useFlats) + suffix;
    if (inversion && bassPc != rootPc)
        s += "/" + noteName(bassPc, useFlats);
    return s;
}
