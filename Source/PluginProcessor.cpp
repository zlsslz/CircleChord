#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Theme.h"
#include "AppFonts.h"

CircleChordProcessor::CircleChordProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    addParameter(themeParam = new juce::AudioParameterInt({ "theme" }, "Theme", 0,
                                                          (int) ThemeManager::themes().size() - 1, 0));
    addParameter(flatsParam = new juce::AudioParameterBool({ "flats" }, "Use flats", false));
    addParameter(passthroughParam = new juce::AudioParameterBool({ "passthrough" }, "MIDI passthrough", true));
    addParameter(keyParam = new juce::AudioParameterInt({ "key" }, "Key", 0, 12, 1));
    addParameter(replaceParam = new juce::AudioParameterBool({ "replaceOnHold" }, "Replace on hold", true));
    addParameter(detectModeParam = new juce::AudioParameterInt({ "detectMode" }, "Chord detection", 0, 1, 1));
    addParameter(circleModeParam = new juce::AudioParameterInt({ "circleMode" }, "Circle mode", 0, 1, 1));
    addParameter(playModeParam = new juce::AudioParameterInt({ "playMode" }, "Play mode", 0, 1, 0));
    addParameter(sidebarParam = new juce::AudioParameterBool({ "sidebarCollapsed" }, "Sidebar collapsed", false));
    addParameter(tdParam = new juce::AudioParameterBool({ "3dEnabled" }, "3D effect", false));
    addParameter(tdStrengthParam = new juce::AudioParameterInt({ "3dStrength" }, "3D strength", 0, 2, 1));
    addParameter(tdHighlightParam = new juce::AudioParameterBool({ "3dHighlight" }, "3D highlight", false));
    addParameter(tdThicknessParam = new juce::AudioParameterBool({ "3dThickness" }, "3D thickness", false));
    addParameter(arrowEnabledParam = new juce::AudioParameterBool({ "arrowEnabled" }, "Show arrow", true));
    addParameter(arrowColorParam = new juce::AudioParameterInt({ "arrowColorMode" }, "Arrow color", 0, 1, 1));
    addParameter(languageParam = new juce::AudioParameterInt({ "language" }, "Language", 0, 1, 0));
    addParameter(chordNotationParam = new juce::AudioParameterInt({ "chordNotation" }, "Chord notation", 0, 1, 0));

    // 自定义配色初值 = 默认调色板，避免刚勾选「自定义颜色」时整片变黑
    {
        const Theme base = ThemeManager::resolved(getThemeIndex(), false, {});
        for (int i = 0; i < Theme::numColours; ++i)
            customPalette[(size_t) i] = base.slot(i);
    }
}

void CircleChordProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;
    const double blockStartMs = juce::Time::getMillisecondCounterHiRes();
    const double msPerSample = 1000.0 / sr;

    bool changed = false;

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();

        // 先把所有到期的手势结算跑到这个事件的时刻，再处理事件本身，
        // 这样同一 block 内的事件顺序不会把时间先后压平
        settleDue(blockStartMs + meta.samplePosition * msPerSample);

        if (msg.isNoteOn())
        {
            {
                const juce::ScopedLock sl(dataLock);
                activeNotes.insert(msg.getNoteNumber());

                // 有新的按下：取消“松键静默”计时，重新开始起音分组窗口
                releaseDueMs = 0.0;
                pressDueMs = blockStartMs + meta.samplePosition * msPerSample + groupMs;
            }
            changed = true;

            // 旋律模式：每个新音都作为一次单音过渡（上一个音 → 这个音）
            if (getPlayMode() == 1)
            {
                melodyPrevPc = melodyCurrPc;
                melodyCurrPc = msg.getNoteNumber() % 12;
                melodyTimeMs = juce::Time::getMillisecondCounterHiRes();
            }
        }
        else if (msg.isNoteOff())
        {
            {
                const juce::ScopedLock sl(dataLock);

                // 短按（比分组窗口还短）：先用“松之前”的音集把这一下结算掉，
                // 否则一个 40ms 的和弦点一下就被丢掉了
                if (getDetectMode() != 0 && pressDueMs > 0.0)
                {
                    pressDueMs = 0.0;
                    commitOnPressLocked();
                }
            }

            activeNotes.erase(msg.getNoteNumber());
            changed = true;

            if (activeNotes.empty())
            {
                // 全部松开：当前手势结束，待结算全部作废
                const juce::ScopedLock sl(dataLock);
                resetGestureLocked();
            }
            else
            {
                // 松键不再直接改写记录：标记“松过旧音”，并起一个静默计时
                const juce::ScopedLock sl(dataLock);
                removedSinceCommit = true;
                releaseDueMs = blockStartMs + meta.samplePosition * msPerSample + releaseMs;
            }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            activeNotes.clear();
            changed = true;
            const juce::ScopedLock sl(dataLock);
            resetGestureLocked();
        }
    }

    // 收尾：把本 block 结束时刻之前到期的结算跑完
    settleDue(blockStartMs + buffer.getNumSamples() * msPerSample);

    if (changed)
        reevaluate();

    // MIDI 透传开关：关闭时阻断音符（仍可作为分析器使用）
    if (! getPassthrough())
        midi.clear();
}

