#include "Theme.h"
#include "AppFonts.h"
#include "ChordDetector.h"

const std::vector<Theme>& ThemeManager::themes()
{
    static const std::vector<Theme> t = {
        {   // 0 专业深色（原 Midnight：作为 Classic 预设的基色）
            "Classic",
            juce::Colour(0xff14171f), juce::Colour(0xff1d2230),
            juce::Colour(0xff2a3142), juce::Colour(0xff3b475e),
            juce::Colour(0xffe8ecf4), juce::Colour(0xff8b94a7),
            juce::Colour(0xff4fc3f7), juce::Colour(0xffffb74d),
            juce::Colour(0xff26303f), juce::Colour(0xff4fc3f7),   // arrow = noteActive
            juce::Colour(0xff4fc3f7), juce::Colour(0xff3a4358),
            juce::Colour(0xff4fc3f7),
            juce::Colour(0xff4fc3f7), juce::Colour(0xff2b4c7e), true
        },
        {   // 1 霓虹
            "Neon",
            juce::Colour(0xff0d0b1a), juce::Colour(0xff17122b),
            juce::Colour(0xff241b3d), juce::Colour(0xff3a2b5e),
            juce::Colour(0xfff3e9ff), juce::Colour(0xff9d8cc4),
            juce::Colour(0xff00e5ff), juce::Colour(0xffff2d95),
            juce::Colour(0xff1e1433), juce::Colour(0xffb388ff),
            juce::Colour(0xff00e5ff), juce::Colour(0xff2d2147),
            juce::Colour(0xffff2d95),
            juce::Colour(0xff00e5ff), juce::Colour(0xffff2d95), true
        },
        {   // 2 浅色简洁：纯白纸面
            "Paper",
            juce::Colour(0xffffffff), juce::Colour(0xfff6f7fa),
            juce::Colour(0xffe2e6ee), juce::Colour(0xffc4ccda),
            juce::Colour(0xff1f2733), juce::Colour(0xff6b7688),
            juce::Colour(0xff2f80ed), juce::Colour(0xff9b59b6),   // noteActive 蓝 / rootActive 紫
            juce::Colour(0xffeef2f8), juce::Colour(0xff27ae60),
            juce::Colour(0xff2f80ed), juce::Colour(0xffe4e9f2),
            juce::Colour(0xff2f80ed),
            juce::Colour(0xff9fc7ff), juce::Colour(0xfff2d6a8), false
        },
        {   // 3 蓝紫暮色
            "Dusk",
            juce::Colour(0xff1a1626), juce::Colour(0xff251e3a),
            juce::Colour(0xff332850), juce::Colour(0xff4a3a70),
            juce::Colour(0xffede5ff), juce::Colour(0xffa294c8),
            juce::Colour(0xff7c9cff), juce::Colour(0xffffa86b),
            juce::Colour(0xff2a2144), juce::Colour(0xffc58bff),
            juce::Colour(0xff7c9cff), juce::Colour(0xff382c58),
            juce::Colour(0xffffa86b),
            juce::Colour(0xff7c9cff), juce::Colour(0xffffa86b), true
        },
        {   // 4 暖白
            "Warm",
            juce::Colour(0xfffaf6f0), juce::Colour(0xfffffdf9),
            juce::Colour(0xfff0e8dc), juce::Colour(0xffd9cfc0),
            juce::Colour(0xff4a4238), juce::Colour(0xff8d8377),
            juce::Colour(0xffe67e22), juce::Colour(0xff8d6e63),   // noteActive 橙 / rootActive 棕
            juce::Colour(0xfff7f0e6), juce::Colour(0xff2e86ab),
            juce::Colour(0xffe67e22), juce::Colour(0xfff0e8dc),
            juce::Colour(0xffe67e22),
            juce::Colour(0xffffb066), juce::Colour(0xff8d6e63), false
        },
        {   // 5 植物园：深绿底 + 白字；中心圆与环带描边透明（不绘制）
            "Botanica",
            juce::Colour(0xff0d1f14), juce::Colour(0xff14301f),
            juce::Colour(0xff1b3d28), juce::Colour(0x002e5c3e),   // ringOutline 全透明
            juce::Colour(0xffffffff), juce::Colour(0xff9fb8a6),
            juce::Colour(0xff6ddc8e), juce::Colour(0xfff4c95d),   // noteActive 新绿 / rootActive 金
            juce::Colour(0x0011291a), juce::Colour(0xff6ddc8e),   // chordCenter 全透明 / arrow = noteActive
            juce::Colour(0xff8fe6ab), juce::Colour(0xff1f4930),
            juce::Colour(0xff2f7a4a),
            juce::Colour(0xff6ddc8e), juce::Colour(0xff2f7a4a), true
        },
        {   // 6 终端：黑底荧光绿
            "Terminal",
            juce::Colour(0xff070b07), juce::Colour(0xff0e150e),
            juce::Colour(0xff16210f), juce::Colour(0xff2b4a2b),
            juce::Colour(0xffc8ffc8), juce::Colour(0xff6f9a6f),
            juce::Colour(0xff39ff14), juce::Colour(0xffffd166),
            juce::Colour(0xff0b120b), juce::Colour(0xff39ff14),
            juce::Colour(0xff39ff14), juce::Colour(0xff16200f),
            juce::Colour(0xff1f7a2a),
            juce::Colour(0xff39ff14), juce::Colour(0xff1f7a2a), true
        },
        {   // 7 单色：纯灰阶（0.7.4：根音白、和弦音灰，二者互换）
            "Mono",
            juce::Colour(0xff121212), juce::Colour(0xff1c1c1c),
            juce::Colour(0xff262626), juce::Colour(0xff3d3d3d),
            juce::Colour(0xffeeeeee), juce::Colour(0xff9a9a9a),
            juce::Colour(0xffb8b8b8), juce::Colour(0xffffffff),
            juce::Colour(0xff1a1a1a), juce::Colour(0xffffffff),
            juce::Colour(0xffffffff), juce::Colour(0xff2a2a2a),
            juce::Colour(0xff4a4a4a),
            juce::Colour(0xffffffff), juce::Colour(0xff8a8a8a), true
        },
        {   // 8 极光：面板/环带底/中心圆都用半透明黑，背景极光能透出来
            "Aurora",
            juce::Colour(0xff131c36), juce::Colour(0x9c0a0f1c),
            juce::Colour(0x8c0d1424), juce::Colour(0xff2f3d68),
            juce::Colour(0xffeaf2ff), juce::Colour(0xff8fa3c8),
            juce::Colour(0xff56f2c8), juce::Colour(0xffb388ff),
            juce::Colour(0x99101830), juce::Colour(0xff56f2c8),
            juce::Colour(0xff7fe3ff), juce::Colour(0xff1a2440),
            juce::Colour(0xff2f5f8f),
            juce::Colour(0xff56f2c8), juce::Colour(0xffb388ff), true
        },
        {   // 9 亚麻：暖米白
            "Linen",
            juce::Colour(0xfff2ede4), juce::Colour(0xfffbf7f0),
            juce::Colour(0xffe6dccb), juce::Colour(0xffcbbfa9),
            juce::Colour(0xff3a332a), juce::Colour(0xff8a7f6d),
            juce::Colour(0xffa9714b), juce::Colour(0xff5f7a5a),
            juce::Colour(0xfff6f0e4), juce::Colour(0xffa9714b),
            juce::Colour(0xffb5651d), juce::Colour(0xffece3d5),
            juce::Colour(0xff9c6b3f),
            juce::Colour(0xffd8a06a), juce::Colour(0xff9c6b3f), false
        },
        {   // 10 蜜桃：粉 + 黄，浅色暖调
            "Peach",
            juce::Colour(0xfffff3ec), juce::Colour(0xfffffbf8),
            juce::Colour(0xffffd3bc), juce::Colour(0xfff2b99e),
            juce::Colour(0xff5b3a31), juce::Colour(0xffa68a7e),
            juce::Colour(0xffff6d8f), juce::Colour(0xffffc145),   // noteActive 粉 / rootActive 黄
            juce::Colour(0xffffe6d6), juce::Colour(0xffff88a2),
            juce::Colour(0xffffa24d), juce::Colour(0xffffe6d8),
            juce::Colour(0xffff9bb0),
            juce::Colour(0xffffb3c4), juce::Colour(0xffffe29a), false
        },
    };
    return t;
}

