#pragma once

#include <JuceHeader.h>
#include "BinaryData.h"
#include "Localization.h"

// 捆绑字体的注册表：正文 / 和弦 / 标题 三类字体可独立切换。
// 所有 font()/displayFont()/chordFont() 调用点无需改动，统一走当前选择。
// 拉丁专用字体（Inter / JetBrains Mono）只在界面语言为英文时出现在列表里。
class AppFonts
{
public:
    enum UiFont    { NotoSans = 0, NotoSerif, Unifont, Inter, UiMono, PressStart, numUiFonts };
    enum TitleFont { Salt = 0, Orbitron, Grotesk, Mono, Arcade, SerifSC, numTitleFonts };

    static juce::String uiFontName(int id)
    {
        switch (id)
        {
            case NotoSerif: return "Noto Serif SC";
            case Unifont:   return "Unifont";
            case Inter:     return "Inter";
            case UiMono:    return "JetBrains Mono";
            case PressStart:return "Press Start 2P";
            default:        return "Noto Sans SC";
        }
    }

    static juce::String titleFontName(int id)
    {
        switch (id)
        {
            case Orbitron: return "Orbitron";
            case Grotesk:  return "Space Grotesk";
            case Mono:     return "JetBrains Mono";
            case Arcade:   return "Press Start 2P";
            case SerifSC:  return "Noto Serif SC";
            default:       return "Salt";
        }
    }

    // 只有拉丁字形的字体：中文语言下不能做正文字体，但仍可用作和弦/标题字体
    static bool isLatinOnly(int id) { return id == Inter || id == UiMono || id == PressStart; }

    // 正文（界面文字）：中文语言下排除纯拉丁字体；像素字体只用于和弦
    static bool uiAllowed(int id)
    {
        if (id < 0 || id >= numUiFonts) return false;
        if (id == PressStart) return false;
        if (isLatinOnly(id) && Loc::get() != Loc::English) return false;
        return true;
    }

    // 和弦字体：任何语言下都允许（和弦名是拉丁字符）
    static bool chordAllowed(int id) { return id >= 0 && id < numUiFonts; }

    static bool isAvailable(int id) { return uiAllowed(id); }

    // 当前语言下可选的正文字体 id 列表
    static std::vector<int> availableUiFonts()
    {
        std::vector<int> v;
        for (int i = 0; i < numUiFonts; ++i)
            if (uiAllowed(i)) v.push_back(i);
        return v;
    }

    // 全部字体 id（设置里始终全部显示，仅按语言置灰）
    static std::vector<int> allUiFonts()
    {
        std::vector<int> v;
        for (int i = 0; i < numUiFonts; ++i) v.push_back(i);
        return v;
    }

    static void setFonts(int ui, int chord, int title)
    {
        uiCurrent    = uiAllowed(ui) ? ui : NotoSans;
        chordCurrent = chordAllowed(chord) ? chord : uiCurrent;
        titleCurrent = juce::jlimit(0, numTitleFonts - 1, title);
    }

    static int uiId() { return uiCurrent; }
    static int chordId() { return chordCurrent; }
    static int titleId() { return titleCurrent; }

    // 不同字体的视觉大小差别很大：统一换算到「看起来一样大」
    static float uiScale(int id)
    {
        switch (id)
        {
            case NotoSans:  return 1.10f;
            case NotoSerif: return 1.12f;
            case Unifont:   return 0.88f;
            case Inter:     return 1.06f;
            case UiMono:    return 1.02f;
            case PressStart:return 0.66f;   // 像素字体字面大、字宽大，整体压小
            default:        return 1.08f;
        }
    }

    static float titleScale(int id)
    {
        switch (id)
        {
            case Arcade: return 0.90f;
            case Salt:   return 0.98f;
            case SerifSC:return 0.96f;
            default:     return 1.00f;
        }
    }

    // 按指定 id 取字体（设置界面预览用）
    static juce::Font uiFont(int id, float height, bool bold = false)
    {
        juce::Font f(uiTypeface(id, bold));
        f.setHeight(height * uiScale(id));
        return f;
    }

    static juce::Font titleFont(int id, float height)
    {
        juce::Font f(titleTypeface(id));
        f.setHeight(height * titleScale(id));
        return f;
    }

    // 正文（界面文字）；bold 时优先用真实粗体文件（无粗体则退回常规字重）
    static juce::Font font(float height, bool bold = false)
    {
        return uiFont(uiCurrent, height, bold);
    }