void CircleChordProcessor::reevaluate()
{
    const juce::ScopedLock sl(dataLock);
    reevaluateLocked();
}

void CircleChordProcessor::reevaluateLocked()
{
    std::vector<int> notes(activeNotes.begin(), activeNotes.end());
    currentChord = detector.detect(notes, extraCap());

    // 旧版算法（0.7.2 及以前）：每次按键变化都拿“当前所有按住的音”直接判定并写历史。
    // 新版算法把“写历史”交给 settleDue()，这里只负责显示。
    if (getDetectMode() != 0)
        return;

    if (currentChord.valid && currentChord.templateIndex >= 0)
    {
        double now = juce::Time::getMillisecondCounterHiRes();

        // 按住合并开启、且当前手势已写入过一条 → 按住期间演进只替换最新记录；
        // 否则（本手势第一个有效和弦，或按住合并关闭）→ 新增一条。
        // 单音/无效和弦不进入此分支，因此"先单音、后成和弦"会在成和弦那一刻新增。
        if (getReplaceOnHold() && gestureRecorded)
        {
            history.replaceLast(currentChord.rootPc, currentChord.templateIndex,
                                currentChord.bassPc, currentChord.isInversion, now);
        }
        else
        {
            history.push(currentChord.rootPc, currentChord.templateIndex,
                         currentChord.bassPc, currentChord.isInversion, now);
            gestureRecorded = true;
        }
    }
}

// ============================ 新版手势状态机 ============================

void CircleChordProcessor::settleDue(double nowMs)
{
    if (getDetectMode() == 0)
        return;   // 旧版算法不需要延迟结算

    const juce::ScopedLock sl(dataLock);

    // 先结算“起音分组”，再结算“松键静默”：新按下优先于松键的结果
    if (pressDueMs > 0.0 && nowMs >= pressDueMs)
    {
        pressDueMs = 0.0;
        commitOnPressLocked();
    }
    if (releaseDueMs > 0.0 && nowMs >= releaseDueMs)
    {
        releaseDueMs = 0.0;
        commitOnReleaseLocked();
    }
}

void CircleChordProcessor::resetGestureLocked()
{
    hasCommitted = false;
    committedNotes.clear();
    removedSinceCommit = false;
    pressDueMs = 0.0;
    releaseDueMs = 0.0;
    gestureRecorded = false;   // 旧版算法的手势标记一并复位
    lastWriteWasRelease = false;
}

void CircleChordProcessor::writePushLocked(const DetectedChord& c)
{
    // 新版写法：与上一条同根音同类型时原地更新，不做成第二行
    history.pushMerged(c.rootPc, c.templateIndex, c.bassPc, c.isInversion,
                       juce::Time::getMillisecondCounterHiRes());
    committedChord = c;
    committedNotes = activeNotes;
    hasCommitted = true;
    removedSinceCommit = false;
    lastWriteWasRelease = false;
}

void CircleChordProcessor::writeReplaceLocked(const DetectedChord& c)
{
    history.replaceLast(c.rootPc, c.templateIndex, c.bassPc, c.isInversion,
                        juce::Time::getMillisecondCounterHiRes());
    committedChord = c;
    committedNotes = activeNotes;
    hasCommitted = true;
    removedSinceCommit = false;
    lastWriteWasRelease = false;
}

