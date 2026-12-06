#include "PluginEditor.h"
#include "AppFonts.h"
#include "Localization.h"

// ---------------- 和弦进行：复制/导出（主界面图标按钮与设置卡片共用） ----------------
namespace
{
    juce::String progressionText (CircleChordProcessor& proc, bool useFlats)
    {
        auto entries = proc.getHistory().snapshot();
        juce::String s;
        s << "CircleChord " << JucePlugin_VersionString << "  "
          << juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M:%S") << "\n\n";

        const int key = proc.getKey();
        const int notation = proc.getChordNotation();

        for (int i = 0; i < (int) entries.size(); ++i)
        {
            const auto& e = entries[i];
            const juce::String name = ThemeManager::chordName (e.rootPc, e.templateIndex,
                                                               e.bassPc, e.inversion, useFlats,
                                                               key, notation);
            s << juce::String (i + 1).paddedLeft ('0', 2) << "  " << name << "\n";
        }
        return s;
    }

    void exportProgression (CircleChordProcessor& proc, bool useFlats,
                            std::unique_ptr<juce::FileChooser>& chooser,
                            std::function<void (const juce::String&)> done)
    {        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        auto stamp = juce::Time::getCurrentTime().formatted ("%Y%m%d_%H%M%S");
        auto suggested = dir.getChildFile ("CircleChord_progression_" + stamp + ".txt");

        chooser = std::make_unique<juce::FileChooser> (Loc::tr("导出和弦进行"), suggested, "*.txt");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                              [&proc, useFlats, done] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == juce::File())
                                      return;   // 用户取消
                                  if (f.replaceWithText (progressionText (proc, useFlats)))
                                      done (Loc::tr("已导出：") + f.getFileName());
                                  else
                                      done (Loc::tr("导出失败"));
                              });
    }

    // 清空和弦记录前的二次确认由编辑器（ConfirmOverlay）统一处理
}

// ---------------- HistoryPanel ----------------
HistoryPanel::HistoryPanel(CircleChordProcessor& p, const Theme*& t, bool& flats,
                           ConfirmRequest confirm)
    : proc(p), theme(t), useFlats(flats), confirmRequest(std::move(confirm))
{
    for (auto* b : { &copyButton, &exportButton, &clearButton })
        addAndMakeVisible(b);

    clearButton.onClick = [this]
    {
        auto action = [this]
        {
            proc.getHistoryMut().clear();     // 与设置里的“清空”同一行为
            showToast(Loc::tr("已清空"));
        };

        if (confirmRequest) confirmRequest(action);
        else                action();
    };

    copyButton.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty())
        {
            showToast(Loc::tr("没有可导出的和弦"));
            return;
        }
        juce::SystemClipboard::copyTextToClipboard (progressionText (proc, useFlats));
        showToast(Loc::tr("已复制") + " " + juce::String((int) entries.size()));
    };

    exportButton.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty())
        {
            showToast(Loc::tr("没有可导出的和弦"));
            return;
        }

        exportProgression (proc, useFlats, fileChooser,
                           [this] (const juce::String& msg) { showToast (msg); });
    };

    refresh();
}

void HistoryPanel::showToast(const juce::String& text)
{
    toast = text;
    toastUntilMs = juce::Time::getMillisecondCounterHiRes() + 2600.0;
    repaint();
}

void HistoryPanel::refresh()
{
    for (auto* b : { &copyButton, &exportButton, &clearButton })
        b->setIconSize(16.0f);

    if (theme != nullptr)
        for (auto* b : { &copyButton, &exportButton, &clearButton })
            b->setIconColour(theme->text);   // 与标题同色

    repaint();
}

void HistoryPanel::resized()
{
    const int sz = 26, gap = 6;
    const int bx = getWidth() - 12 - (sz * 3 + gap * 2);
    const int by = getHeight() - 38;

    copyButton.setBounds(bx, by, sz, sz);
    exportButton.setBounds(bx + sz + gap, by, sz, sz);
    clearButton.setBounds(bx + (sz + gap) * 2, by, sz, sz);
}

void HistoryPanel::paint(juce::Graphics& g)
{
    if (theme == nullptr) return;
    auto b = getLocalBounds().toFloat();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(b, 10.0f);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(Loc::tr("和弦进行"), 16, 12, getWidth() - 32, 22, juce::Justification::left);

    auto entries = proc.getHistory().snapshot();
    int y = 40;
    int rowH = 26;
    const int listBottom = getHeight() - 44;          // 预留底部图标行
    int maxRows = juce::jmax(1, (listBottom - y) / rowH);

    int start = juce::jmax(0, (int) entries.size() - maxRows);
    int idx = 0;

    for (int i = (int) entries.size() - 1; i >= start; --i, ++idx)
    {
        const auto& e = entries[i];
        juce::String label = ThemeManager::chordName(e.rootPc, e.templateIndex,
                                                     e.bassPc, e.inversion, useFlats,
                                                     proc.getKey(), proc.getChordNotation());
        int rowY = y + idx * rowH;

        if (idx == 0)
        {
            g.setColour(theme->accent.withAlpha(0.18f));
            g.fillRoundedRectangle(12.0f, (float) rowY, (float) getWidth() - 24,
                                   (float) rowH - 4, 6.0f);
        }

        g.setColour(idx == 0 ? theme->accent : theme->textDim);
        g.setFont(AppFonts::font(14.0f, idx == 0));
        g.drawText((i == 0 ? U8("• ") : juce::String(i + 1) + "  ") + label,
                   18, rowY, getWidth() - 28, rowH - 4, juce::Justification::left);
    }

    if (entries.empty())
    {
        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(13.0f));
        g.drawText(Loc::tr("弹奏和弦后在此显示"), 16, 60, getWidth() - 32, 24,
                   juce::Justification::left);
    }

    // 复制/导出/清空的短暂提示（2.6 秒后由 30Hz 定时器重绘自然消失）
    if (toast.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() < toastUntilMs)
    {
        const int th = 24;
        g.setColour(theme->panel);
        g.fillRect(10, getHeight() - 66, getWidth() - 20, th);
        g.setColour(theme->accent);
        g.setFont(AppFonts::font(11.5f, true));
        g.drawFittedText(toast, 12, getHeight() - 66, getWidth() - 24, th,
                         juce::Justification::centred, 1);
    }
}

