#pragma once

#include <JuceHeader.h>

struct Theme
{
    // 可自定义的颜色槽位（顺序即设置界面的色块顺序）
    enum ColourSlot
    {
        Background = 0, Panel, RingTrack, RingOutline, Text, TextDim,
        NoteActive, RootActive, ChordCenter, Arrow, Accent, Button, ButtonOn,
        BgGlow1, BgGlow2,          // 背景光色（网格线 / 渐变 / 极光 / 纸纹着色）
        SubPanel,                  // 「和弦进行 / 当前音符」面板底色（默认跟随 Panel）
        numColours
    };

    juce::String name;
    juce::Colour background;
    juce::Colour panel;
    juce::Colour ringTrack;      // 五度圈轨道
    juce::Colour ringOutline;
    juce::Colour text;
    juce::Colour textDim;
    juce::Colour noteActive;     // 普通激活音符
    juce::Colour rootActive;     // 和弦根音
    juce::Colour chordCenter;    // 中心和弦区
    juce::Colour arrow;          // 进行箭头
    juce::Colour accent;
    juce::Colour button;
    juce::Colour buttonOn;
    juce::Colour bgGlow1;         // 背景光色 1
    juce::Colour bgGlow2;         // 背景光色 2
    bool dark = true;             // 深色/浅色主题：用于勾选框、齿轮等控件的颜色适配
    // 默认透明（= 跟随 Panel），由 ThemeManager::resolved 兜底填充
    juce::Colour subPanel { juce::Colours::transparentBlack };      // 右侧两个信息面板

    juce::Colour& slot(int i)
    {
        switch (i)
        {
            case Background:  return background;
            case Panel:       return panel;
            case RingTrack:   return ringTrack;
            case RingOutline: return ringOutline;
            case Text:        return text;
            case TextDim:     return textDim;
            case NoteActive:  return noteActive;
            case RootActive:  return rootActive;
            case ChordCenter: return chordCenter;
            case Arrow:       return arrow;
            case Accent:      return accent;
            case Button:      return button;
            case BgGlow1:     return bgGlow1;
            case BgGlow2:     return bgGlow2;
            case SubPanel:    return subPanel;
            default:          return buttonOn;
        }
    }
    juce::Colour slot(int i) const { return const_cast<Theme*>(this)->slot(i); }

    juce::Colour* slotPtr(int i) { return &slot(i); }
};

// 外观预设：五轴的组合快照（配色 / 圈样式 / 背景 / 字体 / 动效）
struct AppearancePreset
{
    juce::String name;
    int palette = 0;
    int circleStyle = 0;     // 0=环带，1=点阵
    bool chordWeb = false;   // 点阵下的和声连线
    int uiFont = 0;
    int titleFont = 0;
    int bgStyle = 0;         // 0=纯色，1=网格，2=渐变，3=极光，4=图片（预设主题不使用图片）
    int bgIntensity = 60;    // 背景强度 0..100
    int animLevel = 2;       // 0=关，1=轻，2=标准，3=强
    int animFps = 1;         // 0=30Hz，1=60Hz
    int chordFont = -1;      // -1 = 跟随 uiFont（放在末尾，保持既有初始化顺序）
    int glowStyle = 0;       // 外发光：0=硬边，1=柔光，2=关闭（同样放在末尾）
};

// 用户自定义主题槽位（3 个）：保存一整套外观，可导出 / 导入成文件
struct UserTheme
{
    bool used = false;
    int palette = 0;                 // 保存时的基础配色（仅作记录）
    std::array<juce::Colour, Theme::numColours> colours {};
    int circleStyle = 0;
    bool chordWeb = false;
    int uiFont = 0, chordFont = 0, titleFont = 0;
    int bgStyle = 0, bgIntensity = 60;
    bool bgMotion = true;
    int animLevel = 2, animFps = 1;
    int hueShift = 0;                // 整体色相偏移 -180..180
    int glowStyle = 0;               // 外发光：0=硬边，1=柔光，2=关闭（放末尾）
    int bgImageFit = 2;              // 图片背景适应方式：0=拉伸，1=适应，2=填充，3=平铺（放末尾）

    bool matches(const UserTheme& o) const
    {
        if (palette != o.palette || circleStyle != o.circleStyle || chordWeb != o.chordWeb
            || uiFont != o.uiFont || chordFont != o.chordFont || titleFont != o.titleFont
            || bgStyle != o.bgStyle || bgIntensity != o.bgIntensity || bgMotion != o.bgMotion
            || animLevel != o.animLevel || animFps != o.animFps
            || hueShift != o.hueShift || glowStyle != o.glowStyle
            || bgImageFit != o.bgImageFit)
            return false;

        for (int i = 0; i < Theme::numColours; ++i)
            if (colours[(size_t) i] != o.colours[(size_t) i])
                return false;

        return true;
    }
};

class ThemeManager
{
public:
    static const std::vector<Theme>& themes();          // 10 套调色板
    static int defaultIndex();

    static const std::vector<AppearancePreset>& presets();   // 8 套预设
    static juce::String colourSlotName(int slot);            // 颜色槽位名称（不翻译）

    // 设置界面里 16 个色块的展示顺序（只影响界面排布，不影响枚举值与存档索引）
    static const std::array<int, Theme::numColours>& colourSlotDisplayOrder();

    // 由调色板 + 自定义颜色覆盖得到实际使用的主题
    static Theme resolved(int paletteIndex, bool custom,
                          const std::array<juce::Colour, Theme::numColours>& overrides);

    // 整体色相偏移（-180..180 度），用于「整体色相偏移」滑杆
    static Theme withHueShift(const Theme& src, float degrees);

    // 五度圈：slot 0..11（从顶部顺时针）对应的 pitch class
    static const std::vector<int>& circleSlotToPc();
    static int pcToSlot(int pc);

    // 半度圈（半音顺排）：顶部 C 顺时针 C C# D D# ...
    static const std::vector<int>& chromaticSlotToPc();

    // 按圈模式（0=五度圈，1=半度圈）返回 slot 映射
    static const std::vector<int>& slotToPcForMode(int circleMode);
    static int pcToSlotForMode(int pc, int circleMode);

    // 音名
    static juce::String noteName(int pc, bool useFlats);
    static juce::String noteNameWithOctave(int midiNote, bool useFlats);

    // 和弦显示名
    // keyPc: 调式主音（-1 表示“无”，此时级数按 C 计算）
    // notation: 0=音名，1=级数
    static juce::String chordName(int rootPc, int templateIndex, int bassPc,
                                  bool inversion, bool useFlats,
                                  int keyPc = -1, int notation = 0);

    // 和弦级数标记（罗马数字）：以调式主音为 I，如 I / ii7 / vii° / V7 / I/III
    static juce::String romanDegree(int pc, int keyPc);

    // 用户主题 ↔ 文件（.cctheme，本质是一个 XML 文本）
    static std::unique_ptr<juce::XmlElement> userThemeToXml(const UserTheme& u);
    static bool userThemeFromXml(const juce::XmlElement& xml, UserTheme& out);
};

