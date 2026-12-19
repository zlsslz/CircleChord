#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "CircleOfFifths.h"
#include "Theme.h"
#include "AppFonts.h"
#include "Background.h"
#include "Localization.h"

// 统一按钮/下拉/菜单的中文字体（JUCE 无 TextButton::setFont，靠 LookAndFeel 注入）
class AppButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    juce::Font getTextButtonFont(juce::TextButton&, int /*buttonHeight*/) override
    {
        return AppFonts::font(15.0f);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override
    {
        return AppFonts::font(14.5f);
    }

    juce::Font getPopupMenuFont() override
    {
        return AppFonts::font(14.5f);
    }

    juce::Font getLabelFont(juce::Label&) override
    {
        return AppFonts::font(14.5f);
    }

    // JUCE 7 无 getToggleButtonFont 虚函数，覆写 drawToggleButton 注入中文字体
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override
    {
        if (button.hasKeyboardFocus(true))
        {
            g.setColour(button.findColour(juce::TextEditor::focusedOutlineColourId));
            g.drawRect(0, 0, button.getWidth(), button.getHeight());
        }

        float fontSize = juce::jmin(15.0f, (float) button.getHeight() * 0.75f);
        const float tickWidth = fontSize * 1.1f;

        drawTickBox(g, button, 4.0f, ((float) button.getHeight() - tickWidth) * 0.5f,
                    tickWidth, tickWidth,
                    button.getToggleState(), button.isEnabled(),
                    shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

        g.setColour(button.findColour(juce::ToggleButton::textColourId));
        g.setFont(AppFonts::font(fontSize));

        if (! button.isEnabled())
            g.setOpacity(0.5f);

        g.drawFittedText(button.getButtonText(),
                         button.getLocalBounds().withTrimmedLeft(juce::roundToInt(tickWidth) + 5)
                                                .withTrimmedRight(2),
                         juce::Justification::centredLeft, 10);
    }
};

// 单色 SVG 图标工具：把 currentColor 换成指定颜色（JUCE 对 currentColor 会解析成透明）
namespace Icons
{
    inline juce::String hexOf (juce::Colour c)
    {
        return "#" + juce::String::toHexString ((int) c.getRed()).paddedLeft ('0', 2)
                   + juce::String::toHexString ((int) c.getGreen()).paddedLeft ('0', 2)
                   + juce::String::toHexString ((int) c.getBlue()).paddedLeft ('0', 2);
    }

    inline std::unique_ptr<juce::Drawable> tinted (const void* data, size_t dataSize, juce::Colour c)
    {
        std::unique_ptr<juce::Drawable> d;

        if (data != nullptr && dataSize > 0)
        {
            auto svg = juce::String::createStringFromData (data, (int) dataSize)
                           .replace ("currentColor", hexOf (c));

            if (auto xml = juce::XmlDocument::parse (svg))
                if (xml->hasTagName ("svg"))
                    d = juce::Drawable::createFromSVG (*xml);
        }

        if (d != nullptr)
            d->replaceColour (juce::Colours::black, c);   // 兜底：字面黑色也换掉

        return d;
    }
}

// 单色 SVG 图标按钮：矢量绘制（高 DPI 清晰），按主题色重新上色，悬停有淡色底
class IconButton : public juce::Button
{
public:
    IconButton(const void* svgData, size_t svgDataSize, const juce::String& name)
        : juce::Button(name), data(svgData), dataSize(svgDataSize)
    {
        setClickingTogglesState(false);
        rebuild();
    }

    void setIconColour(juce::Colour c)
    {
        if (c == iconColour) return;
        iconColour = c;
        rebuild();
        repaint();
    }

    void setIconSize(float px) { iconSize = px; repaint(); }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat();
        if (over || down)
        {
            g.setColour(iconColour.withAlpha(down ? 0.20f : 0.10f));
            g.fillRoundedRectangle(b.reduced(1.0f), 7.0f);
        }
        if (drawable != nullptr)
            drawable->drawWithin(g, b.withSizeKeepingCentre(iconSize, iconSize),
                                 juce::RectanglePlacement::centred, 1.0f);
    }

private:
    void rebuild()
    {
        drawable = Icons::tinted (data, dataSize, iconColour);
    }

    const void* data;
    size_t dataSize;
    std::unique_ptr<juce::Drawable> drawable;
    juce::Colour iconColour { juce::Colours::white };
    float iconSize = 18.0f;
};

