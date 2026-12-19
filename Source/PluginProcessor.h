#pragma once

#include <JuceHeader.h>
#include "ChordDetector.h"
#include "ChordHistory.h"
#include "Theme.h"

class CircleChordProcessor : public juce::AudioProcessor
{
public:
    CircleChordProcessor();
    ~CircleChordProcessor() override = default;

    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }   // 声明为乐器而非 MIDI 效果器
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // editor 访问
    DetectedChord getChordSnapshot() const;
    const ChordHistory& getHistory() const { return history; }
    ChordHistory& getHistoryMut() { return history; }

    int getThemeIndex() const;
    bool getUseFlats() const;
    bool getPassthrough() const;
    int getKey() const;          // -1=无（按 C 处理），0..11=C..B
    int getChordNotation() const; // 0=音名，1=级数
    bool getReplaceOnHold() const;
    int getDetectMode() const;   // 0=旧版（0.7.2），1=新版（分代判定）
    int getHoldMergeMode() const; // 0=关，1=旧版，2=新版（设置页那一个下拉框的三个选项）
    int getCircleMode() const;   // 0=五度圈，1=半度圈
    int getPlayMode() const;     // 0=和弦模式，1=旋律模式
    bool getSidebarCollapsed() const;
    bool get3dEnabled() const;   // 3D 总开关
    int get3dStrength() const;   // 倾斜强度 0..2
    bool get3dHighlight() const;
    bool get3dThickness() const;
    int get3dSpeed() const;          // 0=慢，1=标准，2=快
    bool getArrowEnabled() const;    // 是否显示进行箭头
    int getArrowColorMode() const;   // 0=跟随主题，1=彩色
    int getLanguage() const;         // 0=中文，1=English
    int getCircleStyle() const;      // 0=环带，1=点阵
    bool getChordWeb() const;        // 点阵下的和声连线
    int getUiFont() const;           // AppFonts::UiFont
    int getChordFont() const;        // 五度圈上的音名
    int getTitleFont() const;        // AppFonts::TitleFont
    int getAppearancePreset() const; // -1=自定义
    bool getCustomColours() const;
    juce::Colour getCustomColour(int slot) const;
    int getBgStyle() const;          // 0=纯色，1=网格，2=渐变，3=极光，4=图片
    int getBgIntensity() const;      // 0..100
    bool getBgMotion() const;        // 背景是否飘动
    juce::String getBgImagePath() const;   // 空 = 使用内置默认背景图
    int getBgImageFit() const;       // 图片背景比例：0=拉伸，1=适应，2=填充，3=平铺
    bool getOnboarded() const;       // 是否已完成首次「初始化」向导
    int getHueShift() const;         // 整体色相偏移 -180..180
    int getEditorScale() const;      // 窗口缩放百分比 80..130
    int getAnimLevel() const;        // 0=关，1=轻，2=标准，3=强
    int getAnimFps() const;          // 0=30，1=60
    int getGlowStyle() const;        // 外发光：0=硬边，1=柔光，2=关闭
    int getMelodyPrevPc() const { return melodyPrevPc; }
    int getMelodyCurrPc() const { return melodyCurrPc; }
    double getMelodyTimeMs() const { return melodyTimeMs; }
    void setThemeIndex(int v);
    void setUseFlats(bool v);
    void setPassthrough(bool v);
    void setKey(int v);
    void setChordNotation(int v);
    void setReplaceOnHold(bool v);
    void setDetectMode(int v);
    void setHoldMergeMode(int v);    // 0=关（旧版不合并），1=旧版，2=新版
    void setCircleMode(int v);
    void setPlayMode(int v);
    void setSidebarCollapsed(bool v);
    void set3dEnabled(bool v);
    void set3dStrength(int v);
    void set3dHighlight(bool v);
    void set3dThickness(bool v);
    void set3dSpeed(int v);
    void setArrowEnabled(bool v);
    void setArrowColorMode(int v);
    void setLanguage(int v);
    void setCircleStyle(int v);
    void setChordWeb(bool v);
    void setUiFont(int v);
    void setChordFont(int v);
    void setTitleFont(int v);
    void setCustomColours(bool v);
    void setCustomColour(int slot, juce::Colour c);
    void setBgStyle(int v);
    void setBgIntensity(int v);
    void setBgMotion(bool v);
    void setBgImagePath(const juce::String& p);
    void setBgImageFit(int v);       // 图片背景比例：0=拉伸，1=适应，2=填充，3=平铺
    void setOnboarded(bool v);       // 首次「初始化」向导完成后置 true
    void setHueShift(int v);
    void setEditorScale(int v);      // 窗口缩放百分比
    void setAnimLevel(int v);
    void setAnimFps(int v);
    void setGlowStyle(int v);        // 外发光：0=硬边，1=柔光，2=关闭
    void applyAppearancePreset(int id);   // 同时写入 palette/圈样式/背景/动效/字体

    // 用户自定义主题槽（3 个）
    static constexpr int numUserThemes = 3;
    const UserTheme& getUserTheme(int slot) const;
    bool getUserThemeMatches(int slot) const;      // 当前外观是否正好等于该槽
    void saveUserTheme(int slot);                  // 把当前外观写入槽
    void applyUserTheme(int slot);                 // 应用槽里的外观
    juce::String exportThemeXml() const;           // 当前外观 → .cctheme 文本
    bool importThemeXml(const juce::String& text); // 从 .cctheme 文本应用

    std::vector<int> getActiveNotesSnapshot() const;