// ---------------- SettingsContent ----------------
SettingsContent::SettingsContent(CircleChordProcessor& p, const Theme*& t,
                                 std::function<void()> changedCb,
                                 std::function<void()> openAboutCb,
                                 std::function<void()> openTdCb,
                                 std::function<void()> languageChangedCb,
                                 ConfirmRequest confirm)
    : proc(p), theme(t),
      onChanged(std::move(changedCb)),
      onOpenAbout(std::move(openAboutCb)),
      onOpenTd(std::move(openTdCb)),
      onLanguageChanged(std::move(languageChangedCb)),
      miniList (p, t, 6),
      confirmRequest (std::move(confirm))
{
    for (auto* c : { &themeBox, &keyBox, &modeBox, &circleBox, &notationBox, &langBox, &arrowColorBox })
    {
        c->setLookAndFeel(&laf);
        addAndMakeVisible(c);
    }

    themeBox.onChange = [this]
    {
        if (themeBox.getSelectedId() >= 1)
        {
            proc.setThemeIndex(themeBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    keyBox.onChange = [this]
    {
        int id = keyBox.getSelectedId();
        proc.setKey(id <= 1 ? -1 : id - 2);
    };
    modeBox.onChange = [this]
    {
        if (modeBox.getSelectedId() >= 1)
            proc.setPlayMode(modeBox.getSelectedId() - 1);
    };
    circleBox.onChange = [this]
    {
        int id = circleBox.getSelectedId();
        if (id == 1) proc.setCircleMode(1);
        else if (id == 2) proc.setCircleMode(0);
    };
    notationBox.onChange = [this]
    {
        int id = notationBox.getSelectedId();
        if (id >= 1)
        {
            proc.setChordNotation(id - 1);
            if (onChanged) onChanged();
        }
    };
    arrowColorBox.onChange = [this]
    {
        int id = arrowColorBox.getSelectedId();
        if (id >= 1)
        {
            proc.setArrowColorMode(id - 1);
            if (onChanged) onChanged();
        }
    };
    langBox.onChange = [this]
    {
        int id = langBox.getSelectedId();
        if (id >= 1)
        {
            proc.setLanguage(id - 1);
            // 异步通知：避免在一次 onChange 里立即重建本下拉的条目
            auto cb = onLanguageChanged;
            juce::MessageManager::callAsync([cb] { if (cb) cb(); });
        }
    };

    for (auto* b : { &arrowToggle, &replaceToggle, &flatsToggle, &passToggle, &sidebarToggle })
    {
        b->setLookAndFeel(&laf);
        addAndMakeVisible(b);
    }

    arrowToggle.onClick = [this]
    {
        proc.setArrowEnabled(arrowToggle.getToggleState());
        if (onChanged) onChanged();
    };
    replaceToggle.onClick = [this] { proc.setReplaceOnHold(replaceToggle.getToggleState()); };
    flatsToggle.onClick = [this]
    {
        proc.setUseFlats(flatsToggle.getToggleState());
        rebuildKeyItems();
        syncControls();
        if (onChanged) onChanged();
    };
    passToggle.onClick = [this] { proc.setPassthrough(passToggle.getToggleState()); };
    sidebarToggle.onClick = [this]
    {
        proc.setSidebarCollapsed(sidebarToggle.getToggleState());
        if (onChanged) onChanged();   // 触发编辑器重排窗口
    };

    tdButton.setLookAndFeel(&laf);
    tdButton.onClick = [this] { if (onOpenTd) onOpenTd(); };
    addAndMakeVisible(tdButton);

    aboutButton.setLookAndFeel(&laf);
    aboutButton.onClick = [this] { if (onOpenAbout) onOpenAbout(); };
    addAndMakeVisible(aboutButton);

    // 「和弦进行」区块：左侧迷你列表 + 右侧三个图标文字按钮
    addAndMakeVisible(miniList);

    for (auto* b : { &progCopyBtn, &progExportBtn, &progClearBtn })
        addAndMakeVisible(b);

    progCopyBtn.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty())
        {
            setProgStatus(Loc::tr("没有可导出的和弦"));
            return;
        }
        juce::SystemClipboard::copyTextToClipboard (progressionText (proc, proc.getUseFlats()));
        setProgStatus(Loc::tr("已复制") + " " + juce::String((int) entries.size()));
    };

    progExportBtn.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty())
        {
            setProgStatus(Loc::tr("没有可导出的和弦"));
            return;
        }

        juce::Component::SafePointer<SettingsContent> safe (this);
        exportProgression (proc, proc.getUseFlats(), progChooser,
                           [safe] (const juce::String& msg)
                           {
                               if (safe != nullptr)
                                   safe->setProgStatus (msg);
                           });
    };

    progClearBtn.onClick = [this]
    {
        auto action = [this]
        {
            proc.getHistoryMut().clear();
            setProgStatus(Loc::tr("已清空"));
        };

        if (confirmRequest) confirmRequest(action);
        else                action();
    };

    computeLayout(340);   // 先算出一份布局，保证内容高度在首次 resize 前有效
    rebuildTexts();
}

// 设置里的操作反馈：显示 2.6 秒后自动消失
void SettingsContent::setProgStatus(const juce::String& text)
{
    progStatus = text;
    repaint();

    juce::Component::SafePointer<SettingsContent> safe (this);
    juce::Timer::callAfterDelay (2600, [safe]
                                 {
                                     if (safe != nullptr)
                                     {
                                         safe->progStatus.clear();
                                         safe->repaint();
                                     }
                                 });
}