const std::vector<AppearancePreset>& ThemeManager::presets()
{
    static const std::vector<AppearancePreset> p = {
        // name          palette  circle  web   uiFont              titleFont            bg  bgI  anim  fps  chordFont           glow
        { "Classic",       0,       0,     false, AppFonts::NotoSans,  AppFonts::Salt,       0,  60,  2,   1 },
        { "Peach",         10,      1,     false, AppFonts::NotoSans,  AppFonts::Grotesk,    2,  70,  2,   1 },
        { "Neon Grid",     1,       1,     true,  AppFonts::NotoSans,  AppFonts::Orbitron,   1,  70,  3,   1 },
        { "Paper",         2,       0,     false, AppFonts::NotoSerif, AppFonts::Grotesk,    0,  55,  0,   0 },
        { "Botanica",      5,       1,     false, AppFonts::NotoSerif, AppFonts::SerifSC,    2,  60,  1,   1,  -1,                 1 },
        { "Pixel Arcade",  6,       1,     false, AppFonts::Unifont,   AppFonts::Arcade,     1,  65,  3,   0,  AppFonts::PressStart },
        { "Mono Studio",   7,       0,     false, AppFonts::NotoSans,  AppFonts::Mono,       0,  50,  1,   1 },
        { "Aurora",        8,       1,     true,  AppFonts::NotoSans,  AppFonts::Grotesk,    3,  85,  3,   1,  -1,                 1 },
    };
    return p;
}