// 图标 + 文字的次要按钮（设置里的复制/导出/清空）
class CjkLookAndFeel : public AppButtonLookAndFeel
{
public:
    // 「语言」下拉里有「中文」二字：一律用 Noto Sans 绘制，避免当前英文字体缺字
    juce::Font getComboBoxFont(juce::ComboBox&) override { return AppFonts::uiFont(AppFonts::NotoSans, 14.5f); }
    juce::Font getPopupMenuFont() override                 { return AppFonts::uiFont(AppFonts::NotoSans, 14.5f); }
};

class IconTextButton : public juce::Button
{
public:
    IconTextButton(const void* svgData, size_t svgDataSize, const juce::String& name)
        : juce::Button(name), data(svgData), dataSize(svgDataSize)
    {
        setClickingTogglesState(false);
        rebuild();
    }

    void setColours(juce::Colour bg, juce::Colour border, juce::Colour fg)
    {
        bgColour = bg;
        borderColour = border;
        if (fg != fgColour)
        {
            fgColour = fg;
            rebuild();
        }
        repaint();
    }

    void setSubtitle(const juce::String& s)
    {
        if (sub != s) { sub = s; repaint(); }
    }

    // 字号（与「和弦进行」列表统一用 13pt）
    void setTextHeight(float h)
    {
        if (h != textHeight) { textHeight = h; repaint(); }
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced(0.5f);

        g.setColour(over || down ? bgColour.brighter(down ? 0.05f : 0.12f) : bgColour);
        g.fillRoundedRectangle(b, 8.0f);

        g.setColour(over ? borderColour.withAlpha(0.85f) : borderColour.withAlpha(0.5f));
        g.drawRoundedRectangle(b, 8.0f, 1.0f);

        const float iconSize = 18.0f;
        auto icon = juce::Rectangle<float>(b.getX() + 12.0f,
                                           b.getCentreY() - iconSize * 0.5f,
                                           iconSize, iconSize);
        if (drawable != nullptr)
            drawable->drawWithin(g, icon, juce::RectanglePlacement::centred, 1.0f);

        auto textArea = b.withTrimmedLeft(12.0f + iconSize + 6.0f).withTrimmedRight(8.0f);

        if (sub.isEmpty())
        {
            g.setColour(fgColour.withAlpha(down ? 0.75f : 1.0f));
            g.setFont(AppFonts::font(textHeight));
            g.drawText(getButtonText(), textArea, juce::Justification::centred, false);
        }
        else
        {
            // 两行都锚在垂直中线上，行距收紧，避免中间出现大空隙
            const float mid = textArea.getCentreY();

            g.setColour(fgColour.withAlpha(down ? 0.75f : 1.0f));
            g.setFont(AppFonts::font(14.5f));
            g.drawText(getButtonText(), textArea.withY(mid - 20.0f).withHeight(18.0f),
                       juce::Justification::centredLeft, false);

            g.setColour(fgColour.withAlpha(0.62f));
            g.setFont(AppFonts::font(12.5f));
            g.drawText(sub, textArea.withY(mid + 1.0f).withHeight(17.0f),
                       juce::Justification::centredLeft, false);
        }
    }

private:
    void rebuild() { drawable = Icons::tinted(data, dataSize, fgColour); }

    const void* data;
    size_t dataSize;
    juce::String sub;
    float textHeight = 15.0f;
    std::unique_ptr<juce::Drawable> drawable;
    juce::Colour bgColour { 0xff2a2f3a }, borderColour { 0xff3a4150 }, fgColour { juce::Colours::white };
};

// 设置里的迷你和弦进行列表（固定行数，样式与主界面面板一致）
class MiniProgressionList : public juce::Component, private juce::Timer
{
public:
    MiniProgressionList(CircleChordProcessor& p, const Theme*& t, int rowCount)
        : proc(p), theme(t), maxRows(rowCount)
    {
        setInterceptsMouseClicks(false, false);
    }