void SettingsContent::syncControls()
{
    themeBox.setSelectedId(proc.getThemeIndex() + 1, juce::dontSendNotification);
    keyBox.setSelectedId(proc.getKey() < 0 ? 1 : proc.getKey() + 2, juce::dontSendNotification);
    circleBox.setSelectedId(proc.getCircleMode() == 1 ? 1 : 2, juce::dontSendNotification);
    notationBox.setSelectedId(proc.getChordNotation() + 1, juce::dontSendNotification);
    modeBox.setSelectedId(proc.getPlayMode() + 1, juce::dontSendNotification);
    langBox.setSelectedId(proc.getLanguage() + 1, juce::dontSendNotification);
    arrowColorBox.setSelectedId(proc.getArrowColorMode() + 1, juce::dontSendNotification);
    arrowToggle.setToggleState(proc.getArrowEnabled(), juce::dontSendNotification);
    replaceToggle.setToggleState(proc.getReplaceOnHold(), juce::dontSendNotification);
    flatsToggle.setToggleState(proc.getUseFlats(), juce::dontSendNotification);
    passToggle.setToggleState(proc.getPassthrough(), juce::dontSendNotification);
    sidebarToggle.setToggleState(proc.getSidebarCollapsed(), juce::dontSendNotification);
}

void SettingsContent::rebuildTexts()
{
    themeBox.clear(juce::dontSendNotification);
    const auto& themes = ThemeManager::themes();
    for (int i = 0; i < (int) themes.size(); ++i)
        themeBox.addItem(themes[i].name, i + 1);

    rebuildKeyItems();

    circleBox.clear(juce::dontSendNotification);
    circleBox.addItem(Loc::tr("半度"), 1);
    circleBox.addItem(Loc::tr("五度"), 2);

    notationBox.clear(juce::dontSendNotification);
    notationBox.addItem(Loc::tr("音名"), 1);
    notationBox.addItem(Loc::tr("级数"), 2);

    modeBox.clear(juce::dontSendNotification);
    modeBox.addItem(Loc::tr("和弦模式"), 1);
    modeBox.addItem(Loc::tr("旋律模式"), 2);

    arrowColorBox.clear(juce::dontSendNotification);
    arrowColorBox.addItem(Loc::tr("跟随主题"), 1);
    arrowColorBox.addItem(Loc::tr("彩色"), 2);

    // 语言名各自用本语言显示，不参与翻译
    langBox.clear(juce::dontSendNotification);
    langBox.addItem(U8("中文"), 1);
    langBox.addItem("English", 2);

    arrowToggle.setButtonText(Loc::tr("显示进行箭头"));
    replaceToggle.setButtonText(Loc::tr("按住合并"));
    flatsToggle.setButtonText(Loc::tr("使用降号（b / #）"));
    passToggle.setButtonText(Loc::tr("MIDI 透传"));
    sidebarToggle.setButtonText(Loc::tr("折叠侧边栏"));
    tdButton.setButtonText(Loc::tr("3D 设置"));
    aboutButton.setButtonText(Loc::tr("关于"));
    progCopyBtn.setButtonText(Loc::tr("复制"));
    progExportBtn.setButtonText(Loc::tr("导出"));
    progClearBtn.setButtonText(Loc::tr("清空"));

    syncControls();
    repaint();
}

void SettingsContent::rebuildKeyItems()
{
    keyBox.clear(juce::dontSendNotification);
    keyBox.addItem(Loc::tr("无"), 1);
    for (int pc = 0; pc < 12; ++pc)
        keyBox.addItem(ThemeManager::noteName(pc, proc.getUseFlats()), pc + 2);
}