juce::String ThemeManager::colourSlotName(int slot)
{
    switch (slot)
    {
        case Theme::Background:  return U8("背景");
        case Theme::Panel:       return U8("面板");
        case Theme::RingTrack:   return U8("环带底");
        case Theme::RingOutline: return U8("环带描边");
        case Theme::Text:        return U8("主文字");
        case Theme::TextDim:     return U8("次级文字");
        case Theme::NoteActive:  return U8("和弦音");
        case Theme::RootActive:  return U8("根音");
        case Theme::ChordCenter: return U8("中心圆");
        case Theme::Arrow:       return U8("箭头");
        case Theme::Accent:      return U8("强调色");
        case Theme::Button:      return U8("按钮");
        case Theme::BgGlow1:     return U8("背景光 1");
        case Theme::BgGlow2:     return U8("背景光 2");
        case Theme::SubPanel:    return U8("信息面板");
        default:                 return U8("主按钮");
    }
}

const std::array<int, Theme::numColours>& ThemeManager::colourSlotDisplayOrder()
{
    // 按「底色 → 文字与控件 → 五度圈 → 点缀」分组，每组 4 个排成一行
    static const std::array<int, Theme::numColours> order = {
        Theme::Background, Theme::Panel,      Theme::SubPanel,   Theme::Accent,
        Theme::Text,       Theme::TextDim,    Theme::Button,     Theme::ButtonOn,
        Theme::RingTrack,  Theme::RingOutline, Theme::NoteActive, Theme::RootActive,
        Theme::ChordCenter, Theme::Arrow,     Theme::BgGlow1,    Theme::BgGlow2
    };
    return order;
}

Theme ThemeManager::resolved(int paletteIndex, bool custom,
                             const std::array<juce::Colour, Theme::numColours>& overrides)
{
    Theme t = themes()[juce::jlimit(0, (int) themes().size() - 1, paletteIndex)];

    if (custom)
        for (int i = 0; i < Theme::numColours; ++i)
            t.slot(i) = overrides[(size_t) i];

    // 「和弦进行 / 当前音符」面板默认跟随面板色（未单独设置时）
    if (t.subPanel.isTransparent()) t.subPanel = t.panel;

    // 深浅由背景亮度推导，避免用户自定义后勾选框/图标不可读
    t.dark = t.background.getPerceivedBrightness() < 0.5f;
    return t;
}

int ThemeManager::defaultIndex() { return 0; }