private:
    ChordDetector detector;
    ChordHistory history;

    std::set<int> activeNotes;
    DetectedChord currentChord;
    mutable juce::CriticalSection dataLock;

    // ---- 手势状态机（0.7.3，仅新版算法使用）--------------------------------
    // 显示层（五度圈 / 当前音符面板）永远即时反映 activeNotes；
    // 只有“写历史”这一步带时间维度：
    //   · 起音分组：最后一个音按下后静默 groupMs 才结算，滚奏不会被拆成多条
    //   · 松键静默：只剩松键变化时，静默 releaseMs 才结算
    //   · 判定的“新旧代”由 committedNotes 区分，避免还压着的旧音混进新和弦
    std::set<int> committedNotes;      // 最近一次写入历史时按住的音
    DetectedChord committedChord;      // 最近一次写入历史的和弦
    bool hasCommitted = false;         // 当前手势内是否写过历史
    bool gestureRecorded = false;      // 旧版算法：当前手势是否已写入过一条
    bool removedSinceCommit = false;   // 写入后是否松过旧音（松过 → 后续按音算新的一步）
    bool lastWriteWasRelease = false;  // 上一条是否由“松键结算”写出（写出后按回原音要新增，不能覆盖）
    double pressDueMs = 0.0;           // 起音分组结算时刻（0 = 无待结算）
    double releaseDueMs = 0.0;         // 松键静默结算时刻（0 = 无待结算）

    static constexpr double groupMs = 60.0;      // 起音分组窗口
    static constexpr double releaseMs = 200.0;   // 松键后静默多久才认为换了和弦

    void settleDue(double nowMs);
    int extraCap() const { return getDetectMode() == 0 ? 99 : 1; }   // 旧版不限制多余音
    void commitOnPressLocked();
    void commitOnReleaseLocked();
    void writePushLocked(const DetectedChord& c);
    void writeReplaceLocked(const DetectedChord& c);
    void resetGestureLocked();

    juce::AudioParameterInt* themeParam = nullptr;
    juce::AudioParameterBool* flatsParam = nullptr;
    juce::AudioParameterBool* passthroughParam = nullptr;
    juce::AudioParameterInt* keyParam = nullptr;
    juce::AudioParameterBool* replaceParam = nullptr;
    juce::AudioParameterInt* detectModeParam = nullptr;
    juce::AudioParameterInt* circleModeParam = nullptr;
    juce::AudioParameterInt* playModeParam = nullptr;
    juce::AudioParameterBool* sidebarParam = nullptr;
    juce::AudioParameterBool* tdParam = nullptr;
    juce::AudioParameterInt* tdStrengthParam = nullptr;
    juce::AudioParameterBool* tdHighlightParam = nullptr;
    juce::AudioParameterBool* tdThicknessParam = nullptr;
    juce::AudioParameterBool* arrowEnabledParam = nullptr;
    juce::AudioParameterInt* arrowColorParam = nullptr;
    juce::AudioParameterInt* languageParam = nullptr;
    juce::AudioParameterInt* chordNotationParam = nullptr;

    // 旋律模式单音过渡状态
    int melodyPrevPc = -1;
    int melodyCurrPc = -1;
    double melodyTimeMs = 0.0;

    // 外观（0.7.0）
    int circleStyle = 0;         // 0=环带，1=点阵
    bool chordWeb = false;
    int uiFont = 0;
    int chordFont = 0;
    int titleFont = 0;
    int appearancePreset = 0;    // -1=自定义
    bool customColours = false;
    std::array<juce::Colour, Theme::numColours> customPalette {};

    // 背景与动效（0.7.0 Stage 2）
    int bgStyle = 0;             // 0=纯色，1=网格，2=渐变，3=极光，4=图片
    int bgIntensity = 60;        // 0..100
    bool bgMotion = true;        // 背景飘动
    juce::String bgImagePath;    // 用户导入的背景图（空=内置默认）
    int bgImageFit = 2;          // 图片背景比例：0=拉伸，1=适应，2=填充，3=平铺
    bool onboarded = false;      // 首次「初始化」向导是否已完成
    int hueShift = 0;            // 整体色相偏移 -180..180
    int editorScale = 100;       // 窗口缩放百分比 80..130
    int animLevel = 2;           // 0=关，1=轻，2=标准，3=强
    int animFps = 1;             // 0=30Hz，1=60Hz
    int glowStyle = 0;           // 外发光：0=硬边，1=柔光，2=关闭
    int tdSpeed = 1;             // 3D 过渡速度：0=慢，1=标准，2=快

    std::array<UserTheme, numUserThemes> userThemes {};   // 用户主题槽
    void captureCurrentTheme(UserTheme& out) const;
    void applyThemeSnapshot(const UserTheme& u);

    void reevaluate();
    void reevaluateLocked();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircleChordProcessor)
};