void SettingsContent::styleCombo(juce::ComboBox& c)
{
    if (theme == nullptr) return;
    c.setColour(juce::ComboBox::backgroundColourId, theme->button);
    c.setColour(juce::ComboBox::textColourId, theme->text);
    c.setColour(juce::ComboBox::outlineColourId, theme->ringOutline);
    c.setColour(juce::ComboBox::arrowColourId, theme->textDim);
    c.setColour(juce::PopupMenu::backgroundColourId, theme->panel);
    c.setColour(juce::PopupMenu::textColourId, theme->text);
    c.setColour(juce::PopupMenu::highlightedBackgroundColourId, theme->buttonOn);
    c.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void SettingsContent::styleToggle(juce::ToggleButton& b)
{
    if (theme == nullptr) return;
    b.setColour(juce::ToggleButton::textColourId, theme->text);
    b.setColour(juce::ToggleButton::tickColourId, theme->accent);
}

void SettingsContent::styleBtn(juce::TextButton& b, bool primary)
{
    if (theme == nullptr) return;
    b.setColour(juce::TextButton::buttonColourId, primary ? theme->buttonOn : theme->button);
    b.setColour(juce::TextButton::buttonOnColourId, theme->buttonOn);
    b.setColour(juce::TextButton::textColourOffId, primary ? juce::Colours::white : theme->text);
    b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
}

void SettingsContent::refresh()
{
    if (theme != nullptr)
    {
        for (auto* c : { &themeBox, &keyBox, &modeBox, &circleBox, &notationBox, &langBox, &arrowColorBox })
            styleCombo(*c);
        for (auto* t : { &arrowToggle, &replaceToggle, &flatsToggle, &passToggle, &sidebarToggle })
            styleToggle(*t);
        styleBtn(aboutButton, false);
        for (auto* b : { &progCopyBtn, &progExportBtn, &progClearBtn })
            b->setColours(theme->button, theme->ringOutline, theme->text);
        miniList.repaint();
        styleBtn(tdButton, true);
    }
    repaint();
}

void SettingsContent::computeLayout(int contentWidth)
{
    // 纵向布局（paint 与 resized 共用同一份坐标）
    lay.langLblY       = 0;     // 语言放在第一项
    lay.langBoxY       = 18;
    lay.themeLblY      = 56;
    lay.themeBoxY      = 74;
    lay.keyLblY        = 112;
    lay.keyBoxY        = 130;
    lay.modeLblY       = 168;
    lay.modeBoxY       = 186;
    lay.circleLblY     = 224;
    lay.circleBoxY     = 242;
    lay.notationLblY   = 280;
    lay.notationBoxY   = 298;
    lay.sep1Y          = 340;
    lay.arrowLblY      = 352;
    lay.arrowTglY      = 370;
    lay.arrowColorLblY = 398;
    lay.arrowColorBoxY = 416;
    lay.sep2Y          = 456;
    lay.replaceY       = 468;
    // 「和弦进行」区块（复刻主界面面板的复制/导出/清空）
    lay.sep3Y          = 586;
    lay.progLblY       = 596;
    lay.progBoxY       = 618;
    lay.progBoxH       = 168;
    lay.progStatusY    = 792;
    lay.tdBtnY         = 816;
    lay.btnRowY        = 862;
    lay.contentH       = 910;

    juce::ignoreUnused(contentWidth);
}

void SettingsContent::resized()
{
    const int w = getWidth() - 8;   // 右侧预留滚动条
    const int x = 0;
    computeLayout(w);

    themeBox.setBounds(x, lay.themeBoxY, w, 26);
    keyBox.setBounds(x, lay.keyBoxY, w, 26);
    modeBox.setBounds(x, lay.modeBoxY, w, 26);
    circleBox.setBounds(x, lay.circleBoxY, w, 26);
    notationBox.setBounds(x, lay.notationBoxY, w, 26);
    langBox.setBounds(x, lay.langBoxY, w, 26);

    arrowToggle.setBounds(x, lay.arrowTglY, w, 22);
    arrowColorBox.setBounds(x, lay.arrowColorBoxY, w, 26);

    replaceToggle.setBounds(x, lay.replaceY, w, 22);
    flatsToggle.setBounds(x, lay.replaceY + 26, w, 22);
    passToggle.setBounds(x, lay.replaceY + 52, w, 22);
    sidebarToggle.setBounds(x, lay.replaceY + 78, w, 22);

    tdButton.setBounds(x, lay.tdBtnY, w, 30);

    // 左侧 6 行迷你列表 + 右侧三个图标文字按钮
    const int listW = 196, gapX = 10, gapY = 9;
    miniList.setBounds(x, lay.progBoxY, listW, lay.progBoxH);

    const int bx = x + listW + gapX;
    const int bw = w - listW - gapX;
    const int bh = (lay.progBoxH - gapY * 2) / 3;

    progCopyBtn.setBounds(bx, lay.progBoxY, bw, bh);
    progExportBtn.setBounds(bx, lay.progBoxY + bh + gapY, bw, bh);
    progClearBtn.setBounds(bx, lay.progBoxY + (bh + gapY) * 2, bw, lay.progBoxH - (bh + gapY) * 2);

    aboutButton.setBounds(x, lay.btnRowY, w, 32);
}

void SettingsContent::paint(juce::Graphics& g)
{
    if (theme == nullptr) return;

    const int x = 0, w = getWidth() - 8;

    auto label = [&](const juce::String& text, int y)
    {
        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(12.5f));
        g.drawText(text, x, y, w, 16, juce::Justification::left);
    };

    label(Loc::tr("语言"), lay.langLblY);        // 第一项
    label(Loc::tr("配色主题"), lay.themeLblY);
    label(Loc::tr("调式主音"), lay.keyLblY);
    label(Loc::tr("模式"), lay.modeLblY);
    label(Loc::tr("音程"), lay.circleLblY);
    label(Loc::tr("和弦记法"), lay.notationLblY);
    label(Loc::tr("进行箭头"), lay.arrowLblY);
    label(Loc::tr("箭头颜色"), lay.arrowColorLblY);

    g.setColour(theme->ringOutline.withAlpha(0.4f));
    g.drawLine((float) x, (float) lay.sep1Y, (float) (x + w), (float) lay.sep1Y, 1.0f);
    g.drawLine((float) x, (float) lay.sep2Y, (float) (x + w), (float) lay.sep2Y, 1.0f);
    g.drawLine((float) x, (float) lay.sep3Y, (float) (x + w), (float) lay.sep3Y, 1.0f);

    // 「和弦进行」区块标题
    g.setColour(theme->text);
    g.setFont(AppFonts::font(13.0f, true));
    g.drawText(Loc::tr("和弦进行"), x, lay.progLblY, w, 16, juce::Justification::left);

    // 操作反馈（2.6 秒后自动消失）
    if (progStatus.isNotEmpty())
    {
        g.setColour(theme->accent);
        g.setFont(AppFonts::font(11.5f, true));
        g.drawText(progStatus, x, lay.progStatusY, w, 16, juce::Justification::left);
    }
}

// ---------------- SettingsOverlay ----------------
SettingsOverlay::SettingsOverlay(CircleChordProcessor& p, const Theme*& t,
                                 std::function<void()> themeChangedCb,
                                 std::function<void()> openAboutCb,
                                 std::function<void()> openTdCb,
                                 std::function<void()> languageChangedCb,
                                 std::function<void()> closeCb,
                                 ConfirmRequest confirm)
    : proc(p), theme(t), onThemeChanged(std::move(themeChangedCb)),
      onOpenAbout(std::move(openAboutCb)), onOpenTd(std::move(openTdCb)),
      onLanguageChanged(std::move(languageChangedCb)),
      onRequestClose(std::move(closeCb)),
      confirmRequest(std::move(confirm)),
      content(p, t,
              [this] { if (onThemeChanged) onThemeChanged(); },
              [this] { if (onOpenAbout) onOpenAbout(); },
              [this] { if (onOpenTd) onOpenTd(); },
              [this] { if (onLanguageChanged) onLanguageChanged(); },
              confirmRequest)
{
    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    closeX.onClick = [this] { if (onRequestClose) onRequestClose(); };
    addAndMakeVisible(closeX);

    content.refresh();
}