void CircleChordProcessor::commitOnPressLocked()
{
    if (activeNotes.empty())
        return;

    std::vector<int> notes(activeNotes.begin(), activeNotes.end());
    const DetectedChord cAll = detector.detect(notes, extraCap());

    // 本手势第一条
    if (! hasCommitted)
    {
        if (cAll.templateIndex >= 0)
            writePushLocked(cAll);
        return;
    }

    // 只按“这一代新按下的音”单独成和弦，是“换了手型”的强信号：
    // C 大三还压着弹 F 大三时，绝不能用混合集合去凑成 Fmaj9。
    std::set<int> added;
    for (int n : notes)
        if (committedNotes.find(n) == committedNotes.end())
            added.insert(n);

    if (added.size() >= 2)
    {
        std::vector<int> addedVec(added.begin(), added.end());
        const DetectedChord cNew = detector.detect(addedVec, extraCap());

        if (cNew.templateIndex >= 0
            && (removedSinceCommit
                || cNew.rootPc != committedChord.rootPc
                || cNew.templateIndex != committedChord.templateIndex))
        {
            writePushLocked(cNew);
            return;
        }
    }

    if (cAll.templateIndex < 0)
        return;   // 凑不出名字：不动历史，等后续事件

    // 松过旧音 → 一定是新的一步；纯加音 → 按住合并决定“覆盖”还是“新增”。
    // 但上一条记录是“松键”写出来的（C E G 松掉 E 记成 C5）时，再按回 E 必须新增，
    // 否则刚记下的 C5 会立刻被覆盖掉，历史里只剩一连串 C。
    if (removedSinceCommit || lastWriteWasRelease)
        writePushLocked(cAll);
    else if (getReplaceOnHold())
        writeReplaceLocked(cAll);
    else
        writePushLocked(cAll);
}

void CircleChordProcessor::commitOnReleaseLocked()
{
    if (activeNotes.empty() || ! hasCommitted)
        return;

    std::vector<int> notes(activeNotes.begin(), activeNotes.end());
    const DetectedChord c = detector.detect(notes, extraCap());

    if (c.templateIndex < 0)
        return;

    // 只比较根音 + 和弦类型：单纯换低音（转位）不算换和弦
    if (c.rootPc == committedChord.rootPc && c.templateIndex == committedChord.templateIndex)
        return;

    writePushLocked(c);
    lastWriteWasRelease = true;
}

DetectedChord CircleChordProcessor::getChordSnapshot() const
{
    const juce::ScopedLock sl(dataLock);
    return currentChord;
}

std::vector<int> CircleChordProcessor::getActiveNotesSnapshot() const
{
    const juce::ScopedLock sl(dataLock);
    return std::vector<int>(activeNotes.begin(), activeNotes.end());
}

int CircleChordProcessor::getThemeIndex() const { return themeParam->get(); }
bool CircleChordProcessor::getUseFlats() const { return flatsParam->get(); }
bool CircleChordProcessor::getPassthrough() const { return passthroughParam->get(); }
int CircleChordProcessor::getKey() const { return keyParam->get() - 1; }
bool CircleChordProcessor::getReplaceOnHold() const { return replaceParam->get(); }
int CircleChordProcessor::getDetectMode() const { return detectModeParam->get(); }

int CircleChordProcessor::getHoldMergeMode() const
{
    if (getDetectMode() != 0) return 2;          // 新版
    return getReplaceOnHold() ? 1 : 0;           // 旧版 / 关
}
int CircleChordProcessor::getCircleMode() const { return circleModeParam->get(); }
int CircleChordProcessor::getPlayMode() const { return playModeParam->get(); }
bool CircleChordProcessor::getSidebarCollapsed() const { return sidebarParam->get(); }
bool CircleChordProcessor::get3dEnabled() const { return tdParam->get(); }
int CircleChordProcessor::get3dStrength() const { return tdStrengthParam->get(); }
bool CircleChordProcessor::get3dHighlight() const { return tdHighlightParam->get(); }
bool CircleChordProcessor::get3dThickness() const { return tdThicknessParam->get(); }
int CircleChordProcessor::get3dSpeed() const { return tdSpeed; }
bool CircleChordProcessor::getArrowEnabled() const { return arrowEnabledParam->get(); }
int CircleChordProcessor::getArrowColorMode() const { return arrowColorParam->get(); }
int CircleChordProcessor::getLanguage() const { return languageParam->get(); }
int CircleChordProcessor::getChordNotation() const { return chordNotationParam->get(); }
void CircleChordProcessor::setThemeIndex(int v)
{
    *themeParam = v;
    hueShift = 0;               // 换主题/配色后色相偏移回到 0°，避免旧偏移串到新配色上
    appearancePreset = -1;
}
void CircleChordProcessor::setUseFlats(bool v) { *flatsParam = v; }
void CircleChordProcessor::setPassthrough(bool v) { *passthroughParam = v; }
void CircleChordProcessor::setKey(int v) { *keyParam = juce::jlimit(0, 12, v + 1); }
void CircleChordProcessor::setReplaceOnHold(bool v) { *replaceParam = v; }
void CircleChordProcessor::setDetectMode(int v) { *detectModeParam = juce::jlimit(0, 1, v); }