    void paint(juce::Graphics& g) override
    {
        if (theme == nullptr) return;

        auto b = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(theme->button);
        g.fillRoundedRectangle(b, 8.0f);
        g.setColour(theme->ringOutline.withAlpha(0.5f));
        g.drawRoundedRectangle(b, 8.0f, 1.0f);

        auto entries = proc.getHistory().snapshot();
        const int rowH = 26;
        const int top = 6;
        const int start = juce::jmax(0, (int) entries.size() - maxRows);
        int idx = 0;

        for (int i = (int) entries.size() - 1; i >= start && idx < maxRows; --i, ++idx)
        {
            const auto& e = entries[i];
            const juce::String label = ThemeManager::chordName(e.rootPc, e.templateIndex,
                                                               e.bassPc, e.inversion,
                                                               proc.getUseFlats(),
                                                               proc.getKey(), proc.getChordNotation());
            const int rowY = top + idx * rowH;

            if (idx == 0)
            {
                g.setColour(theme->accent.withAlpha(0.18f));
                g.fillRoundedRectangle(6.0f, (float) rowY, (float) getWidth() - 12.0f,
                                       (float) rowH - 4, 6.0f);
            }

            g.setColour(idx == 0 ? theme->accent : theme->textDim);
            g.setFont(AppFonts::font(13.0f, idx == 0));
            g.drawText((i == 0 ? U8("• ") : juce::String(i + 1) + "  ") + label,
                       12, rowY, getWidth() - 20, rowH - 4, juce::Justification::left);
        }

        if (entries.empty())
        {
            g.setColour(theme->textDim);
            g.setFont(AppFonts::font(12.5f));
            g.drawText(Loc::tr("弹奏和弦后在此显示"), getLocalBounds(), juce::Justification::centred);
        }
    }

private:
    void visibilityChanged() override
    {
        if (isShowing()) startTimerHz(20);
        else            stopTimer();
    }

    void timerCallback() override { repaint(); }

    CircleChordProcessor& proc;
    const Theme*& theme;
    int maxRows;
};

using ConfirmRequest = std::function<void (std::function<void()>)>;   // 请求二次确认，参数是确认后执行的动作

// 自绘的和弦进行历史面板（底部带复制/导出）
class HistoryPanel : public juce::Component
{
public:
    HistoryPanel(CircleChordProcessor& p, const Theme*& t, bool& flats, ConfirmRequest confirm);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void refresh();      // 主题/语言变化后刷新按钮样式与文案

private:
    CircleChordProcessor& proc;
    const Theme*& theme;
    bool& useFlats;
    ConfirmRequest confirmRequest;

    IconButton copyButton   { BinaryData::copy_svg,   BinaryData::copy_svgSize,   U8("复制") };
    IconButton exportButton { BinaryData::save_svg,   BinaryData::save_svgSize,   U8("导出") };
    IconButton clearButton  { BinaryData::trash_svg,  BinaryData::trash_svgSize,  U8("清空") };
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::String toast;
    double toastUntilMs = 0.0;

    void showToast(const juce::String& text);
};

// 通用右上角 X 关闭按钮
class CloseXButton : public juce::Button
{
public:
    CloseXButton() : juce::Button("X") { setClickingTogglesState(false); }

    void setXColour(juce::Colour c) { xColour = c; repaint(); }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat();
        if (over || down)
        {
            g.setColour(xColour.withAlpha(0.15f));
            g.fillRoundedRectangle(b, 6.0f);
        }
        g.setColour(xColour.withAlpha(down ? 0.6f : 1.0f));
        auto p = b.reduced(10.0f);
        g.drawLine(p.getX(), p.getY(), p.getRight(), p.getBottom(), 2.0f);
        g.drawLine(p.getRight(), p.getY(), p.getX(), p.getBottom(), 2.0f);
    }

private:
    juce::Colour xColour = juce::Colours::white;
};

// 通用选择卡片：标题 + 副标题 + 可选色点（预设 / 调色板 / 字体 / 圈样式共用）
class CardButton : public juce::Button
{
public:
    CardButton(const juce::String& title, const juce::String& subtitle);

    void setDetails(const juce::String& title, const juce::String& subtitle);
    void setDots(const juce::Array<juce::Colour>& colours);
    void setTitleFont(const juce::Font& f);      // 字体预览用
    void setSelected(bool s);
    void applyTheme(const Theme* t);

    void paintButton(juce::Graphics& g, bool over, bool down) override;

private:
    juce::String caption, sub;
    juce::Array<juce::Colour> dots;
    juce::Font titleFont;
    bool customTitleFont = false;   // 是否用卡片专属字体（默认走界面正文字体）
    juce::Colour bg { 0xff2a2f3a }, border { 0xff3a4150 }, fg { juce::Colours::white },
                 dim { 0xff9aa3b2 }, accent { juce::Colours::cyan };
    bool selected = false;
};