void SettingsOverlay::refresh()
{
    content.refresh();

    if (theme != nullptr)
    {
        viewport.setColour(juce::ScrollBar::thumbColourId, theme->ringOutline.withAlpha(0.75f));
        viewport.setColour(juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
        closeX.setXColour(theme->text);
    }
    repaint();
}

juce::Rectangle<int> SettingsOverlay::getCardBounds()
{
    const int cardW = 400, cardH = 480;
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

void SettingsOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.55f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    const int x = card.getX(), y = card.getY(), w = card.getWidth();

    // 英文 Salt 大标题 + 下方小字（小字随语言切换）
    g.setColour(theme->text);
    g.setFont(AppFonts::displayFont(26.0f));
    g.drawText("Settings", x + 20, y + 16, w - 70, 32, juce::Justification::left);
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.0f));
    g.drawText(Loc::tr("设置"), x + 21, y + 50, w - 40, 16, juce::Justification::left);

    // 标题与滚动内容之间的细线
    g.setColour(theme->ringOutline.withAlpha(0.35f));
    g.drawLine((float) x + 20, (float) y + 70, (float) x + w - 20, (float) y + 70, 1.0f);
}

void SettingsOverlay::resized()
{
    auto card = getCardBounds();

    closeX.setBounds(card.getRight() - 46, card.getY() + 14, 30, 30);

    viewport.setBounds(card.getX() + 20, card.getY() + 76,
                       card.getWidth() - 40, card.getHeight() - 92);

    const int h = content.getContentHeight();
    content.setSize(viewport.getWidth(), h);
    content.setSize(viewport.getMaximumVisibleWidth(), h);
}

void SettingsOverlay::mouseUp(const juce::MouseEvent& e)
{
    if (! getCardBounds().contains(e.getPosition()))
        if (onRequestClose) onRequestClose();
}

// ---------------- AboutOverlay ----------------
AboutOverlay::AboutOverlay(const Theme*& t,
                           std::function<void()> titleClickCb,
                           std::function<void()> closeCb)
    : theme(t), onTitleClick(std::move(titleClickCb)),
      onRequestClose(std::move(closeCb))
{
    closeX.onClick = [this] { if (onRequestClose) onRequestClose(); };
    addAndMakeVisible(closeX);
}

juce::Rectangle<int> AboutOverlay::getCardBounds()
{
    const int cardW = 420, cardH = 272;
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

juce::Rectangle<int> AboutOverlay::getLinkBounds()
{
    auto card = getCardBounds();
    return { card.getX() + 24, card.getY() + 92, card.getWidth() - 48, 22 };
}

void AboutOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.55f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    const int x = card.getX(), y = card.getY(), w = card.getWidth();

    // 第一行：产品名 + 版本号
    auto titleFont = AppFonts::displayFont(28.0f);
    g.setColour(theme->text);
    g.setFont(titleFont);
    g.drawText("CircleChord", x + 24, y + 22, w - 48, 34, juce::Justification::left);

    float titleW = titleFont.getStringWidthFloat("CircleChord");
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(14.0f));
    g.drawText(juce::String(JucePlugin_VersionString),
               x + 24 + (int) titleW + 10, y + 33, 100, 20, juce::Justification::left);

    // 第二行：作者
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(13.5f));
    g.drawText("By zlsslz", x + 24, y + 62, w - 48, 20, juce::Justification::left);

    // 第三行：GitHub 链接（可点击跳转）
    auto link = getLinkBounds();
    juce::String linkText = Loc::tr("GitHub 链接：") + "https://github.com/zlsslz/CircleChord";
    juce::Font linkFont = AppFonts::font(13.0f);

    g.setColour(theme->accent);
    g.setFont(linkFont);
    g.drawText(linkText, link, juce::Justification::left, false);

    float lw = juce::jmin(linkFont.getStringWidthFloat(linkText), (float) link.getWidth());
    float ly = (float) link.getBottom() - 4.0f;
    g.setColour(theme->accent.withAlpha(0.55f));
    g.drawLine((float) link.getX(), ly, (float) link.getX() + lw, ly, 1.0f);

    // 许可说明
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.5f));
    g.drawFittedText(Loc::tr("本项目基于 GNU General Public License v3.0 发布。"),
                     x + 24, y + 128, w - 48, 34, juce::Justification::topLeft, 2);
    g.drawFittedText(Loc::tr("本项目构建于 JUCE 框架之上，JUCE 采用商业或 GPL v3 双许可。"),
                     x + 24, y + 170, w - 48, 34, juce::Justification::topLeft, 2);

    // 图标来源与许可（Lucide，ISC）
    g.setFont(AppFonts::font(11.5f));
    g.drawFittedText(Loc::tr("界面图标来自 Lucide（ISC 许可），详见 Assets/icons/LICENSE.txt。"),
                     x + 24, y + 206, w - 48, 34, juce::Justification::topLeft, 2);
}

void AboutOverlay::resized()
{
    auto card = getCardBounds();
    closeX.setBounds(card.getRight() - 46, card.getY() + 14, 30, 30);
}

void AboutOverlay::mouseUp(const juce::MouseEvent& e)
{
    auto card = getCardBounds();
    if (! card.contains(e.getPosition()))
    {
        if (onRequestClose) onRequestClose();
        return;
    }

    // 点击 GitHub 链接：用默认浏览器打开
    if (getLinkBounds().contains(e.getPosition()))
    {
        juce::URL("https://github.com/zlsslz/CircleChord").launchInDefaultBrowser();
        return;
    }

    // 点击标题区域触发彩蛋
    juce::Rectangle<int> titleArea(card.getX() + 24, card.getY() + 22, 260, 34);
    if (titleArea.contains(e.getPosition()) && onTitleClick)
        onTitleClick();
}

void AboutOverlay::mouseMove(const juce::MouseEvent& e)
{
    setMouseCursor(getLinkBounds().contains(e.getPosition())
                       ? juce::MouseCursor::PointingHandCursor
                       : juce::MouseCursor::NormalCursor);
}