void CircleChordProcessor::setHoldMergeMode(int v)
{
    v = juce::jlimit(0, 2, v);
    if (v == 2)
    {
        setDetectMode(1);
        setReplaceOnHold(true);      // 新版里等价于“按住加音算演进”
    }
    else
    {
        setDetectMode(0);
        setReplaceOnHold(v == 1);
    }
}
void CircleChordProcessor::setCircleMode(int v) { *circleModeParam = v; }
void CircleChordProcessor::setPlayMode(int v) { *playModeParam = v; }
void CircleChordProcessor::setSidebarCollapsed(bool v) { *sidebarParam = v; }
void CircleChordProcessor::set3dEnabled(bool v) { *tdParam = v; }
void CircleChordProcessor::set3dStrength(int v) { *tdStrengthParam = v; }
void CircleChordProcessor::set3dHighlight(bool v) { *tdHighlightParam = v; }
void CircleChordProcessor::set3dThickness(bool v) { *tdThicknessParam = v; }
void CircleChordProcessor::set3dSpeed(int v) { tdSpeed = juce::jlimit(0, 2, v); }
void CircleChordProcessor::setArrowEnabled(bool v) { *arrowEnabledParam = v; }
void CircleChordProcessor::setArrowColorMode(int v) { *arrowColorParam = v; }
void CircleChordProcessor::setLanguage(int v) { *languageParam = v; }
void CircleChordProcessor::setChordNotation(int v) { *chordNotationParam = v; }

int CircleChordProcessor::getCircleStyle() const { return circleStyle; }
bool CircleChordProcessor::getChordWeb() const { return chordWeb; }
int CircleChordProcessor::getUiFont() const { return uiFont; }
int CircleChordProcessor::getChordFont() const { return chordFont; }
int CircleChordProcessor::getTitleFont() const { return titleFont; }
int CircleChordProcessor::getAppearancePreset() const { return appearancePreset; }
bool CircleChordProcessor::getCustomColours() const { return customColours; }
int CircleChordProcessor::getBgStyle() const { return bgStyle; }
int CircleChordProcessor::getBgIntensity() const { return bgIntensity; }
bool CircleChordProcessor::getBgMotion() const { return bgMotion; }
juce::String CircleChordProcessor::getBgImagePath() const { return bgImagePath; }
int CircleChordProcessor::getBgImageFit() const { return bgImageFit; }
bool CircleChordProcessor::getOnboarded() const { return onboarded; }
int CircleChordProcessor::getHueShift() const { return hueShift; }
int CircleChordProcessor::getEditorScale() const { return editorScale; }
int CircleChordProcessor::getAnimLevel() const { return animLevel; }
int CircleChordProcessor::getAnimFps() const { return animFps; }
int CircleChordProcessor::getGlowStyle() const { return glowStyle; }
juce::Colour CircleChordProcessor::getCustomColour(int slot) const
{
    return customPalette[(size_t) juce::jlimit(0, Theme::numColours - 1, slot)];
}