// 单个颜色槽位色块（点击弹出 ColourSelector）
class SwatchButton : public juce::Button
{
public:
    SwatchButton(const juce::String& name);
    void setSwatch(juce::Colour c, const juce::String& label);
    void applyTheme(const Theme* t);
    void paintButton(juce::Graphics& g, bool over, bool down) override;

private:
    juce::Colour colour { juce::Colours::grey };
    juce::String text;
    juce::Colour textColour { juce::Colours::white }, borderColour { juce::Colours::grey };
};

// 设置卡片内容：左侧标签栏 + 右侧分页
class SettingsContent : public juce::Component
{
public:
    SettingsContent(CircleChordProcessor& p, const Theme*& t,
                    std::function<void()> changedCb,
                    std::function<void()> titleClickedCb,
                    std::function<void()> languageChangedCb,
                    ConfirmRequest confirm,
                    bool& egg);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;

    void refresh();        // 按当前主题刷新控件配色
    void rebuildTexts();   // 语言切换后重设文案与条目
    void setTab(int t);    // 由设置弹窗左侧标签栏调用

    int getContentHeight() const { return contentH; }
    int getCurrentTab() const { return currentTab; }

    // 左栏顺序：选项 / 显示 / 主题 / 自定义外观 / 关于
    enum Tab { TabOptions = 0, TabDisplay, TabTheme, TabAppearance, TabAbout, numTabs };

private:
    void syncControls();
    void syncUserCards();
    void updateBgImageBtnText();
    void rebuildKeyItems();
    void rebuildFontCards();
    void updateSelection();
    void styleCombo(juce::ComboBox& c);
    void styleSlider(juce::Slider& s);
    void styleToggle(juce::ToggleButton& b);
    void styleBtn(juce::TextButton& b, bool primary);
    juce::String tabSubtitle(int t) const;          // 用标题字体绘制的页面副标题
    void layoutOptions(int x, int w);
    void layoutDisplay(int x, int w);
    void layoutTheme(int x, int w);
    void layoutAppearance(int x, int w);
    void layoutAbout(int x, int w);

    CircleChordProcessor& proc;
    const Theme*& theme;
    std::function<void()> onChanged;
    std::function<void()> onTitleClick;   // 关于页点击大标题：切换彩蛋
    std::function<void()> onLanguageChanged;
    ConfirmRequest confirmRequest;
    bool& titleEgg;

    AppButtonLookAndFeel laf;
    CjkLookAndFeel cjkLaf;          // 只给「语言」下拉用

    int currentTab = TabOptions;
    int contentH = 420;

    // 预设 / 调色板 / 字体 / 圈样式卡片
    std::array<std::unique_ptr<CardButton>, 8> presetCards;
    std::array<std::unique_ptr<CardButton>, 11> paletteCards;
    std::array<std::unique_ptr<CardButton>, AppFonts::numUiFonts> bodyFontCards;
    std::array<std::unique_ptr<CardButton>, AppFonts::numUiFonts> chordFontCards;
    std::array<std::unique_ptr<CardButton>, AppFonts::numTitleFonts> titleFontCards;
    std::array<std::unique_ptr<CardButton>, 2> styleCards;
    std::vector<int> bodyIds, chordIds;   // 当前语言下可选的字体 id

    // 自定义颜色
    std::array<std::unique_ptr<SwatchButton>, Theme::numColours> swatches;
    juce::ToggleButton customToggle;

    // 用户自定义主题槽（3 个，位于「主题」页）+ 导出 / 导入
    std::array<std::unique_ptr<CardButton>, CircleChordProcessor::numUserThemes> userCards;
    std::array<std::unique_ptr<IconTextButton>, CircleChordProcessor::numUserThemes> userSaveBtns;
    std::unique_ptr<IconTextButton> themeExportBtn, themeImportBtn;
    std::unique_ptr<juce::FileChooser> themeChooser;
    juce::String themeStatus;      // 导入失败等提示（显示在主题页底部）

    // 五度圈 / 功能页
    juce::ToggleButton chordWebToggle;
    juce::ComboBox keyBox, modeBox, circleBox, notationBox, langBox, arrowColorBox, glowBox;
    juce::ToggleButton arrowToggle, flatsToggle, passToggle, sidebarToggle;