Theme ThemeManager::withHueShift(const Theme& src, float degrees)
{
    if (std::abs(degrees) < 0.01f) return src;

    Theme t = src;
    const float shift = degrees / 360.0f;   // JUCE 的 hue 是 0..1 的一圈，不是角度
    for (int i = 0; i < Theme::numColours; ++i)
    {
        auto& c = t.slot(i);
        const float h = c.getHue() + shift;
        c = c.withHue(h - std::floor(h));
    }
    return t;
}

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

std::unique_ptr<juce::XmlElement> ThemeManager::userThemeToXml(const UserTheme& u)
{
    auto xml = std::make_unique<juce::XmlElement>("CircleChordTheme");
    xml->setAttribute("format", 1);
    xml->setAttribute("palette", u.palette);
    xml->setAttribute("circleStyle", u.circleStyle);
    xml->setAttribute("chordWeb", u.chordWeb);
    xml->setAttribute("uiFont", u.uiFont);
    xml->setAttribute("chordFont", u.chordFont);
    xml->setAttribute("titleFont", u.titleFont);
    xml->setAttribute("bgStyle", u.bgStyle);
    xml->setAttribute("bgIntensity", u.bgIntensity);
    xml->setAttribute("bgMotion", u.bgMotion);
    xml->setAttribute("animLevel", u.animLevel);
    xml->setAttribute("animFps", u.animFps);
    xml->setAttribute("hueShift", u.hueShift);
    xml->setAttribute("glowStyle", u.glowStyle);
    xml->setAttribute("bgImageFit", u.bgImageFit);

    juce::StringArray cols;
    for (int i = 0; i < Theme::numColours; ++i)
        cols.add(juce::String((juce::int64) (juce::uint32) u.colours[(size_t) i].getARGB()));
    xml->setAttribute("colours", cols.joinIntoString(","));

    return xml;
}

bool ThemeManager::userThemeFromXml(const juce::XmlElement& xml, UserTheme& out)
{
    if (! xml.hasTagName("CircleChordTheme")) return false;

    auto cols = juce::StringArray::fromTokens(xml.getStringAttribute("colours"), ",", "");
    if (cols.size() < 13) return false;                     // 文件损坏
    // 旧版主题文件只有 15 个颜色：缺失的槽位跟随「面板」色
    if (cols.size() < Theme::numColours)
    {
        const juce::String panelArgb = cols[Theme::Panel];
        while (cols.size() < Theme::numColours) cols.add(panelArgb);
    }

    for (int i = 0; i < Theme::numColours; ++i)
        out.colours[(size_t) i] = juce::Colour((juce::uint32) cols[i].getLargeIntValue());

    out.palette     = juce::jlimit(0, (int) themes().size() - 1, xml.getIntAttribute("palette", 0));
    out.circleStyle = juce::jlimit(0, 1, xml.getIntAttribute("circleStyle", 0));
    out.chordWeb    = xml.getBoolAttribute("chordWeb", false);
    out.uiFont      = juce::jlimit(0, AppFonts::numUiFonts - 1, xml.getIntAttribute("uiFont", 0));
    out.chordFont   = juce::jlimit(0, AppFonts::numUiFonts - 1,
                                   xml.getIntAttribute("chordFont", out.uiFont));
    out.titleFont   = juce::jlimit(0, AppFonts::numTitleFonts - 1, xml.getIntAttribute("titleFont", 0));
    out.bgStyle     = juce::jlimit(0, 4, xml.getIntAttribute("bgStyle", 0));
    out.bgIntensity = juce::jlimit(0, 100, xml.getIntAttribute("bgIntensity", 60));
    out.bgMotion    = xml.getBoolAttribute("bgMotion", true);
    out.animLevel   = juce::jlimit(0, 3, xml.getIntAttribute("animLevel", 2));
    out.animFps     = juce::jlimit(0, 1, xml.getIntAttribute("animFps", 1));
    out.hueShift    = juce::jlimit(-180, 180, xml.getIntAttribute("hueShift", 0));
    out.glowStyle   = juce::jlimit(0, 2, xml.getIntAttribute("glowStyle", 0));
    out.bgImageFit  = juce::jlimit(0, 3, xml.getIntAttribute("bgImageFit", 2));
    out.used        = true;
    return true;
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