// ---------------- TdOverlay ----------------
TdOverlay::TdOverlay(CircleChordProcessor& p, const Theme*& t,
                     std::function<void()> changedCb,
                     std::function<void()> closeCb)
    : proc(p), theme(t), on3dChanged(std::move(changedCb)),
      onRequestClose(std::move(closeCb))
{
    strengthBox.setLookAndFeel(&laf);
    strengthBox.onChange = [this]
    {
        if (strengthBox.getSelectedId() >= 1)
        {
            proc.set3dStrength(strengthBox.getSelectedId() - 1);
            if (on3dChanged) on3dChanged();
        }
    };
    addAndMakeVisible(strengthBox);

    auto makeToggle = [this](juce::ToggleButton& b)
    {
        b.setLookAndFeel(&laf);
        b.setColour(juce::ToggleButton::textColourId, theme != nullptr ? theme->text : juce::Colours::white);
        b.setColour(juce::ToggleButton::tickColourId, theme != nullptr ? theme->accent : juce::Colours::white);
        addAndMakeVisible(b);
    };
    makeToggle(enableToggle);
    makeToggle(highlightToggle);
    makeToggle(thicknessToggle);

    enableToggle.onClick = [this]
    {
        proc.set3dEnabled(enableToggle.getToggleState());
        if (on3dChanged) on3dChanged();
    };
    highlightToggle.onClick = [this]
    {
        proc.set3dHighlight(highlightToggle.getToggleState());
        if (on3dChanged) on3dChanged();
    };
    thicknessToggle.onClick = [this]
    {
        proc.set3dThickness(thicknessToggle.getToggleState());
        if (on3dChanged) on3dChanged();
    };

    closeX.onClick = [this] { if (onRequestClose) onRequestClose(); };
    addAndMakeVisible(closeX);

    rebuildTexts();
}

void TdOverlay::rebuildTexts()
{
    strengthBox.clear(juce::dontSendNotification);
    strengthBox.addItem(Loc::tr("低"), 1);
    strengthBox.addItem(Loc::tr("中"), 2);
    strengthBox.addItem(Loc::tr("高"), 3);

    enableToggle.setButtonText(Loc::tr("启用 3D 倾斜"));
    highlightToggle.setButtonText(Loc::tr("高光"));
    thicknessToggle.setButtonText(Loc::tr("厚度"));

    syncControls();
    repaint();
}

void TdOverlay::syncControls()
{
    enableToggle.setToggleState(proc.get3dEnabled(), juce::dontSendNotification);
    strengthBox.setSelectedId(proc.get3dStrength() + 1, juce::dontSendNotification);
    highlightToggle.setToggleState(proc.get3dHighlight(), juce::dontSendNotification);
    thicknessToggle.setToggleState(proc.get3dThickness(), juce::dontSendNotification);
}

void TdOverlay::refresh()
{
    if (theme != nullptr)
    {
        strengthBox.setColour(juce::ComboBox::backgroundColourId, theme->button);
        strengthBox.setColour(juce::ComboBox::textColourId, theme->text);
        strengthBox.setColour(juce::ComboBox::outlineColourId, theme->ringOutline);
        strengthBox.setColour(juce::ComboBox::arrowColourId, theme->textDim);
        strengthBox.setColour(juce::PopupMenu::backgroundColourId, theme->panel);
        strengthBox.setColour(juce::PopupMenu::textColourId, theme->text);
        strengthBox.setColour(juce::PopupMenu::highlightedBackgroundColourId, theme->buttonOn);
        strengthBox.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

        for (auto* t : { &enableToggle, &highlightToggle, &thicknessToggle })
        {
            t->setColour(juce::ToggleButton::textColourId, theme->text);
            t->setColour(juce::ToggleButton::tickColourId, theme->accent);
        }
        closeX.setXColour(theme->text);
    }
    repaint();
}

void TdOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.55f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    int x = card.getX();
    int y = card.getY();
    int w = card.getWidth();

    g.setColour(theme->text);
    g.setFont(AppFonts::displayFont(26.0f));
    g.drawText("3D", x + 20, y + 16, w - 70, 32, juce::Justification::left);
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.0f));
    g.drawText(Loc::tr("3D 倾斜效果"), x + 21, y + 50, w - 40, 16, juce::Justification::left);

    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.5f));
    g.drawText(Loc::tr("倾斜强度"), x + 20, y + 112, w - 40, 16, juce::Justification::left);
}

juce::Rectangle<int> TdOverlay::getCardBounds()
{
    const int cardW = 360, cardH = 252;
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

void TdOverlay::resized()
{
    auto card = getCardBounds();
    int x = card.getX() + 20;
    int w = card.getWidth() - 40;
    int y = card.getY();

    closeX.setBounds(x + w - 30, y + 14, 30, 30);

    enableToggle.setBounds(x, y + 78, w, 22);
    strengthBox.setBounds(x, y + 130, w, 26);
    highlightToggle.setBounds(x, y + 168, w, 22);
    thicknessToggle.setBounds(x, y + 196, w, 22);
}

void TdOverlay::mouseUp(const juce::MouseEvent& e)
{
    if (! getCardBounds().contains(e.getPosition()))
        if (onRequestClose) onRequestClose();
}

// ---------------- ConfirmOverlay ----------------
ConfirmOverlay::ConfirmOverlay(const Theme*& t) : theme(t)
{
    okButton.setLookAndFeel(&laf);
    okButton.onClick = [this] { if (onConfirm) onConfirm(); };
    addAndMakeVisible(okButton);

    cancelButton.setLookAndFeel(&laf);
    cancelButton.onClick = [this] { if (onCancel) onCancel(); };
    addAndMakeVisible(cancelButton);

    setWantsKeyboardFocus(true);
}

void ConfirmOverlay::prepare(const juce::String& title, const juce::String& message,
                             const juce::String& okText, const juce::String& cancelText,
                             std::function<void()> onOk)
{
    titleText = title;
    messageText = message;
    okButton.setButtonText(okText);
    cancelButton.setButtonText(cancelText);
    onConfirm = std::move(onOk);

    refresh();
    grabKeyboardFocus();
}

void ConfirmOverlay::refresh()
{
    if (theme != nullptr)
    {
        okButton.setColour(juce::TextButton::buttonColourId, theme->buttonOn);
        okButton.setColour(juce::TextButton::buttonOnColourId, theme->buttonOn);
        okButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        okButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);

        cancelButton.setColour(juce::TextButton::buttonColourId, theme->button);
        cancelButton.setColour(juce::TextButton::buttonOnColourId, theme->buttonOn);
        cancelButton.setColour(juce::TextButton::textColourOffId, theme->text);
        cancelButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
    repaint();
}

juce::Rectangle<int> ConfirmOverlay::getCardBounds()
{
    const int cardW = 330, cardH = 178;
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

void ConfirmOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.45f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(titleText, card.getX() + 22, card.getY() + 20, card.getWidth() - 44, 22,
               juce::Justification::left);

    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.5f));
    g.drawFittedText(messageText, card.getX() + 22, card.getY() + 50,
                     card.getWidth() - 44, 44, juce::Justification::left, 2);
}