void CircleChordProcessor::setCircleStyle(int v)
{
    circleStyle = juce::jlimit(0, 1, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setChordWeb(bool v)
{
    chordWeb = v;
    appearancePreset = -1;
}
void CircleChordProcessor::setUiFont(int v)
{
    uiFont = juce::jlimit(0, AppFonts::numUiFonts - 1, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setChordFont(int v)
{
    chordFont = juce::jlimit(0, AppFonts::numUiFonts - 1, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setTitleFont(int v)
{
    titleFont = juce::jlimit(0, AppFonts::numTitleFonts - 1, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setCustomColours(bool v) { customColours = v; }
void CircleChordProcessor::setBgStyle(int v)
{
    bgStyle = juce::jlimit(0, 4, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setBgIntensity(int v)
{
    bgIntensity = juce::jlimit(0, 100, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setBgMotion(bool v)
{
    bgMotion = v;
    appearancePreset = -1;
}
void CircleChordProcessor::setBgImagePath(const juce::String& p)
{
    bgImagePath = p;
    appearancePreset = -1;
}
void CircleChordProcessor::setBgImageFit(int v)
{
    bgImageFit = juce::jlimit(0, 3, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setOnboarded(bool v) { onboarded = v; }
void CircleChordProcessor::setHueShift(int v)
{
    hueShift = juce::jlimit(-180, 180, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setEditorScale(int v)
{
    editorScale = juce::jlimit(60, 130, v);
}
void CircleChordProcessor::setAnimLevel(int v)
{
    animLevel = juce::jlimit(0, 3, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setAnimFps(int v)
{
    animFps = juce::jlimit(0, 1, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setGlowStyle(int v)
{
    glowStyle = juce::jlimit(0, 2, v);
    appearancePreset = -1;
}
void CircleChordProcessor::setCustomColour(int slot, juce::Colour c)
{
    customPalette[(size_t) juce::jlimit(0, Theme::numColours - 1, slot)] = c;
    // 不再自动打开「自定义颜色」：由界面开关控制，避免未勾选时改色把整套覆盖成单色
}

void CircleChordProcessor::applyAppearancePreset(int id)
{
    const auto& list = ThemeManager::presets();
    if (id < 0 || id >= (int) list.size()) return;

    const auto& p = list[(size_t) id];
    setThemeIndex(p.palette);
    circleStyle = p.circleStyle;
    chordWeb = p.chordWeb;
    uiFont = p.uiFont;
    chordFont = p.chordFont >= 0 ? p.chordFont : p.uiFont;
    titleFont = p.titleFont;
    bgStyle = p.bgStyle;
    bgIntensity = p.bgIntensity;
    bgMotion = true;
    animLevel = p.animLevel;
    animFps = p.animFps;
    glowStyle = p.glowStyle;
    customColours = false;
    appearancePreset = id;
}

void CircleChordProcessor::captureCurrentTheme(UserTheme& out) const
{
    out.used    = true;
    out.palette = getThemeIndex();

    const Theme cur = ThemeManager::resolved(out.palette, customColours, customPalette);
    for (int i = 0; i < Theme::numColours; ++i)
        out.colours[(size_t) i] = cur.slot(i);

    out.circleStyle = circleStyle;
    out.chordWeb    = chordWeb;
    out.uiFont      = uiFont;
    out.chordFont   = chordFont;
    out.titleFont   = titleFont;
    out.bgStyle     = bgStyle;
    out.bgIntensity = bgIntensity;
    out.bgMotion    = bgMotion;
    out.animLevel   = animLevel;
    out.animFps     = animFps;
    out.hueShift    = hueShift;
    out.glowStyle   = glowStyle;
    out.bgImageFit  = bgImageFit;
}

void CircleChordProcessor::applyThemeSnapshot(const UserTheme& u)
{
    setThemeIndex(u.palette);
    for (int i = 0; i < Theme::numColours; ++i)
        setCustomColour(i, u.colours[(size_t) i]);
    customColours = true;       // 用户主题本身就是一套自定义配色

    setCircleStyle(u.circleStyle);
    setChordWeb(u.chordWeb);
    setUiFont(u.uiFont);
    setChordFont(u.chordFont);
    setTitleFont(u.titleFont);
    setBgStyle(u.bgStyle);
    setBgIntensity(u.bgIntensity);
    setBgMotion(u.bgMotion);
    setAnimLevel(u.animLevel);
    setAnimFps(u.animFps);
    setHueShift(u.hueShift);
    setGlowStyle(u.glowStyle);
    setBgImageFit(u.bgImageFit);
}

const UserTheme& CircleChordProcessor::getUserTheme(int slot) const
{
    return userThemes[(size_t) juce::jlimit(0, numUserThemes - 1, slot)];
}

bool CircleChordProcessor::getUserThemeMatches(int slot) const
{
    const auto& u = getUserTheme(slot);
    if (! u.used) return false;

    UserTheme now;
    captureCurrentTheme(now);

    // palette 只作记录，不参与判定
    UserTheme a = u, b = now;
    a.palette = b.palette = 0;
    return a.matches(b);
}

void CircleChordProcessor::saveUserTheme(int slot)
{
    UserTheme& u = userThemes[(size_t) juce::jlimit(0, numUserThemes - 1, slot)];
    captureCurrentTheme(u);
}

void CircleChordProcessor::applyUserTheme(int slot)
{
    const auto& u = getUserTheme(slot);
    if (! u.used) return;
    applyThemeSnapshot(u);
}

juce::String CircleChordProcessor::exportThemeXml() const
{
    UserTheme now;
    captureCurrentTheme(now);
    return ThemeManager::userThemeToXml(now)->toString();
}

bool CircleChordProcessor::importThemeXml(const juce::String& text)
{
    auto xml = juce::XmlDocument::parse(text);
    if (xml == nullptr) return false;

    UserTheme u;
    if (! ThemeManager::userThemeFromXml(*xml, u)) return false;

    applyThemeSnapshot(u);
    return true;
}

void CircleChordProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    juce::XmlElement xml("CircleChordState");
    xml.setAttribute("theme", getThemeIndex());
    xml.setAttribute("flats", getUseFlats());
    xml.setAttribute("passthrough", getPassthrough());
    xml.setAttribute("keySel", getKey() + 1);   // 0=无，1..12=C..B
    xml.setAttribute("chordNotation", getChordNotation());
    xml.setAttribute("replaceOnHold", getReplaceOnHold());
    xml.setAttribute("detectMode", getDetectMode());
    xml.setAttribute("circleMode", getCircleMode());
    xml.setAttribute("playMode", getPlayMode());
    xml.setAttribute("sidebarCollapsed", getSidebarCollapsed());
    xml.setAttribute("3dEnabled", get3dEnabled());
    xml.setAttribute("3dStrength", get3dStrength());
    xml.setAttribute("3dHighlight", get3dHighlight());
    xml.setAttribute("3dThickness", get3dThickness());
    xml.setAttribute("arrowEnabled", getArrowEnabled());
    xml.setAttribute("arrowColorMode", getArrowColorMode());
    xml.setAttribute("language", getLanguage());
    xml.setAttribute("circleStyle", circleStyle);
    xml.setAttribute("chordWeb", chordWeb);
    xml.setAttribute("uiFont", uiFont);
    xml.setAttribute("chordFont", chordFont);
    xml.setAttribute("titleFont", titleFont);
    xml.setAttribute("preset", appearancePreset);
    xml.setAttribute("customColours", customColours);
    xml.setAttribute("bgStyle", bgStyle);
    xml.setAttribute("bgIntensity", bgIntensity);
    xml.setAttribute("bgMotion", bgMotion);
    xml.setAttribute("bgImage", bgImagePath);
    xml.setAttribute("hueShift", hueShift);
    xml.setAttribute("editorScale", editorScale);
    xml.setAttribute("animLevel", animLevel);
    xml.setAttribute("animFps", animFps);
    xml.setAttribute("glowStyle", glowStyle);
    xml.setAttribute("tdSpeed", tdSpeed);
    xml.setAttribute("bgImageFit", bgImageFit);
    xml.setAttribute("onboarded", onboarded);

    juce::String cols;
    for (int i = 0; i < Theme::numColours; ++i)
    {
        if (i > 0) cols << ",";
        cols << juce::String((int) customPalette[(size_t) i].getARGB());
    }
    xml.setAttribute("customPalette", cols);

    // 用户主题槽
    auto* slots = xml.createNewChildElement("userThemes");
    for (int i = 0; i < numUserThemes; ++i)
    {
        if (! userThemes[(size_t) i].used) continue;
        auto* el = ThemeManager::userThemeToXml(userThemes[(size_t) i]).release();
        el->setAttribute("slot", i);
        slots->addChildElement(el);
    }

    copyXmlToBinary(xml, dest);
}

void CircleChordProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
    {
        setThemeIndex(xml->getIntAttribute("theme", 0));
        setUseFlats(xml->getBoolAttribute("flats", false));
        setPassthrough(xml->getBoolAttribute("passthrough", true));
        // 旧存档只有 key(0..11)，没有 keySel；迁移到“0=无”的新编号
        const int keySel = xml->hasAttribute("keySel")
                             ? xml->getIntAttribute("keySel", 1)
                             : xml->getIntAttribute("key", 0) + 1;
        setKey(keySel - 1);
        setReplaceOnHold(xml->getBoolAttribute("replaceOnHold", true));
        setDetectMode(xml->getIntAttribute("detectMode", 1));
        setCircleMode(xml->getIntAttribute("circleMode", 1));
        setPlayMode(xml->getIntAttribute("playMode", 0));
        setSidebarCollapsed(xml->getBoolAttribute("sidebarCollapsed", false));
        set3dEnabled(xml->getBoolAttribute("3dEnabled", false));
        set3dStrength(xml->getIntAttribute("3dStrength", 1));
        set3dHighlight(xml->getBoolAttribute("3dHighlight", false));
        set3dThickness(xml->getBoolAttribute("3dThickness", false));
        setArrowEnabled(xml->getBoolAttribute("arrowEnabled", true));
        setArrowColorMode(xml->getIntAttribute("arrowColorMode", 1));
        setLanguage(xml->getIntAttribute("language", 0));
        setChordNotation(xml->getIntAttribute("chordNotation", 0));

        // 0.7.0 外观：旧存档无这些字段时落到 Classic 预设
        circleStyle = juce::jlimit(0, 1, xml->getIntAttribute("circleStyle", 0));
        chordWeb = xml->getBoolAttribute("chordWeb", false);
        uiFont = juce::jlimit(0, AppFonts::numUiFonts - 1, xml->getIntAttribute("uiFont", 0));
        chordFont = juce::jlimit(0, AppFonts::numUiFonts - 1,
                                 xml->getIntAttribute("chordFont", uiFont));
        titleFont = juce::jlimit(0, AppFonts::numTitleFonts - 1, xml->getIntAttribute("titleFont", 0));
        customColours = xml->getBoolAttribute("customColours", false);
        bgStyle = juce::jlimit(0, 4, xml->getIntAttribute("bgStyle", 0));
        bgIntensity = juce::jlimit(0, 100, xml->getIntAttribute("bgIntensity", 60));
        bgMotion = xml->getBoolAttribute("bgMotion", true);
        bgImagePath = xml->getStringAttribute("bgImage");
        hueShift = juce::jlimit(-180, 180, xml->getIntAttribute("hueShift", 0));
        editorScale = juce::jlimit(60, 130, xml->getIntAttribute("editorScale", 100));
        animLevel = juce::jlimit(0, 3, xml->getIntAttribute("animLevel", 2));
        animFps = juce::jlimit(0, 1, xml->getIntAttribute("animFps", 1));
        glowStyle = juce::jlimit(0, 2, xml->getIntAttribute("glowStyle", 0));
        tdSpeed = juce::jlimit(0, 2, xml->getIntAttribute("tdSpeed", 1));
        bgImageFit = juce::jlimit(0, 3, xml->getIntAttribute("bgImageFit", 2));
        // 0.7.4 首次运行初始化向导：旧存档没有该字段，视为未完成（编辑器里有全局标记文件兜底）
        onboarded = xml->getBoolAttribute("onboarded", false);

        auto cols = juce::StringArray::fromTokens(xml->getStringAttribute("customPalette"), ",", "");
        // 旧存档可能只有 13 个槽（未含背景光），按较小数量恢复，其余保持调色板默认
        for (int i = 0; i < juce::jmin(cols.size(), (int) Theme::numColours); ++i)
            customPalette[(size_t) i] = juce::Colour((juce::uint32) cols[i].getLargeIntValue());

        // 旧存档缺少新槽（和弦进行 / 当前音符面板）时，跟随「面板」色
        if (cols.size() < Theme::numColours && cols.size() > Theme::Panel)
            for (int i = juce::jmax(cols.size(), (int) Theme::Panel + 1); i < Theme::numColours; ++i)
                customPalette[(size_t) i] = customPalette[(size_t) Theme::Panel];

        appearancePreset = xml->getIntAttribute("preset", 0);

        // 用户主题槽
        if (auto* slots = xml->getChildByName("userThemes"))
        {
            for (auto* el : slots->getChildIterator())
            {
                const int idx = juce::jlimit(0, numUserThemes - 1, el->getIntAttribute("slot", -1));
                if (! el->hasAttribute("slot")) continue;
                UserTheme u;
                if (ThemeManager::userThemeFromXml(*el, u))
                    userThemes[(size_t) idx] = u;
            }
        }
    }
}

juce::AudioProcessorEditor* CircleChordProcessor::createEditor()
{
    return new CircleChordEditor(*this);
}

// 生成插件实例的入口
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CircleChordProcessor();
}