    // 3D 倾斜（原「3D 设置」独立卡片的内容，已并入自定义外观页）
    juce::ToggleButton tdEnableToggle, tdHighlightToggle, tdThicknessToggle;
    juce::ComboBox tdStrengthBox, tdSpeedBox;

    // 背景与动效（0.7.0 Stage 2，位于「显示」页）
    juce::ComboBox bgBox, animLevelBox, fpsBox;
    juce::ComboBox bgFitBox;                     // 图片比例：拉伸 / 适应 / 填充 / 平铺
    juce::ComboBox windowSizeBox;                // 窗口大小（显示页）
    juce::ComboBox detectBox;                    // 按住合并：关 / 旧版 / 新版
    juce::Slider bgIntensity;
    juce::ToggleButton bgMotionToggle;
    std::unique_ptr<IconTextButton> bgImageBtn;   // 「图片」背景：导入图片
    std::unique_ptr<juce::FileChooser> bgChooser;
    juce::Slider hueShift;                       // 整体色相偏移 -180..180

    // 和弦进行操作
    IconTextButton progCopyBtn { BinaryData::copy_svg,  BinaryData::copy_svgSize,  U8("复制") };
    IconTextButton progExportBtn { BinaryData::save_svg, BinaryData::save_svgSize, U8("导出") };
    IconTextButton progClearBtn { BinaryData::trash_svg, BinaryData::trash_svgSize, U8("清空") };
    MiniProgressionList miniList;
    std::unique_ptr<juce::FileChooser> progChooser;
    juce::String progStatus;
    void setProgStatus(const juce::String& text);

    // paint 与 resized 共用的文字标签（文案 + 区域 + 字号），避免两处坐标不一致
    struct LabelSpec { juce::String text; juce::Rectangle<int> rect; float size = 13.0f; bool dim = false; };
    std::vector<LabelSpec> labelRects;

    // 关于页：大标题（可点彩蛋）与 GitHub 链接区域
    juce::Rectangle<int> aboutTitleRect, aboutLinkRect;
    void openAboutLink();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsContent)
};

// 设置弹窗（卡片 + 可滚动内容）
class SettingsOverlay : public juce::Component
{
public:
    SettingsOverlay(CircleChordProcessor& p, const Theme*& t,
                    std::function<void()> onThemeChanged,
                    std::function<void()> onTitleClicked,
                    std::function<void()> onLanguageChanged,
                    std::function<void()> onRequestClose,
                    ConfirmRequest confirm,
                    bool& egg);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;
    void refresh();
    void rebuildTexts();

private:
    juce::Rectangle<int> getCardBounds();

    CircleChordProcessor& proc;
    const Theme*& theme;
    std::function<void()> onThemeChanged;
    std::function<void()> onTitleClicked;
    std::function<void()> onLanguageChanged;
    std::function<void()> onRequestClose;
    ConfirmRequest confirmRequest;

    SettingsContent content;
    juce::Viewport viewport;
    CloseXButton closeX;

    AppButtonLookAndFeel laf;
    std::array<juce::TextButton, SettingsContent::numTabs> tabButtons;   // 固定不滚动的左栏

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsOverlay)
};

// 3D 设置弹窗（独立卡片）
class TdOverlay : public juce::Component
{
public:
    TdOverlay(CircleChordProcessor& p, const Theme*& t,
              std::function<void()> on3dChanged,
              std::function<void()> onRequestClose);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;
    void refresh();
    void rebuildTexts();

private:
    void syncControls();
    juce::Rectangle<int> getCardBounds();

    CircleChordProcessor& proc;
    const Theme*& theme;
    std::function<void()> on3dChanged;
    std::function<void()> onRequestClose;

    AppButtonLookAndFeel laf;

    juce::ToggleButton enableToggle;
    juce::ComboBox strengthBox;
    juce::ToggleButton highlightToggle;
    juce::ToggleButton thicknessToggle;
    CloseXButton closeX;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TdOverlay)
};

// 关于弹窗（独立窗口）
class AboutOverlay : public juce::Component
{
public:
    AboutOverlay(const Theme*& t,
                 std::function<void()> onTitleClick,
                 std::function<void()> onRequestClose);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void rebuildTexts() { repaint(); }

private:
    juce::Rectangle<int> getCardBounds();
    juce::Rectangle<int> getLinkBounds();

    const Theme*& theme;
    std::function<void()> onTitleClick;
    std::function<void()> onRequestClose;
    CloseXButton closeX;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AboutOverlay)
};