    // 五度圈上的音名 / 和弦名
    static juce::Font chordFont(float height, bool bold = false)
    {
        return uiFont(chordCurrent, height, bold);
    }

    // 标题字体（每个标题字体只有一个字重）
    static juce::Font displayFont(float height)
    {
        return titleFont(titleCurrent, height);
    }

    // 缺 ♭ ♯ 字形的字体（Inter / JetBrains Mono / Press Start 2P）：退回 ASCII 的 b / #
    static bool lacksMusicalSymbols(int id)
    {
        return id == Inter || id == UiMono || id == PressStart;
    }

    static juce::String musicalText(int id, const juce::String& s)
    {
        if (! lacksMusicalSymbols(id))
            return s;
        auto t = s;
        t = t.replaceCharacter((juce::juce_wchar) 0x266d, 'b');
        t = t.replaceCharacter((juce::juce_wchar) 0x266f, '#');
        return t;
    }

    static juce::String musicalText(const juce::String& s) { return musicalText(chordCurrent, s); }

private:
    inline static int uiCurrent    = NotoSans;
    inline static int chordCurrent = NotoSans;
    inline static int titleCurrent = Salt;

    static juce::Typeface::Ptr makeTypeface(const void* data, size_t size)
    {
        return juce::Typeface::createSystemTypefaceFor(data, size);
    }

    static juce::Typeface::Ptr uiTypeface(int id, bool bold)
    {
        static std::array<juce::Typeface::Ptr, numUiFonts> regular;
        static std::array<juce::Typeface::Ptr, numUiFonts> heavy;
        static bool init = false;

        if (! init)
        {
            regular[NotoSans]  = makeTypeface(BinaryData::UISansR_ttf,   BinaryData::UISansR_ttfSize);
            regular[NotoSerif] = makeTypeface(BinaryData::UISerifR_ttf,  BinaryData::UISerifR_ttfSize);
            regular[Unifont]   = makeTypeface(BinaryData::UIPixel_ttf,   BinaryData::UIPixel_ttfSize);
            regular[Inter]     = makeTypeface(BinaryData::UILatinR_ttf,  BinaryData::UILatinR_ttfSize);
            regular[UiMono]    = makeTypeface(BinaryData::UIMono_ttf,    BinaryData::UIMono_ttfSize);
            regular[PressStart]= makeTypeface(BinaryData::TitleArcade_ttf, BinaryData::TitleArcade_ttfSize);

            heavy[NotoSans]    = makeTypeface(BinaryData::UISansB_ttf,   BinaryData::UISansB_ttfSize);
            heavy[NotoSerif]   = makeTypeface(BinaryData::UISerifB_ttf,  BinaryData::UISerifB_ttfSize);
            heavy[Unifont]     = regular[Unifont];
            heavy[Inter]       = makeTypeface(BinaryData::UILatinB_ttf,  BinaryData::UILatinB_ttfSize);
            heavy[UiMono]      = makeTypeface(BinaryData::UIMonoB_ttf,   BinaryData::UIMonoB_ttfSize);
            heavy[PressStart]  = regular[PressStart];                     // 只有一个字重
            init = true;
        }

        auto& arr = bold ? heavy : regular;
        auto& tf = arr[(size_t) juce::jlimit(0, numUiFonts - 1, id)];
        if (tf == nullptr) tf = regular[NotoSans];
        return tf;
    }

    static juce::Typeface::Ptr titleTypeface(int id)
    {
        static std::array<juce::Typeface::Ptr, numTitleFonts> cache;
        static bool init = false;

        if (! init)
        {
            cache[Salt]     = makeTypeface(BinaryData::SaltBold2_ttf,     BinaryData::SaltBold2_ttfSize);
            cache[Orbitron] = makeTypeface(BinaryData::TitleOrbitron_ttf, BinaryData::TitleOrbitron_ttfSize);
            cache[Grotesk]  = makeTypeface(BinaryData::TitleGrotesk_ttf,  BinaryData::TitleGrotesk_ttfSize);
            cache[Mono]     = makeTypeface(BinaryData::TitleMono_ttf,     BinaryData::TitleMono_ttfSize);
            cache[Arcade]   = makeTypeface(BinaryData::TitleArcade_ttf,   BinaryData::TitleArcade_ttfSize);
            cache[SerifSC]  = makeTypeface(BinaryData::UISerifB_ttf,      BinaryData::UISerifB_ttfSize);
            init = true;
        }

        auto& tf = cache[(size_t) juce::jlimit(0, numTitleFonts - 1, id)];
        return tf != nullptr ? tf : cache[Salt];
    }
};