void ConfirmOverlay::resized()
{
    auto card = getCardBounds();
    const int bw = 96, bh = 32, gap = 10;
    const int by = card.getBottom() - 22 - bh;

    okButton.setBounds(card.getRight() - 22 - bw, by, bw, bh);
    cancelButton.setBounds(okButton.getX() - gap - bw, by, bw, bh);
}

void ConfirmOverlay::mouseUp(const juce::MouseEvent& e)
{
    if (! getCardBounds().contains(e.getPosition()))
        if (onCancel) onCancel();
}

bool ConfirmOverlay::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        if (onCancel) onCancel();
        return true;
    }
    if (k == juce::KeyPress::returnKey)
    {
        if (onConfirm) onConfirm();
        return true;
    }
    return false;
}

// ---------------- Editor ----------------
CircleChordEditor::CircleChordEditor(CircleChordProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      historyPanel(p, theme, useFlats,
                   [this](std::function<void()> action) { showConfirm(std::move(action)); })
{
    setSize(720, 540);

    addAndMakeVisible(circle);
    addAndMakeVisible(historyPanel);

    gearButton.onClick = [this] { openSettings(); };
    addAndMakeVisible(gearButton);

    applyTheme();
    startTimerHz(30);
}

CircleChordEditor::~CircleChordEditor()
{
    stopTimer();
    closeAbout();
    closeTd();
    closeSettings();
}

void CircleChordEditor::openSettings()
{
    if (settingsOverlay != nullptr) return;
    settingsOverlay = std::make_unique<SettingsOverlay>(
        processor, theme,
        [this] { applyTheme(); },
        [this] { openAbout(); },
        [this] { openTd(); },
        [this] { applyLanguage(); },
        [this] { closeSettings(); },
        [this](std::function<void()> action) { showConfirm(std::move(action)); });
    settingsOverlay->setBounds(getLocalBounds());
    addAndMakeVisible(settingsOverlay.get());
    settingsOverlay->refresh();
}

void CircleChordEditor::closeSettings()
{
    if (settingsOverlay != nullptr)
    {
        removeChildComponent(settingsOverlay.get());
        settingsOverlay.reset();
    }
}

void CircleChordEditor::openAbout()
{
    if (aboutOverlay != nullptr) return;
    aboutOverlay = std::make_unique<AboutOverlay>(
        theme,
        [this] { titleEgg = ! titleEgg; repaint(); },
        [this] { closeAbout(); });
    aboutOverlay->setBounds(getLocalBounds());
    addAndMakeVisible(aboutOverlay.get());
}

void CircleChordEditor::closeAbout()
{
    if (aboutOverlay != nullptr)
    {
        removeChildComponent(aboutOverlay.get());
        aboutOverlay.reset();
    }
}

void CircleChordEditor::openTd()
{
    if (tdOverlay != nullptr) return;
    tdOverlay = std::make_unique<TdOverlay>(
        processor, theme,
        [this] { applyTheme(); },
        [this] { closeTd(); });
    tdOverlay->setBounds(getLocalBounds());
    addAndMakeVisible(tdOverlay.get());
    tdOverlay->refresh();
}

void CircleChordEditor::closeTd()
{
    if (tdOverlay != nullptr)
    {
        removeChildComponent(tdOverlay.get());
        tdOverlay.reset();
    }
}

void CircleChordEditor::showConfirm(std::function<void()> action)
{
    if (theme == nullptr) return;

    if (confirmOverlay == nullptr)
    {
        confirmOverlay = std::make_unique<ConfirmOverlay>(theme);
        confirmOverlay->onCancel = [this] { closeConfirm(); };
        addChildComponent(confirmOverlay.get());
    }

    confirmOverlay->prepare(Loc::tr("清空和弦进行"),
                            Loc::tr("确定要清空全部和弦记录吗？此操作不可撤销。"),
                            Loc::tr("清空"), Loc::tr("取消"),
                            [this, action]
                            {
                                closeConfirm();
                                if (action) action();
                            });

    confirmOverlay->setBounds(getLocalBounds());
    confirmOverlay->setVisible(true);
    confirmOverlay->toFront(false);
}

void CircleChordEditor::closeConfirm()
{
    if (confirmOverlay != nullptr)
        confirmOverlay->setVisible(false);
}

void CircleChordEditor::applyTheme()
{
    int idx = processor.getThemeIndex();
    theme = &ThemeManager::themes()[idx];
    useFlats = processor.getUseFlats();

    Loc::set(processor.getLanguage());   // 语言全局状态（文案在 paint 中读取）

    // 折叠侧边栏时窗口收窄到仅容纳圈（圈位置/尺寸不变，避免跳动）
    bool collapsed = processor.getSidebarCollapsed();
    setSize(collapsed ? 498 : 720, 540);

    circle.setTheme(*theme);
    circle.setHistory(processor.getHistory());
    circle.setUseFlats(useFlats);
    circle.setKey(processor.getKey());
    circle.setNotation(processor.getChordNotation());
    circle.setCircleMode(processor.getCircleMode());
    circle.setPlayMode(processor.getPlayMode());
    circle.setMelodyTransition(processor.getMelodyPrevPc(),
                               processor.getMelodyCurrPc(),
                               processor.getMelodyTimeMs());
    circle.set3d(processor.get3dEnabled(), processor.get3dStrength(),
                 processor.get3dHighlight(), processor.get3dThickness());
    circle.setArrow(processor.getArrowEnabled(), processor.getArrowColorMode());

    gearButton.setIconSize(20.0f);
    gearButton.setIconColour(theme->text);
    historyPanel.refresh();

    if (settingsOverlay != nullptr)
        settingsOverlay->refresh();
    if (tdOverlay != nullptr)
        tdOverlay->refresh();
    if (confirmOverlay != nullptr)
        confirmOverlay->refresh();

    repaint();
}

// 语言切换：更新全局语言、重设所有打开中的弹窗文案并整体重绘
void CircleChordEditor::applyLanguage()
{
    Loc::set(processor.getLanguage());

    if (settingsOverlay != nullptr)
        settingsOverlay->rebuildTexts();
    if (tdOverlay != nullptr)
        tdOverlay->rebuildTexts();
    if (aboutOverlay != nullptr)
        aboutOverlay->rebuildTexts();

    circle.setArrow(processor.getArrowEnabled(), processor.getArrowColorMode());
    historyPanel.refresh();
    circle.repaint();
    historyPanel.repaint();
    repaint();
}

void CircleChordEditor::timerCallback()
{
    Loc::set(processor.getLanguage());

    useFlats = processor.getUseFlats();
    circle.setUseFlats(useFlats);
    circle.setCurrentChord(processor.getChordSnapshot());
    circle.setKey(processor.getKey());
    circle.setNotation(processor.getChordNotation());
    circle.setCircleMode(processor.getCircleMode());
    circle.setPlayMode(processor.getPlayMode());
    circle.setArrow(processor.getArrowEnabled(), processor.getArrowColorMode());
    circle.setMelodyTransition(processor.getMelodyPrevPc(),
                               processor.getMelodyCurrPc(),
                               processor.getMelodyTimeMs());
    circle.updateAnimation();
    historyPanel.repaint();
    repaint();
}

void CircleChordEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme != nullptr ? theme->background : juce::Colours::black);
    if (theme == nullptr) return;

    g.setColour(theme->text);
    g.setFont(AppFonts::displayFont(30.0f));
    // 彩蛋：关于窗口点击标题后，两个 C 替换为当前调式主音（无主音则为 ?）
    juce::String title = "CircleChord";
    if (titleEgg)
    {
        int key = processor.getKey();
        juce::String rn = key >= 0 ? ThemeManager::noteName(key, useFlats) : "?";
        title = rn + "ircle" + rn + "hord";
    }
    g.drawText(title, 20, 12, 280, 36, juce::Justification::left);

    if (processor.getSidebarCollapsed()) return;   // 折叠模式：不绘制右侧当前音符面板

    // 右侧"当前音符"面板（贴底）
    auto notes = processor.getActiveNotesSnapshot();
    const int px = 514, pw = 176;
    juce::Rectangle<float> sb(498.0f, 344.0f, 208.0f, 178.0f);
    g.setColour(theme->panel);
    g.fillRoundedRectangle(sb, 10.0f);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(Loc::tr("当前音符"), px, 356, pw, 22, juce::Justification::left);

    if (notes.empty())
    {
        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(13.0f));
        g.drawText(Loc::tr("暂无发声音符"), px, 392, pw, 24, juce::Justification::left);
    }
    else
    {
        juce::StringArray names;
        for (int n : notes)
            names.add(ThemeManager::noteNameWithOctave(n, useFlats));
        g.setColour(theme->text);
        g.setFont(AppFonts::font(14.0f));
        g.drawText(names.joinIntoString("  "), px, 390, pw, 26, juce::Justification::left);

        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(12.0f));
        g.drawText(Loc::tr("活动: ") + juce::String(notes.size())
                   + "   " + Loc::tr("音高: ") + juce::String(processor.getChordSnapshot().tonePcs.size()),
                   px, 422, pw, 22, juce::Justification::left);

        auto snap = processor.getChordSnapshot();
        if (snap.valid)
        {
            juce::String cn = ThemeManager::chordName(snap.rootPc, snap.templateIndex,
                                                      snap.bassPc, snap.isInversion, useFlats,
                                                      processor.getKey(), processor.getChordNotation());
            g.setColour(theme->accent);
            g.setFont(AppFonts::font(15.0f, true));
            g.drawText(cn, px, 462, pw, 26, juce::Justification::left);
        }
    }
}

void CircleChordEditor::resized()
{
    bool collapsed = processor.getSidebarCollapsed();

    // 圈位置/尺寸两种状态一致
    circle.setBounds(14, 52, 470, 470);

    if (collapsed)
    {
        gearButton.setBounds(448, 12, 36, 36);
        historyPanel.setVisible(false);
    }
    else
    {
        gearButton.setBounds(670, 12, 36, 36);
        historyPanel.setBounds(498, 52, 208, 280);
        historyPanel.setVisible(true);
    }

    if (settingsOverlay != nullptr)
        settingsOverlay->setBounds(getLocalBounds());
    if (aboutOverlay != nullptr)
        aboutOverlay->setBounds(getLocalBounds());
    if (confirmOverlay != nullptr)
        confirmOverlay->setBounds(getLocalBounds());
}