// 通用二次确认弹窗（自绘：跟随主题配色 + 项目自带中文字体）
class ConfirmOverlay : public juce::Component
{
public:
    ConfirmOverlay(const Theme*& t);

    void prepare(const juce::String& title, const juce::String& message,
                 const juce::String& okText, const juce::String& cancelText,
                 std::function<void()> onOk);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& k) override;
    void refresh();
    void rebuildTexts() {}   // 文案由 prepare 传入

    std::function<void()> onCancel;
    std::function<void()> onConfirm;

private:
    juce::Rectangle<int> getCardBounds();

    const Theme*& theme;
    AppButtonLookAndFeel laf;
    juce::TextButton okButton, cancelButton;
    juce::String titleText, messageText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConfirmOverlay)
};

// 首次运行「初始化」向导（0.7.4）：step 1 选语言，step 2 选主题
class OnboardingOverlay : public juce::Component
{
public:
    OnboardingOverlay(CircleChordProcessor& p, const Theme*& t,
                      std::function<void()> changedCb,     // 外观/语言变化 → 刷新主界面与配色
                      std::function<void()> finishedCb);   // 完成或跳过后标记已初始化
    ~OnboardingOverlay() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void refresh();          // 主题变化后刷新控件配色
    void rebuildTexts();     // 语言/主题变化后重设文案

private:
    juce::Rectangle<int> getCardBounds();
    void setStep(int s);

    CircleChordProcessor& proc;
    const Theme*& theme;
    std::function<void()> onChanged;
    std::function<void()> onFinished;
    int step = 0;            // 0=语言，1=主题

    AppButtonLookAndFeel laf;
    std::array<std::unique_ptr<CardButton>, 2> langCards;
    std::array<std::unique_ptr<CardButton>, 8> presetCards;
    juce::TextButton nextButton, backButton, skipButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OnboardingOverlay)
};

// 标题层：画在圈组件之上，让节点波纹从标题下方穿过而不压字
class TitleLayer : public juce::Component
{
public:
    std::function<void (juce::Graphics&)> onPaint;
    void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
};

class CircleChordEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit CircleChordEditor(CircleChordProcessor&);
    ~CircleChordEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void applyTheme();
    void applyLanguage();
    void openSettings();
    void closeSettings();
    void openAbout();
    void closeAbout();
    void openTd();
    void closeTd();
    void showConfirm(std::function<void()> action);   // 清空和弦记录的二次确认
    void closeConfirm();
    void openOnboarding();                            // 首次运行「初始化」向导
    void closeOnboarding();
    void applyEditorScale();       // 按「窗口大小」重设尺寸
    void paintTitle(juce::Graphics&);   // 主标题（画在标题层里，压在圈之上）

    CircleChordProcessor& processor;
    juce::Component canvas;        // 逻辑 720×540 的画布，整体按比例缩放
    int appliedScale = 100;
    CircleOfFifths circle;
    HistoryPanel historyPanel;
    TitleLayer titleLayer;
    IconButton gearButton { BinaryData::settings_svg, BinaryData::settings_svgSize, U8("设置") };

    std::unique_ptr<SettingsOverlay> settingsOverlay;
    std::unique_ptr<AboutOverlay> aboutOverlay;
    std::unique_ptr<TdOverlay> tdOverlay;
    std::unique_ptr<ConfirmOverlay> confirmOverlay;
    std::unique_ptr<OnboardingOverlay> onboardingOverlay;

    AppButtonLookAndFeel btnLookAndFeel;

    const Theme* theme = nullptr;
    Theme liveTheme;   // 由调色板 + 自定义颜色解析出的当前主题实例
    bool useFlats = false;
    bool titleEgg = false;   // 彩蛋：主标题用调式主音替换两个 C

    // 背景与动效（0.7.0 Stage 2）
    BackgroundPainter bgPainter;
    juce::Image bgImage;               // 「图片」背景：用户导入图或内置默认图
    juce::String bgImagePathLoaded;    // 已加载的路径（空 = 内置默认图），避免重复解码
    Theme tweenFrom, tweenTarget;      // 主题切换的颜色补间
    bool themeTweening = false;
    double themeTweenStartMs = 0.0;
    double clockStartMs = 0.0;         // 背景动画时间基准
    void updateThemeTween();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircleChordEditor)
};
