#include "PluginEditor.h"
#include "AppFonts.h"
#include "Localization.h"

// ---------------- 和弦进行：复制/导出（主界面图标按钮与设置卡片共用） ----------------
namespace
{
    // 主题颜色补间：只插值 13 个颜色槽，其余字段取目标值
    Theme lerpTheme (const Theme& a, const Theme& b, float t)
    {
        Theme r = b;
        for (int i = 0; i < Theme::numColours; ++i)
            r.slot (i) = a.slot (i).interpolatedWith (b.slot (i), juce::jlimit (0.0f, 1.0f, t));
        return r;
    }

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
    g.setColour(theme->subPanel);          // 右侧两个信息面板共用一色
    g.fillRoundedRectangle(b, 10.0f);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(Loc::tr("和弦进行"), 16, 12, getWidth() - 32, 22, juce::Justification::left);

    auto entries = proc.getHistory().snapshot();
    int y = 38;
    int rowH = 24;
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

// ---------------- CardButton ----------------
CardButton::CardButton(const juce::String& title, const juce::String& subtitle)
    : juce::Button(title), caption(title), sub(subtitle)
{
    setClickingTogglesState(false);
}

void CardButton::setDetails(const juce::String& title, const juce::String& subtitle)
{
    if (caption != title || sub != subtitle) { caption = title; sub = subtitle; repaint(); }
}

void CardButton::setDots(const juce::Array<juce::Colour>& colours) { dots = colours; repaint(); }

void CardButton::setTitleFont(const juce::Font& f) { titleFont = f; customTitleFont = true; repaint(); }

void CardButton::setSelected(bool s) { if (selected != s) { selected = s; repaint(); } }

void CardButton::applyTheme(const Theme* t)
{
    if (t == nullptr) return;
    bg = t->button;
    border = t->ringOutline;
    fg = t->text;
    dim = t->textDim;
    accent = t->accent;
    repaint();
}

void CardButton::paintButton(juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat().reduced(0.5f);

    // 不可用（如中文语言下的纯拉丁字体）：整体压暗，点击已被 JUCE 屏蔽
    const bool on = isEnabled();
    auto fade = [on](juce::Colour c) { return on ? c : c.withMultipliedAlpha(0.35f); };

    auto fill = bg;
    if (on && (over || down)) fill = fill.brighter(down ? 0.04f : 0.09f);

    g.setColour(fade(fill));
    g.fillRoundedRectangle(b, 9.0f);
    g.setColour(fade(selected ? accent.withAlpha(0.9f) : border.withAlpha(0.5f)));
    g.drawRoundedRectangle(b, 9.0f, selected ? 1.8f : 1.2f);

    const bool compact = getHeight() < 70;
    const int dotsW = dots.isEmpty() ? 0 : (int) dots.size() * 14;

    auto title = customTitleFont ? titleFont : AppFonts::font(16.0f, true);
    g.setColour(fade(fg));
    g.setFont(title);
    g.drawText(caption, 14, 6, getWidth() - 30 - (compact ? dotsW : 0), 24,
               juce::Justification::left, false);

    if (sub.isNotEmpty())
    {
        // 副标题同样是该字体的预览：字体卡片上用卡片自带字体绘制
        g.setColour(fade(dim));
        g.setFont(customTitleFont ? titleFont.withHeight(13.5f)
                                  : AppFonts::font(12.5f));
        g.drawText(sub, 14, 31, getWidth() - 28, 17, juce::Justification::left, false);
    }

    if (! dots.isEmpty())
    {
        const float y = compact ? 12.0f : (float) getHeight() - 18.0f;
        float x = compact ? (float) getWidth() - 12.0f - (float) dots.size() * 14.0f : 14.0f;
        for (auto c : dots)
        {
            g.setColour(c);
            g.fillEllipse(x, y, 10.0f, 10.0f);
            g.setColour(juce::Colours::white.withAlpha(0.16f));
            g.drawEllipse(x, y, 10.0f, 10.0f, 0.8f);
            x += 14.0f;
        }
    }

    if (selected)
    {
        g.setColour(accent);
        g.fillEllipse((float) getWidth() - 16.0f, 8.0f, 6.0f, 6.0f);
    }
}

// ---------------- SwatchButton ----------------
SwatchButton::SwatchButton(const juce::String& name) : juce::Button(name)
{
    setClickingTogglesState(false);
}

void SwatchButton::setSwatch(juce::Colour c, const juce::String& label)
{
    colour = c; text = label; repaint();
}

void SwatchButton::applyTheme(const Theme* t)
{
    if (t == nullptr) return;
    borderColour = t->ringOutline;
    textColour = t->text;
    repaint();
}

void SwatchButton::paintButton(juce::Graphics& g, bool over, bool down)
{
    auto b = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(colour);
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(over || down ? borderColour.withAlpha(0.95f) : borderColour.withAlpha(0.45f));
    g.drawRoundedRectangle(b, 6.0f, 1.0f);

    const bool light = colour.getPerceivedBrightness() > 0.55f;
    g.setColour(light ? juce::Colours::black.withAlpha(0.72f)
                      : juce::Colours::white.withAlpha(0.9f));
    g.setFont(AppFonts::font(12.0f));
    g.drawText(text, b.reduced(8.0f, 0.0f), juce::Justification::centredLeft, false);
}

// ---------------- 颜色选择弹层 ----------------
namespace
{
    class ColourPickerContent : public juce::Component, private juce::ChangeListener
    {
    public:
        ColourPickerContent(juce::Colour initial, std::function<void(juce::Colour)> cb)
            : sel(juce::ColourSelector::showColourspace
                  | juce::ColourSelector::showColourAtTop
                  | juce::ColourSelector::editableColour
                  | juce::ColourSelector::showSliders
                  | juce::ColourSelector::showAlphaChannel),
              onPick(std::move(cb))
        {
            addAndMakeVisible(sel);
            sel.addChangeListener(this);
            sel.setCurrentColour(initial, juce::dontSendNotification);
            sel.setColour(juce::ColourSelector::backgroundColourId, juce::Colours::transparentBlack);
            setSize(286, 344);
        }

        void paint(juce::Graphics& g) override
        {
            // 棋盘格底：让半透明颜色一眼看出透明度
            g.fillAll(juce::Colour(0xff2a2f3a));
            const int cs = 8;
            for (int y = 0; y < getHeight(); y += cs)
                for (int x = ((y / cs) % 2) * cs; x < getWidth(); x += cs * 2)
                {
                    g.setColour(juce::Colour(0xff3a4150));
                    g.fillRect(x, y, cs, cs);
                }
        }

        void resized() override { sel.setBounds(getLocalBounds()); }

    private:
        void changeListenerCallback(juce::ChangeBroadcaster*) override
        {
            if (onPick) onPick(sel.getCurrentColour());
        }

        juce::ColourSelector sel;
        std::function<void(juce::Colour)> onPick;
    };
}

// ---------------- SettingsContent ----------------
static constexpr int kContentTop = 36;   // 副标题下沿

SettingsContent::SettingsContent(CircleChordProcessor& p, const Theme*& t,
                                 std::function<void()> changedCb,
                                 std::function<void()> titleClickedCb,
                                 std::function<void()> languageChangedCb,
                                 ConfirmRequest confirm,
                                 bool& egg)
    : proc(p), theme(t),
      onChanged(std::move(changedCb)),
      onTitleClick(std::move(titleClickedCb)),
      onLanguageChanged(std::move(languageChangedCb)),
      confirmRequest(std::move(confirm)),
      titleEgg(egg),
      miniList(p, t, 6)
{
    // 预设卡片
    const auto& presets = ThemeManager::presets();
    const auto& palettes = ThemeManager::themes();
    for (int i = 0; i < (int) presetCards.size() && i < (int) presets.size(); ++i)
    {
        auto card = std::make_unique<CardButton>(presets[(size_t) i].name, "");
        const auto& pal = palettes[(size_t) presets[(size_t) i].palette];
        juce::Array<juce::Colour> dots;
        dots.add(pal.background); dots.add(pal.panel); dots.add(pal.noteActive);
        dots.add(pal.rootActive); dots.add(pal.accent);
        card->setDots(dots);
        card->onClick = [this, i]
        {
            proc.applyAppearancePreset(i);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*card);
        presetCards[(size_t) i] = std::move(card);
    }

    // 用户自定义主题槽（3 个）+ 导出 / 导入
    for (int i = 0; i < CircleChordProcessor::numUserThemes; ++i)
    {
        auto card = std::make_unique<CardButton>(juce::String("Custom ") + juce::String(i + 1), "");
        juce::Array<juce::Colour> dots;
        dots.add(juce::Colour(0xff2a3142)); dots.add(juce::Colour(0xff4fc3f7));
        card->setDots(dots);
        card->onClick = [this, i]
        {
            proc.applyUserTheme(i);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*card);
        userCards[(size_t) i] = std::move(card);

        auto save = std::make_unique<IconTextButton>(BinaryData::save_svg, BinaryData::save_svgSize,
                                                     Loc::tr("存入此槽"));
        save->onClick = [this, i]
        {
            proc.saveUserTheme(i);
            refresh();
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*save);
        userSaveBtns[(size_t) i] = std::move(save);
    }

    themeExportBtn = std::make_unique<IconTextButton>(BinaryData::save_svg, BinaryData::save_svgSize,
                                                      Loc::tr("导出主题"));
    themeExportBtn->onClick = [this]
    {
        themeChooser = std::make_unique<juce::FileChooser>(Loc::tr("导出主题"),
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile("CircleChord.cctheme"),
            "*.cctheme");
        themeChooser->launchAsync(juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
            [this](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == juce::File()) return;
                if (! f.getFileName().containsIgnoreCase(".")) f = f.withFileExtension("cctheme");
                f.replaceWithText(proc.exportThemeXml());
            });
    };
    addAndMakeVisible(*themeExportBtn);

    themeImportBtn = std::make_unique<IconTextButton>(BinaryData::import_svg, BinaryData::import_svgSize,
                                                      Loc::tr("导入主题"));
    themeImportBtn->onClick = [this]
    {
        themeChooser = std::make_unique<juce::FileChooser>(Loc::tr("导入主题"),
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.cctheme");
        themeChooser->launchAsync(juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == juce::File() || ! f.existsAsFile()) return;
                if (! proc.importThemeXml(f.loadFileAsString()))
                {
                    themeStatus = Loc::tr("无法读取该主题文件");
                    refresh();
                    return;
                }
                themeStatus.clear();
                refresh();
                if (onChanged) onChanged();
            });
    };
    addAndMakeVisible(*themeImportBtn);

    // 调色板
    for (int i = 0; i < (int) paletteCards.size() && i < (int) palettes.size(); ++i)
    {
        const auto& pal = palettes[(size_t) i];
        auto card = std::make_unique<CardButton>(pal.name, "");
        juce::Array<juce::Colour> dots;
        dots.add(pal.background); dots.add(pal.panel); dots.add(pal.noteActive);
        dots.add(pal.rootActive); dots.add(pal.text);
        card->setDots(dots);
        card->onClick = [this, i]
        {
            proc.setThemeIndex(i);
            proc.setCustomColours(false);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*card);
        paletteCards[(size_t) i] = std::move(card);
    }

    // 正文字体卡片（每个字体 id 一个卡片，按可用列表摆放）
    for (int i = 0; i < AppFonts::numUiFonts; ++i)
    {
        auto b = std::make_unique<CardButton>(AppFonts::uiFontName(i), "");
        b->setTitleFont(AppFonts::uiFont(i, 15.0f, true));
        b->onClick = [this, i]
        {
            proc.setUiFont(i);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*b);
        bodyFontCards[(size_t) i] = std::move(b);

        auto c = std::make_unique<CardButton>(AppFonts::uiFontName(i), "");
        c->setTitleFont(AppFonts::uiFont(i, 15.0f, true));
        c->onClick = [this, i]
        {
            proc.setChordFont(i);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*c);
        chordFontCards[(size_t) i] = std::move(c);
    }

    // 标题字体卡片
    for (int i = 0; i < AppFonts::numTitleFonts; ++i)
    {
        auto card = std::make_unique<CardButton>(AppFonts::titleFontName(i), "");
        card->setTitleFont(AppFonts::titleFont(i, 16.0f));
        card->onClick = [this, i]
        {
            proc.setTitleFont(i);
            if (onChanged) onChanged();
        };
        addAndMakeVisible(*card);
        titleFontCards[(size_t) i] = std::move(card);
    }

    // 圈样式
    for (int i = 0; i < 2; ++i)
    {
        auto card = std::make_unique<CardButton>("", "");
        card->onClick = [this, i] { proc.setCircleStyle(i); if (onChanged) onChanged(); };
        addAndMakeVisible(*card);
        styleCards[(size_t) i] = std::move(card);
    }

    // 自定义颜色开关
    customToggle.setLookAndFeel(&laf);
    customToggle.onClick = [this]
    {
        const bool on = customToggle.getToggleState();
        if (on && ! proc.getCustomColours())
        {
            auto base = ThemeManager::resolved(proc.getThemeIndex(), false, {});
            for (int i = 0; i < Theme::numColours; ++i)
                proc.setCustomColour(i, base.slot(i));
        }
        proc.setCustomColours(on);
        if (onChanged) onChanged();
        refresh();
    };
    addAndMakeVisible(customToggle);

    // 颜色槽位
    for (int i = 0; i < Theme::numColours; ++i)
    {
        auto sw = std::make_unique<SwatchButton>(Loc::tr(ThemeManager::colourSlotName(i).toRawUTF8()));
        sw->onClick = [this, i]
        {
            // 未勾选「自定义颜色」时不允许改色（否则会与调色板覆盖冲突）
            if (! proc.getCustomColours()) return;

            auto current = proc.getCustomColour(i);

            auto content = std::make_unique<ColourPickerContent>(current,
                [this, i](juce::Colour c)
                {
                    proc.setCustomColour(i, c);
                    if (onChanged) onChanged();
                });

            if (auto* anchor = swatches[(size_t) i].get())
                juce::CallOutBox::launchAsynchronously(std::move(content),
                                                       anchor->getScreenBounds(), nullptr);
        };
        addAndMakeVisible(*sw);
        swatches[(size_t) i] = std::move(sw);
    }

    // 和弦连线开关
    chordWebToggle.setLookAndFeel(&laf);
    chordWebToggle.onClick = [this] { proc.setChordWeb(chordWebToggle.getToggleState()); if (onChanged) onChanged(); };
    addAndMakeVisible(chordWebToggle);

    // 下拉与开关
    for (auto* c : { &keyBox, &modeBox, &circleBox, &notationBox, &langBox, &arrowColorBox, &glowBox, &detectBox })
    {
        c->setLookAndFeel(&laf);
        addAndMakeVisible(c);
    }
    keyBox.onChange = [this] { int id = keyBox.getSelectedId(); proc.setKey(id <= 1 ? -1 : id - 2); };
    modeBox.onChange = [this] { if (modeBox.getSelectedId() >= 1) proc.setPlayMode(modeBox.getSelectedId() - 1); };
    circleBox.onChange = [this]
    {
        int id = circleBox.getSelectedId();
        if (id == 1) proc.setCircleMode(1);
        else if (id == 2) proc.setCircleMode(0);
    };
    notationBox.onChange = [this]
    {
        if (notationBox.getSelectedId() >= 1)
        {
            proc.setChordNotation(notationBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    arrowColorBox.onChange = [this]
    {
        if (arrowColorBox.getSelectedId() >= 1)
        {
            proc.setArrowColorMode(arrowColorBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    glowBox.onChange = [this]
    {
        if (glowBox.getSelectedId() >= 1)
        {
            proc.setGlowStyle(glowBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    detectBox.onChange = [this]
    {
        if (detectBox.getSelectedId() >= 1)
        {
            proc.setHoldMergeMode(detectBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    langBox.onChange = [this]
    {
        if (langBox.getSelectedId() >= 1)
        {
            proc.setLanguage(langBox.getSelectedId() - 1);
            auto cb = onLanguageChanged;
            juce::MessageManager::callAsync([cb] { if (cb) cb(); });
        }
    };

    for (auto* b : { &arrowToggle, &flatsToggle, &passToggle, &sidebarToggle })
    {
        b->setLookAndFeel(&laf);
        addAndMakeVisible(b);
    }
    arrowToggle.onClick = [this] { proc.setArrowEnabled(arrowToggle.getToggleState()); if (onChanged) onChanged(); };
    flatsToggle.onClick = [this]
    {
        proc.setUseFlats(flatsToggle.getToggleState());
        rebuildKeyItems();
        syncControls();
        if (onChanged) onChanged();
    };
    passToggle.onClick = [this] { proc.setPassthrough(passToggle.getToggleState()); };
    sidebarToggle.onClick = [this] { proc.setSidebarCollapsed(sidebarToggle.getToggleState()); if (onChanged) onChanged(); };

    // 3D 倾斜（原独立「3D 设置」卡片，现已并入本页）
    for (auto* t : { &tdEnableToggle, &tdHighlightToggle, &tdThicknessToggle })
    {
        t->setLookAndFeel(&laf);
        addAndMakeVisible(t);
    }
    tdStrengthBox.setLookAndFeel(&laf);
    addAndMakeVisible(tdStrengthBox);
    tdSpeedBox.setLookAndFeel(&laf);
    addAndMakeVisible(tdSpeedBox);

    tdEnableToggle.onClick = [this] { proc.set3dEnabled(tdEnableToggle.getToggleState()); if (onChanged) onChanged(); };
    tdHighlightToggle.onClick = [this] { proc.set3dHighlight(tdHighlightToggle.getToggleState()); if (onChanged) onChanged(); };
    tdThicknessToggle.onClick = [this] { proc.set3dThickness(tdThicknessToggle.getToggleState()); if (onChanged) onChanged(); };
    tdStrengthBox.onChange = [this]
    {
        if (tdStrengthBox.getSelectedId() >= 1)
        {
            proc.set3dStrength(tdStrengthBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    tdSpeedBox.onChange = [this]
    {
        if (tdSpeedBox.getSelectedId() >= 1)
        {
            proc.set3dSpeed(tdSpeedBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };

    // 背景与动效（0.7.0 Stage 2）
    for (auto* c : { &bgBox, &bgFitBox, &animLevelBox, &fpsBox, &windowSizeBox })
    {
        c->setLookAndFeel(&laf);
        addAndMakeVisible(c);
    }
    windowSizeBox.onChange = [this]
    {
        if (windowSizeBox.getSelectedId() >= 1)
        {
            static const int pct[] = { 60, 85, 100, 115, 130 };
            proc.setEditorScale(pct[juce::jlimit(0, 4, windowSizeBox.getSelectedId() - 1)]);
            if (onChanged) onChanged();
        }
    };
    bgIntensity.setLookAndFeel(&laf);
    bgIntensity.setSliderStyle(juce::Slider::LinearHorizontal);
    bgIntensity.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 22);
    bgIntensity.setRange(0.0, 100.0, 1.0);
    bgIntensity.setScrollWheelEnabled(false);
    addAndMakeVisible(bgIntensity);
    bgMotionToggle.setLookAndFeel(&laf);
    addAndMakeVisible(bgMotionToggle);

    bgBox.onChange = [this]
    {
        if (bgBox.getSelectedId() >= 1)
        {
            proc.setBgStyle(bgBox.getSelectedId() - 1);
            if (onChanged) onChanged();
            resized();
        }
    };
    bgIntensity.onValueChange = [this]
    {
        proc.setBgIntensity((int) bgIntensity.getValue());
        if (onChanged) onChanged();
    };
    bgFitBox.onChange = [this]
    {
        if (bgFitBox.getSelectedId() >= 1)
        {
            proc.setBgImageFit(bgFitBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    bgMotionToggle.onClick = [this]
    {
        proc.setBgMotion(bgMotionToggle.getToggleState());
        if (onChanged) onChanged();
    };

    // 「图片」背景：导入/替换图片按钮（常驻，显示当前图片名）
    bgImageBtn = std::make_unique<IconTextButton>(BinaryData::import_svg, BinaryData::import_svgSize,
                                                  Loc::tr("默认背景图"));
    bgImageBtn->setSubtitle(Loc::tr("点击以替换背景图片"));
    bgImageBtn->onClick = [this]
    {
        bgChooser = std::make_unique<juce::FileChooser>(Loc::tr("选择背景图片"),
            juce::File::getSpecialLocation(juce::File::userPicturesDirectory),
            "*.png;*.jpg;*.jpeg;*.bmp;*.gif");
        bgChooser->launchAsync(juce::FileBrowserComponent::openMode
                               | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == juce::File() || ! f.existsAsFile()) return;

                // 复制到应用数据目录，避免原图被移动/删除后背景丢失
                auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                              .getChildFile("CircleChord").getChildFile("Backgrounds");
                dir.createDirectory();
                auto dest = dir.getChildFile("bg_" + f.getFileName());
                if (dest != f) dest.deleteFile();
                if (dest != f && ! f.copyFileTo(dest)) dest = f;

                proc.setBgImagePath(dest.getFullPathName());
                proc.setBgStyle(4);                     // 选完图片自动切到「图片」背景
                bgBox.setSelectedId(5, juce::dontSendNotification);
                updateBgImageBtnText();
                if (onChanged) onChanged();
                refresh();
            });
    };
    addAndMakeVisible(*bgImageBtn);

    // 整体色相偏移
    hueShift.setLookAndFeel(&laf);
    hueShift.setSliderStyle(juce::Slider::LinearHorizontal);
    hueShift.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 22);
    hueShift.setRange(-180.0, 180.0, 1.0);
    hueShift.setTextValueSuffix(juce::String::fromUTF8("°"));
    hueShift.setScrollWheelEnabled(false);   // 让滚轮滚页面，而不是误改数值
    addAndMakeVisible(hueShift);
    hueShift.onValueChange = [this]
    {
        proc.setHueShift((int) hueShift.getValue());
        if (onChanged) onChanged();
    };
    animLevelBox.onChange = [this]
    {
        if (animLevelBox.getSelectedId() >= 1)
        {
            proc.setAnimLevel(animLevelBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };
    fpsBox.onChange = [this]
    {
        if (fpsBox.getSelectedId() >= 1)
        {
            proc.setAnimFps(fpsBox.getSelectedId() - 1);
            if (onChanged) onChanged();
        }
    };

    // 和弦进行操作
    addAndMakeVisible(miniList);
    for (auto* b : { &progCopyBtn, &progExportBtn, &progClearBtn })
        addAndMakeVisible(b);

    progCopyBtn.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty()) { setProgStatus(Loc::tr("没有可导出的和弦")); return; }
        juce::SystemClipboard::copyTextToClipboard(progressionText(proc, proc.getUseFlats()));
        setProgStatus(Loc::tr("已复制") + " " + juce::String((int) entries.size()));
    };
    progExportBtn.onClick = [this]
    {
        auto entries = proc.getHistory().snapshot();
        if (entries.empty()) { setProgStatus(Loc::tr("没有可导出的和弦")); return; }
        juce::Component::SafePointer<SettingsContent> safe(this);
        exportProgression(proc, proc.getUseFlats(), progChooser,
                          [safe](const juce::String& msg)
                          {
                              if (safe != nullptr) safe->setProgStatus(msg);
                          });
    };
    progClearBtn.onClick = [this]
    {
        auto action = [this] { proc.getHistoryMut().clear(); setProgStatus(Loc::tr("已清空")); };
        if (confirmRequest) confirmRequest(action);
        else action();
    };

    rebuildTexts();
    setTab(TabOptions);
}

void SettingsContent::setProgStatus(const juce::String& text)
{
    progStatus = text;
    repaint();

    juce::Component::SafePointer<SettingsContent> safe(this);
    juce::Timer::callAfterDelay(2600, [safe]
                                {
                                    if (safe != nullptr)
                                    {
                                        safe->progStatus.clear();
                                        safe->repaint();
                                    }
                                });
}

juce::String SettingsContent::tabSubtitle(int t) const
{
    juce::String s;
    switch (t)
    {
        case TabDisplay:    s = Loc::tr("显示");       break;
        case TabTheme:      s = Loc::tr("主题");       break;
        case TabAppearance: s = Loc::tr("自定义外观"); break;
        case TabAbout:      s = Loc::tr("关于");       break;
        default:            s = Loc::tr("选项");       break;
    }
    return Loc::get() == Loc::English ? s.toUpperCase() : s;
}

void SettingsContent::setTab(int t)
{
    currentTab = juce::jlimit(0, numTabs - 1, t);
    resized();
    repaint();
}

void SettingsContent::syncControls()
{
    keyBox.setSelectedId(proc.getKey() < 0 ? 1 : proc.getKey() + 2, juce::dontSendNotification);
    circleBox.setSelectedId(proc.getCircleMode() == 1 ? 1 : 2, juce::dontSendNotification);
    notationBox.setSelectedId(proc.getChordNotation() + 1, juce::dontSendNotification);
    modeBox.setSelectedId(proc.getPlayMode() + 1, juce::dontSendNotification);
    langBox.setSelectedId(proc.getLanguage() + 1, juce::dontSendNotification);
    arrowColorBox.setSelectedId(proc.getArrowColorMode() + 1, juce::dontSendNotification);
    glowBox.setSelectedId(proc.getGlowStyle() + 1, juce::dontSendNotification);
    detectBox.setSelectedId(proc.getHoldMergeMode() + 1, juce::dontSendNotification);
    arrowToggle.setToggleState(proc.getArrowEnabled(), juce::dontSendNotification);
    flatsToggle.setToggleState(proc.getUseFlats(), juce::dontSendNotification);
    passToggle.setToggleState(proc.getPassthrough(), juce::dontSendNotification);
    sidebarToggle.setToggleState(proc.getSidebarCollapsed(), juce::dontSendNotification);
    chordWebToggle.setToggleState(proc.getChordWeb(), juce::dontSendNotification);
    customToggle.setToggleState(proc.getCustomColours(), juce::dontSendNotification);

    tdEnableToggle.setToggleState(proc.get3dEnabled(), juce::dontSendNotification);
    tdStrengthBox.setSelectedId(proc.get3dStrength() + 1, juce::dontSendNotification);
    tdSpeedBox.setSelectedId(proc.get3dSpeed() + 1, juce::dontSendNotification);
    tdHighlightToggle.setToggleState(proc.get3dHighlight(), juce::dontSendNotification);
    tdThicknessToggle.setToggleState(proc.get3dThickness(), juce::dontSendNotification);

    bgBox.setSelectedId(proc.getBgStyle() + 1, juce::dontSendNotification);
    bgFitBox.setSelectedId(proc.getBgImageFit() + 1, juce::dontSendNotification);
    bgIntensity.setValue(proc.getBgIntensity(), juce::dontSendNotification);
    bgMotionToggle.setToggleState(proc.getBgMotion(), juce::dontSendNotification);
    hueShift.setValue(proc.getHueShift(), juce::dontSendNotification);
    {
        const int sc = proc.getEditorScale();
        const int id = sc <= 72 ? 1 : (sc <= 92 ? 2 : (sc <= 107 ? 3 : (sc <= 122 ? 4 : 5)));
        windowSizeBox.setSelectedId(id, juce::dontSendNotification);
    }
    updateBgImageBtnText();
    if (bgImageBtn != nullptr) bgImageBtn->setVisible(currentTab == TabAppearance);
    animLevelBox.setSelectedId(proc.getAnimLevel() + 1, juce::dontSendNotification);
    fpsBox.setSelectedId(proc.getAnimFps() + 1, juce::dontSendNotification);

    syncUserCards();
}

void SettingsContent::updateSelection()
{
    const int preset = proc.getAppearancePreset();
    for (int i = 0; i < (int) presetCards.size(); ++i)
        if (presetCards[(size_t) i] != nullptr)
            presetCards[(size_t) i]->setSelected(preset == i);

    const bool custom = proc.getCustomColours();
    for (int i = 0; i < (int) paletteCards.size(); ++i)
        if (paletteCards[(size_t) i] != nullptr)
            paletteCards[(size_t) i]->setSelected(! custom && proc.getThemeIndex() == i);

    for (int i = 0; i < AppFonts::numUiFonts; ++i)
    {
        if (bodyFontCards[(size_t) i] != nullptr)
            bodyFontCards[(size_t) i]->setSelected(proc.getUiFont() == i);
        if (chordFontCards[(size_t) i] != nullptr)
            chordFontCards[(size_t) i]->setSelected(proc.getChordFont() == i);
    }

    for (int i = 0; i < AppFonts::numTitleFonts; ++i)
        if (titleFontCards[(size_t) i] != nullptr)
            titleFontCards[(size_t) i]->setSelected(proc.getTitleFont() == i);

    for (int i = 0; i < 2; ++i)
        if (styleCards[(size_t) i] != nullptr)
            styleCards[(size_t) i]->setSelected(proc.getCircleStyle() == i);

    auto now = ThemeManager::resolved(proc.getThemeIndex(), proc.getCustomColours(), {});
    for (int i = 0; i < Theme::numColours; ++i)
    {
        auto c = proc.getCustomColours() ? proc.getCustomColour(i) : now.slot(i);
        if (swatches[(size_t) i] != nullptr)
            swatches[(size_t) i]->setSwatch(c, Loc::tr(ThemeManager::colourSlotName(i).toRawUTF8()));
    }
}

void SettingsContent::updateBgImageBtnText()
{
    if (bgImageBtn == nullptr) return;

    juce::String name = Loc::tr("默认背景图");
    const auto p = proc.getBgImagePath();
    if (p.isNotEmpty())
    {
        const juce::File f(p);
        if (f.existsAsFile()) name = f.getFileName();
    }
    bgImageBtn->setButtonText(name);
    bgImageBtn->setSubtitle(Loc::tr("点击以替换背景图片"));
}

void SettingsContent::syncUserCards()
{
    for (int i = 0; i < CircleChordProcessor::numUserThemes; ++i)
    {
        const auto& u = proc.getUserTheme(i);
        userCards[(size_t) i]->setDetails(Loc::tr("自定义 ") + juce::String(i + 1),
                                          u.used ? Loc::tr("点击应用") : Loc::tr("空槽位"));
        if (u.used)
        {
            juce::Array<juce::Colour> dots;
            dots.add(u.colours[(size_t) Theme::Background]);
            dots.add(u.colours[(size_t) Theme::Panel]);
            dots.add(u.colours[(size_t) Theme::NoteActive]);
            dots.add(u.colours[(size_t) Theme::Accent]);
            userCards[(size_t) i]->setDots(dots);
        }
        userCards[(size_t) i]->setEnabled(true);
        userSaveBtns[(size_t) i]->setButtonText(Loc::tr("存入此槽"));
        userCards[(size_t) i]->setSelected(u.used && proc.getUserThemeMatches(i));
    }

    if (themeExportBtn != nullptr) themeExportBtn->setButtonText(Loc::tr("导出主题"));
    if (themeImportBtn != nullptr) themeImportBtn->setButtonText(Loc::tr("导入主题"));
}

void SettingsContent::rebuildFontCards()
{
    // 无论语言，所有字体都列出；中文语言下纯拉丁字体只禁用「正文」，仍可作和弦字体
    bodyIds  = AppFonts::allUiFonts();
    chordIds = AppFonts::allUiFonts();

    for (int i = 0; i < AppFonts::numUiFonts; ++i)
    {
        const juce::String name = AppFonts::uiFontName(i);

        if (auto* b = bodyFontCards[(size_t) i].get())
        {
            b->setDetails(name, AppFonts::isLatinOnly(i) ? "Aa Bb 123" : U8("Aa 中文 123"));
            b->setTitleFont(AppFonts::uiFont(i, 15.0f, true));
            b->setEnabled(AppFonts::uiAllowed(i));
            b->setVisible(true);
        }
        if (auto* c = chordFontCards[(size_t) i].get())
        {
            c->setDetails(name, AppFonts::musicalText(i, U8("C#m7  B♭")));
            c->setTitleFont(AppFonts::uiFont(i, 15.0f, true));
            c->setEnabled(AppFonts::chordAllowed(i));
            c->setVisible(true);
        }
    }

    for (int i = 0; i < AppFonts::numTitleFonts; ++i)
        if (auto* c = titleFontCards[(size_t) i].get())
        {
            c->setDetails(AppFonts::titleFontName(i), "CircleChord");
            c->setTitleFont(AppFonts::titleFont(i, 16.0f));
        }
}

void SettingsContent::rebuildTexts()
{
    const auto& presets = ThemeManager::presets();
    const auto& palettes = ThemeManager::themes();
    for (int i = 0; i < (int) presetCards.size() && i < (int) presets.size(); ++i)
    {
        const auto& p = presets[(size_t) i];
        const juce::String style = p.circleStyle == 1 ? Loc::tr("点阵") : Loc::tr("环带");
        presetCards[(size_t) i]->setDetails(p.name, palettes[(size_t) p.palette].name + " · " + style);
    }

    for (int i = 0; i < (int) paletteCards.size() && i < (int) palettes.size(); ++i)
        paletteCards[(size_t) i]->setDetails(palettes[(size_t) i].name,
                                             palettes[(size_t) i].dark ? Loc::tr("深色") : Loc::tr("浅色"));

    syncUserCards();

    rebuildFontCards();

    styleCards[0]->setDetails(Loc::tr("环带"), Loc::tr("经典扇区"));
    styleCards[1]->setDetails(Loc::tr("点阵"), Loc::tr("十二个节点"));

    customToggle.setButtonText(Loc::tr("自定义颜色"));
    chordWebToggle.setButtonText(Loc::tr("和声连线（点阵）"));

    arrowToggle.setButtonText(Loc::tr("显示进行箭头"));
    flatsToggle.setButtonText(Loc::tr("使用降号（b / #）"));
    passToggle.setButtonText(Loc::tr("MIDI 透传"));
    sidebarToggle.setButtonText(Loc::tr("折叠侧边栏"));

    tdEnableToggle.setButtonText(Loc::tr("启用 3D 倾斜"));
    tdHighlightToggle.setButtonText(Loc::tr("高光"));
    tdThicknessToggle.setButtonText(Loc::tr("厚度"));

    // 背景与动效
    bgBox.clear(juce::dontSendNotification);
    bgBox.addItem(Loc::tr("纯色"), 1);
    bgBox.addItem(Loc::tr("网格"), 2);
    bgBox.addItem(Loc::tr("渐变"), 3);
    bgBox.addItem(Loc::tr("极光"), 4);
    bgBox.addItem(Loc::tr("图片"), 5);

    // 图片比例（仅「图片」背景生效）
    bgFitBox.clear(juce::dontSendNotification);
    bgFitBox.addItem(Loc::tr("拉伸"), 1);
    bgFitBox.addItem(Loc::tr("适应"), 2);
    bgFitBox.addItem(Loc::tr("填充"), 3);
    bgFitBox.addItem(Loc::tr("平铺"), 4);

    if (bgImageBtn != nullptr) updateBgImageBtnText();

    bgMotionToggle.setButtonText(Loc::tr("背景动画"));

    // 窗口大小
    windowSizeBox.clear(juce::dontSendNotification);
    windowSizeBox.addItem("60%", 1);
    windowSizeBox.addItem("85%", 2);
    windowSizeBox.addItem("100%", 3);
    windowSizeBox.addItem("115%", 4);
    windowSizeBox.addItem("130%", 5);

    animLevelBox.clear(juce::dontSendNotification);
    animLevelBox.addItem(Loc::tr("关闭"), 1);
    animLevelBox.addItem(Loc::tr("轻"), 2);
    animLevelBox.addItem(Loc::tr("标准"), 3);
    animLevelBox.addItem(Loc::tr("强"), 4);

    fpsBox.clear(juce::dontSendNotification);
    fpsBox.addItem("30 fps", 1);
    fpsBox.addItem("60 fps", 2);

    tdStrengthBox.clear(juce::dontSendNotification);
    tdStrengthBox.addItem(Loc::tr("低"), 1);
    tdStrengthBox.addItem(Loc::tr("中"), 2);
    tdStrengthBox.addItem(Loc::tr("高"), 3);

    tdSpeedBox.clear(juce::dontSendNotification);
    tdSpeedBox.addItem(Loc::tr("慢"), 1);
    tdSpeedBox.addItem(Loc::tr("标准"), 2);
    tdSpeedBox.addItem(Loc::tr("快"), 3);

    progCopyBtn.setButtonText(Loc::tr("复制"));
    progExportBtn.setButtonText(Loc::tr("导出"));
    progClearBtn.setButtonText(Loc::tr("清空"));

    // 字号比列表正文略大，读起来更清楚（列表 13pt）
    progCopyBtn.setTextHeight(14.0f);
    progExportBtn.setTextHeight(14.0f);
    progClearBtn.setTextHeight(14.0f);

    rebuildKeyItems();

    circleBox.clear(juce::dontSendNotification);
    circleBox.addItem(Loc::tr("半度"), 1);
    circleBox.addItem(Loc::tr("五度"), 2);

    glowBox.clear(juce::dontSendNotification);
    glowBox.addItem(Loc::tr("硬边"), 1);
    glowBox.addItem(Loc::tr("柔光"), 2);
    glowBox.addItem(Loc::tr("关闭"), 3);

    notationBox.clear(juce::dontSendNotification);
    notationBox.addItem(Loc::tr("音名"), 1);
    notationBox.addItem(Loc::tr("级数"), 2);

    modeBox.clear(juce::dontSendNotification);
    modeBox.addItem(Loc::tr("和弦模式"), 1);
    modeBox.addItem(Loc::tr("旋律模式"), 2);

    arrowColorBox.clear(juce::dontSendNotification);
    arrowColorBox.addItem(Loc::tr("跟随主题"), 1);
    arrowColorBox.addItem(Loc::tr("彩色"), 2);

    detectBox.clear(juce::dontSendNotification);
    detectBox.addItem(Loc::tr("关"), 1);
    detectBox.addItem(Loc::tr("旧版"), 2);
    detectBox.addItem(Loc::tr("新版"), 3);

    langBox.clear(juce::dontSendNotification);
    langBox.addItem(U8("中文"), 1);
    langBox.addItem("English", 2);
    langBox.setLookAndFeel(&cjkLaf);   // 「中文」用 Noto Sans，避免英文字体缺字

    syncControls();
    updateSelection();
    resized();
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

void SettingsContent::styleSlider(juce::Slider& s)
{
    if (theme == nullptr) return;
    s.setColour(juce::Slider::thumbColourId, theme->accent);
    s.setColour(juce::Slider::trackColourId, theme->accent.withAlpha(0.75f));
    s.setColour(juce::Slider::backgroundColourId, theme->button);
    s.setColour(juce::Slider::textBoxTextColourId, theme->text);
    s.setColour(juce::Slider::textBoxBackgroundColourId, theme->button);
    s.setColour(juce::Slider::textBoxOutlineColourId, theme->ringOutline);
    s.setColour(juce::Slider::textBoxHighlightColourId, theme->accent.withAlpha(0.35f));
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
        for (auto& c : presetCards)     if (c != nullptr) c->applyTheme(theme);
        for (auto& c : paletteCards)    if (c != nullptr) c->applyTheme(theme);
        for (auto& c : bodyFontCards)   if (c != nullptr) c->applyTheme(theme);
        for (auto& c : chordFontCards)  if (c != nullptr) c->applyTheme(theme);
        for (auto& c : titleFontCards)  if (c != nullptr) c->applyTheme(theme);
        for (auto& c : styleCards)      if (c != nullptr) c->applyTheme(theme);
        for (auto& s : swatches)        if (s != nullptr) s->applyTheme(theme);
        styleSlider(hueShift);
        if (bgImageBtn != nullptr) bgImageBtn->setColours(theme->button, theme->ringOutline, theme->text);
        for (auto& c : userCards)        if (c != nullptr) c->applyTheme(theme);
        for (auto& b : userSaveBtns)     if (b != nullptr) b->setColours(theme->button, theme->ringOutline, theme->text);
        if (themeExportBtn != nullptr)   themeExportBtn->setColours(theme->button, theme->ringOutline, theme->text);
        if (themeImportBtn != nullptr)   themeImportBtn->setColours(theme->button, theme->ringOutline, theme->text);

        for (auto* c : { &keyBox, &modeBox, &circleBox, &notationBox, &langBox, &arrowColorBox,
                         &glowBox, &bgBox, &bgFitBox, &animLevelBox, &fpsBox, &windowSizeBox, &detectBox })
            styleCombo(*c);
        styleSlider(bgIntensity);
        for (auto* t : { &arrowToggle, &flatsToggle, &passToggle, &sidebarToggle,
                         &chordWebToggle, &customToggle, &bgMotionToggle })
            styleToggle(*t);

        for (auto* t : { &tdEnableToggle, &tdHighlightToggle, &tdThicknessToggle })
            styleToggle(*t);
        styleCombo(tdStrengthBox);
        styleCombo(tdSpeedBox);

        for (auto* b : { &progCopyBtn, &progExportBtn, &progClearBtn })
            b->setColours(theme->button, theme->ringOutline, theme->text);
        miniList.repaint();
    }

    syncControls();      // 预设/语言等外部改动后，下拉与滑杆跟随真实值
    updateSelection();
    repaint();
}

void SettingsContent::layoutOptions(int x, int w)
{
    int y = kContentTop;
    auto label = [&](const juce::String& t) { labelRects.push_back({ t, { x, y, w, 20 }, 15.0f }); y += 24; };

    label(Loc::tr("语言"));
    langBox.setBounds(x, y, w, 28); y += 42;

    label(Loc::tr("窗口大小"));
    windowSizeBox.setBounds(x, y, w, 28); y += 46;

    label(Loc::tr("按住合并"));
    detectBox.setBounds(x, y, w, 28); y += 42;

    flatsToggle.setBounds(x, y, w, 24); y += 30;
    passToggle.setBounds(x, y, w, 24); y += 30;
    sidebarToggle.setBounds(x, y, w, 24); y += 40;

    labelRects.push_back({ Loc::tr("和弦进行"), { x, y, w, 20 } });
    y += 26;

    const int listW = 210, gapX = 12, boxH = 176;
    miniList.setBounds(x, y, listW, boxH);

    const int bx = x + listW + gapX;
    const int bw = w - listW - gapX;

    // 与左侧列表框上下齐平：整块高度 = boxH，三个按钮等分，间距与列表行间距一致（4）
    const int bgap = 4;
    const int bh = (boxH - bgap * 2) / 3;      // 176 → 56
    progCopyBtn.setBounds(bx, y, bw, bh);
    progExportBtn.setBounds(bx, y + bh + bgap, bw, bh);
    progClearBtn.setBounds(bx, y + (bh + bgap) * 2, bw, boxH - (bh + bgap) * 2);
    y += boxH + 8;

    if (progStatus.isNotEmpty())
    {
        labelRects.push_back({ progStatus, { x, y, w, 18 } });
        y += 22;
    }

    contentH = y + 8;
}

void SettingsContent::layoutDisplay(int x, int w)
{
    int y = kContentTop;
    auto label = [&](const juce::String& t) { labelRects.push_back({ t, { x, y, w, 20 }, 15.0f }); y += 24; };

    label(Loc::tr("调式主音"));
    keyBox.setBounds(x, y, w, 28); y += 42;

    label(Loc::tr("模式"));
    modeBox.setBounds(x, y, w, 28); y += 42;

    label(Loc::tr("音程"));
    circleBox.setBounds(x, y, w, 28); y += 42;

    label(Loc::tr("和弦记法"));
    notationBox.setBounds(x, y, w, 28); y += 46;

    // ---- 五度圈（从「自定义外观」「选项」合并而来）----
    labelRects.push_back({ Loc::tr("五度圈"), { x, y, w, 22 }, 21.0f });
    y += 28;
    {
        const int cw = (w - 10) / 2;
        for (int i = 0; i < 2; ++i)
            if (styleCards[(size_t) i] != nullptr)
                styleCards[(size_t) i]->setBounds(x + i * (cw + 10), y, cw, 84);
    }
    y += 92;

    label(Loc::tr("外发光"));
    glowBox.setBounds(x, y, w, 28); y += 34;

    chordWebToggle.setBounds(x, y, w, 24); y += 30;
    arrowToggle.setBounds(x, y, w, 24); y += 30;

    label(Loc::tr("箭头颜色"));
    arrowColorBox.setBounds(x, y, w, 28); y += 42;

    // ---- 3D 倾斜（从「自定义外观」移来）----
    labelRects.push_back({ Loc::tr("3D 倾斜"), { x, y, w, 22 }, 21.0f });
    y += 28;
    tdEnableToggle.setBounds(x, y, w, 24); y += 30;

    label(Loc::tr("倾斜强度"));
    tdStrengthBox.setBounds(x, y, w, 28); y += 36;

    label(Loc::tr("过渡速度"));
    tdSpeedBox.setBounds(x, y, w, 28); y += 36;

    tdHighlightToggle.setBounds(x, y, w, 24); y += 30;
    tdThicknessToggle.setBounds(x, y, w, 24); y += 30;

    contentH = y;
}

void SettingsContent::layoutTheme(int x, int w)
{
    const int cw = (w - 12) / 2;
    for (int i = 0; i < (int) presetCards.size(); ++i)
    {
        if (presetCards[(size_t) i] == nullptr) continue;
        const int col = i % 2, row = i / 2;
        presetCards[(size_t) i]->setBounds(x + col * (cw + 12), kContentTop + row * 96, cw, 84);
    }

    int y = kContentTop + 4 * 96 + 8;

    // ---- 用户自定义主题槽 ----
    labelRects.push_back({ Loc::tr("自定义主题"), { x, y, w, 22 }, 21.0f });
    y += 28;

    const int saveW = 94;
    for (int i = 0; i < CircleChordProcessor::numUserThemes; ++i)
    {
        userCards[(size_t) i]->setBounds(x, y, w - saveW - 10, 54);
        userSaveBtns[(size_t) i]->setBounds(x + w - saveW, y, saveW, 54);
        y += 62;
    }

    // ---- 导出 / 导入 ----
    const int bw = (w - 12) / 2;
    themeExportBtn->setBounds(x, y, bw, 38);
    themeImportBtn->setBounds(x + bw + 12, y, bw, 38);
    y += 46;

    if (themeStatus.isNotEmpty())
    {
        labelRects.push_back({ themeStatus, { x, y, w, 18 }, 13.0f });
        y += 22;
    }

    contentH = y + 4;
}

void SettingsContent::layoutAppearance(int x, int w)
{
    int y = kContentTop;
    auto label = [&](const juce::String& t, float size = 15.0f)
    {
        labelRects.push_back({ t, { x, y, w, 22 }, size });
        y += 26;
    };

    const int cw = (w - 10) / 2;

    // ---- 配色 ----
    label(Loc::tr("配色"), 21.0f);
    for (int i = 0; i < (int) paletteCards.size(); ++i)
    {
        if (paletteCards[(size_t) i] == nullptr) continue;
        const int col = i % 2, row = i / 2;
        paletteCards[(size_t) i]->setBounds(x + col * (cw + 10), y + row * 58, cw, 50);
    }
    y += (((int) paletteCards.size() + 1) / 2) * 58 + 4;

    // 整体色相偏移：一次性旋转整套配色的色相
    labelRects.push_back({ Loc::tr("整体色相偏移"), { x, y, w, 20 }, 13.5f });
    y += 22;
    hueShift.setBounds(x, y, w, 26); y += 34;

    customToggle.setBounds(x, y, w, 24); y += 32;

    labelRects.push_back({ Loc::tr("勾选后，点击色块以修改颜色"),
                           { x, y, w, 20 }, 13.5f, true });   // 次级文字
    y += 22;

    const int sw = (w - 3 * 8) / 4, sh = 36;
    const int swRows = (Theme::numColours + 3) / 4;
    {
        // 0.7.4：只改界面展示顺序（按语义分组），色槽索引与存档不变
        const auto& order = ThemeManager::colourSlotDisplayOrder();
        for (int k = 0; k < Theme::numColours; ++k)
        {
            const int slot = order[(size_t) k];
            if (slot < 0 || slot >= Theme::numColours) continue;
            if (swatches[(size_t) slot] == nullptr) continue;
            const int col = k % 4, row = k / 4;
            swatches[(size_t) slot]->setBounds(x + col * (sw + 8), y + row * (sh + 8), sw, sh);
        }
    }
    y += swRows * (sh + 8) + 10;

    // ---- 字体 ----
    label(Loc::tr("字体"), 21.0f);

    label(Loc::tr("正文"), 15.0f);
    {
        int k = 0;
        for (auto id : bodyIds)
        {
            if (auto* c = bodyFontCards[(size_t) id].get())
                c->setBounds(x + (k % 2) * (cw + 10), y + (k / 2) * 58, cw, 50);
            ++k;
        }
        y += ((int) bodyIds.size() + 1) / 2 * 58 + 6;
    }

    label(Loc::tr("和弦"), 15.0f);
    {
        int k = 0;
        for (auto id : chordIds)
        {
            if (auto* c = chordFontCards[(size_t) id].get())
                c->setBounds(x + (k % 2) * (cw + 10), y + (k / 2) * 58, cw, 50);
            ++k;
        }
        y += ((int) chordIds.size() + 1) / 2 * 58 + 6;
    }

    label(Loc::tr("标题"), 15.0f);
    for (int i = 0; i < AppFonts::numTitleFonts; ++i)
    {
        if (titleFontCards[(size_t) i] == nullptr) continue;
        titleFontCards[(size_t) i]->setBounds(x + (i % 2) * (cw + 10), y + (i / 2) * 58, cw, 50);
    }
    y += 3 * 58 + 10;

    // ---- 背景 ----
    label(Loc::tr("背景"), 21.0f);
    bgBox.setBounds(x, y, w, 28); y += 34;

    // 「图片」背景用的导入/替换按钮（常驻，显示当前图片名）
    bgImageBtn->setBounds(x, y, w, 54); y += 62;

    // 图片比例：拉伸 / 适应 / 填充 / 平铺
    labelRects.push_back({ Loc::tr("图片比例"), { x, y, w, 20 }, 13.5f });
    y += 22;
    bgFitBox.setBounds(x, y, w, 28); y += 38;

    labelRects.push_back({ Loc::tr("背景强度"), { x, y, w, 20 }, 13.5f });
    y += 22;
    bgIntensity.setBounds(x, y, w, 26); y += 34;
    bgMotionToggle.setBounds(x, y, w, 24); y += 40;

    // ---- 动效 ----
    label(Loc::tr("动效"), 21.0f);
    label(Loc::tr("动效强度"), 15.0f);
    animLevelBox.setBounds(x, y, w, 28); y += 34;
    label(Loc::tr("帧率"), 15.0f);
    fpsBox.setBounds(x, y, w, 28); y += 36;

    contentH = y;
}

void SettingsContent::layoutAbout(int x, int w)
{
    int y = kContentTop;

    // 大标题（displayFont 28，与旧关于窗口一致）+ 版本号，点击标题触发彩蛋
    aboutTitleRect = { x, y, w, 40 };
    y += 44;

    labelRects.push_back({ U8("By zlsslz"), { x, y, w, 22 }, 15.0f });
    y += 30;

    // GitHub 链接（accent 色 + 下划线，可点击）
    aboutLinkRect = { x, y, w, 22 };
    y += 32;

    labelRects.push_back({ Loc::tr("本项目基于 GNU General Public License v3.0 发布。"),
                           { x, y, w, 22 }, 14.0f });
    y += 26;
    labelRects.push_back({ Loc::tr("本项目构建于 JUCE 框架之上，JUCE 采用商业或 GPL v3 双许可。"),
                           { x, y, w, 40 }, 14.0f });
    y += 46;
    labelRects.push_back({ Loc::tr("界面图标来自 Lucide（ISC 许可），详见 Assets/icons/LICENSE.txt。"),
                           { x, y, w, 40 }, 13.5f });
    y += 46;
    labelRects.push_back({ Loc::tr("字体：Noto Sans SC / Noto Serif SC / Unifont / Inter / JetBrains Mono / "
                                   "Orbitron / Space Grotesk / Press Start 2P / Salt，均为免费商用许可，"
                                   "详见 Assets/fonts/LICENSE.txt。"),
                           { x, y, w, 60 }, 13.5f });
    y += 66;

    contentH = y;
}

void SettingsContent::openAboutLink()
{
    juce::URL("https://github.com/zlsslz/CircleChord").launchInDefaultBrowser();
}

void SettingsContent::mouseUp(const juce::MouseEvent& e)
{
    if (currentTab != TabAbout) return;

    if (aboutTitleRect.contains(e.getPosition()))
    {
        if (onTitleClick) onTitleClick();
        repaint();
    }
    else if (aboutLinkRect.contains(e.getPosition()))
    {
        openAboutLink();
    }
}

void SettingsContent::resized()
{
    const int x = 4;
    const int w = juce::jmax(140, getWidth() - 12);

    // 先全部隐藏，再按当前页显示
    auto hide = [](auto& arr) { for (auto& c : arr) if (c != nullptr) c->setVisible(false); };
    hide(presetCards); hide(paletteCards); hide(bodyFontCards); hide(chordFontCards);
    hide(titleFontCards); hide(styleCards); hide(swatches);
    hide(userCards); hide(userSaveBtns);
    if (themeExportBtn != nullptr) themeExportBtn->setVisible(false);
    if (themeImportBtn != nullptr) themeImportBtn->setVisible(false);
    if (bgImageBtn != nullptr)     bgImageBtn->setVisible(false);

    juce::Component* const pageWidgets[] = { &customToggle, &chordWebToggle, &keyBox, &modeBox, &circleBox,
                                             &notationBox, &langBox, &arrowColorBox, &glowBox, &detectBox, &arrowToggle,
                                             &flatsToggle, &passToggle, &sidebarToggle,
                                             &tdEnableToggle, &tdStrengthBox, &tdSpeedBox,
                                             &tdHighlightToggle, &tdThicknessToggle,
                                             &bgBox, &bgFitBox, &bgIntensity, &bgMotionToggle, &animLevelBox, &fpsBox, &hueShift,
                                             &windowSizeBox,
                                             &miniList, &progCopyBtn, &progExportBtn, &progClearBtn };
    for (auto* c : pageWidgets)
        c->setVisible(false);

    labelRects.clear();
    contentH = 420;

    switch (currentTab)
    {
        case TabDisplay:    layoutDisplay(x, w); break;
        case TabTheme:      layoutTheme(x, w); break;
        case TabAppearance: layoutAppearance(x, w); break;
        case TabAbout:      layoutAbout(x, w); break;
        default:            layoutOptions(x, w); break;
    }

    // 按当前页可见性 + 计时器
    for (int i = 0; i < (int) presetCards.size(); ++i)
        if (presetCards[(size_t) i] != nullptr && currentTab == TabTheme)
            presetCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < (int) paletteCards.size(); ++i)
        if (paletteCards[(size_t) i] != nullptr && currentTab == TabAppearance)
            paletteCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < AppFonts::numUiFonts; ++i)
        if (bodyFontCards[(size_t) i] != nullptr && currentTab == TabAppearance)
            bodyFontCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < AppFonts::numUiFonts; ++i)
        if (chordFontCards[(size_t) i] != nullptr && currentTab == TabAppearance)
            chordFontCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < AppFonts::numTitleFonts; ++i)
        if (titleFontCards[(size_t) i] != nullptr && currentTab == TabAppearance)
            titleFontCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < 2; ++i)
        if (styleCards[(size_t) i] != nullptr && currentTab == TabDisplay)
            styleCards[(size_t) i]->setVisible(true);
    for (int i = 0; i < Theme::numColours; ++i)
        if (swatches[(size_t) i] != nullptr && currentTab == TabAppearance)
            swatches[(size_t) i]->setVisible(true);

    switch (currentTab)
    {
        case TabOptions:
            langBox.setVisible(true); windowSizeBox.setVisible(true); detectBox.setVisible(true);
            flatsToggle.setVisible(true); passToggle.setVisible(true);
            sidebarToggle.setVisible(true); miniList.setVisible(true);
            progCopyBtn.setVisible(true); progExportBtn.setVisible(true); progClearBtn.setVisible(true);
            break;
        case TabDisplay:
            keyBox.setVisible(true); modeBox.setVisible(true);
            circleBox.setVisible(true); notationBox.setVisible(true);
            glowBox.setVisible(true);
            chordWebToggle.setVisible(true); arrowToggle.setVisible(true); arrowColorBox.setVisible(true);
            tdEnableToggle.setVisible(true); tdStrengthBox.setVisible(true);
            tdSpeedBox.setVisible(true);
            tdHighlightToggle.setVisible(true); tdThicknessToggle.setVisible(true);
            break;
        case TabTheme:
            for (int i = 0; i < CircleChordProcessor::numUserThemes; ++i)
            {
                userCards[(size_t) i]->setVisible(true);
                userSaveBtns[(size_t) i]->setVisible(true);
            }
            themeExportBtn->setVisible(true);
            themeImportBtn->setVisible(true);
            break;
        case TabAppearance:
            customToggle.setVisible(true);
            bgBox.setVisible(true); bgFitBox.setVisible(true); bgIntensity.setVisible(true);
            bgMotionToggle.setVisible(true); animLevelBox.setVisible(true);
            fpsBox.setVisible(true); hueShift.setVisible(true);
            if (bgImageBtn != nullptr) bgImageBtn->setVisible(true);
            break;
        default: break;
    }

    if (getHeight() != contentH)
        setSize(getWidth(), contentH);
}

void SettingsContent::paint(juce::Graphics& g)
{
    if (theme == nullptr) return;

    // 用标题字体写的页面副标题（与主文字同色）
    g.setColour(theme->text);
    {
        const auto headline = tabSubtitle(currentTab);
        const bool cjk = headline.containsAnyOf("选项显示主题自定义外观关于");
        if (cjk && AppFonts::titleId() != AppFonts::SerifSC)
            g.setFont(AppFonts::font(24.0f, true));       // 标题字体没有汉字时退回正文字体
        else
            g.setFont(AppFonts::displayFont(cjk ? 24.0f : 26.0f));
        g.drawText(headline, 4, 2, getWidth() - 12, 32, juce::Justification::left, false);
    }

    g.setColour(theme->ringOutline.withAlpha(0.22f));
    g.drawLine(4.0f, (float) kContentTop - 8.0f,
               (float) getWidth() - 8.0f, (float) kContentTop - 8.0f, 1.0f);

    for (auto& l : labelRects)
    {
        g.setColour(l.dim ? theme->textDim : theme->text);
        g.setFont(AppFonts::font(l.size, false));
        g.drawFittedText(l.text, l.rect, juce::Justification::topLeft, 3);
    }

    if (currentTab == TabAbout)
    {
        // 大标题：与旧关于窗口一致的字号，点击可触发标题彩蛋
        juce::String title = "CircleChord";
        if (titleEgg)
        {
            const int key = proc.getKey();
            const juce::String rn = key >= 0 ? ThemeManager::noteName(key, proc.getUseFlats()) : "?";
            title = rn + "ircle" + rn + "hord";
        }

        auto tf = AppFonts::displayFont(28.0f);
        g.setColour(theme->text);
        g.setFont(tf);
        g.drawText(title, aboutTitleRect, juce::Justification::centredLeft, false);

        const float tw = tf.getStringWidthFloat(title);
        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(14.5f));
        g.drawText(juce::String(JucePlugin_VersionString),
                   aboutTitleRect.getX() + (int) tw + 10, aboutTitleRect.getY() + 10, 120, 22,
                   juce::Justification::left, false);

        // GitHub 链接
        const juce::String linkText = Loc::tr("GitHub 链接：") + "https://github.com/zlsslz/CircleChord";
        auto lf = AppFonts::font(14.0f);
        g.setColour(theme->accent);
        g.setFont(lf);
        g.drawText(linkText, aboutLinkRect, juce::Justification::centredLeft, false);

        const float lw = juce::jmin(lf.getStringWidthFloat(linkText), (float) aboutLinkRect.getWidth());
        const float ly = (float) aboutLinkRect.getBottom() - 5.0f;
        g.setColour(theme->accent.withAlpha(0.55f));
        g.drawLine((float) aboutLinkRect.getX(), ly, (float) aboutLinkRect.getX() + lw, ly, 1.0f);
    }
}
// ---------------- SettingsOverlay ----------------
static constexpr int kTabRailW = 104;   // 左侧固定标签栏宽度

SettingsOverlay::SettingsOverlay(CircleChordProcessor& p, const Theme*& t,
                                 std::function<void()> themeChangedCb,
                                 std::function<void()> titleClickedCb,
                                 std::function<void()> languageChangedCb,
                                 std::function<void()> closeCb,
                                 ConfirmRequest confirm,
                                 bool& egg)
    : proc(p), theme(t), onThemeChanged(std::move(themeChangedCb)),
      onTitleClicked(std::move(titleClickedCb)),
      onLanguageChanged(std::move(languageChangedCb)),
      onRequestClose(std::move(closeCb)),
      confirmRequest(std::move(confirm)),
      content(p, t,
              [this] { if (onThemeChanged) onThemeChanged(); },
              [this] { if (onTitleClicked) onTitleClicked(); },
              [this] { if (onLanguageChanged) onLanguageChanged(); },
              confirmRequest, egg)
{
    viewport.setViewedComponent(&content, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    closeX.onClick = [this] { if (onRequestClose) onRequestClose(); };
    addAndMakeVisible(closeX);

    // 固定左栏标签（不随内容滚动）
    for (int i = 0; i < SettingsContent::numTabs; ++i)
    {
        auto& b = tabButtons[(size_t) i];
        b.setLookAndFeel(&laf);
        b.setClickingTogglesState(true);
        b.setRadioGroupId(9001);
        b.onClick = [this, i]
        {
            content.setTab(i);
            refresh();
        };
        addAndMakeVisible(b);
    }

    rebuildTexts();
    refresh();
}

void SettingsOverlay::rebuildTexts()
{
    const juce::String names[SettingsContent::numTabs] = { Loc::tr("选项"), Loc::tr("显示"),
                                                           Loc::tr("主题"), Loc::tr("自定义外观"),
                                                           Loc::tr("关于") };
    for (int i = 0; i < SettingsContent::numTabs; ++i)
        tabButtons[(size_t) i].setButtonText(names[i]);

    content.rebuildTexts();
}

void SettingsOverlay::refresh()
{
    content.refresh();
    content.setSize(viewport.getMaximumVisibleWidth(), content.getContentHeight());

    if (theme != nullptr)
    {
        viewport.setColour(juce::ScrollBar::thumbColourId, theme->ringOutline.withAlpha(0.75f));
        viewport.setColour(juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
        closeX.setXColour(theme->text);

        const int cur = content.getCurrentTab();
        for (int i = 0; i < SettingsContent::numTabs; ++i)
        {
            auto& b = tabButtons[(size_t) i];
            b.setToggleState(i == cur, juce::dontSendNotification);
            b.setColour(juce::TextButton::buttonColourId,
                        i == cur ? theme->buttonOn : theme->button);
            b.setColour(juce::TextButton::textColourOffId,
                        i == cur ? juce::Colours::white : theme->text);
            b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        }
    }
    repaint();
}

juce::Rectangle<int> SettingsOverlay::getCardBounds()
{
    // 编辑器折叠为 498 宽时卡片同步收窄，避免左右被裁掉
    const int cardH = 516;
    const int cardW = juce::jlimit(420, 560, getWidth() - 32);
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

void SettingsOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.55f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    // 半透明主题（如 Aurora）下先铺一层近乎实心的底，避免背后主界面文字透进设置卡片
    g.setColour(theme->background.withAlpha(0.88f));
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    const int x = card.getX(), y = card.getY(), w = card.getWidth();

    // 标题（英文用 Salt 大写字形，中文用能显示汉字的字体）+ 下方小字（随语言切换）
    g.setColour(theme->text);
    if (Loc::get() == Loc::English)
    {
        g.setFont(AppFonts::displayFont(28.0f));
        g.drawText(Loc::tr("设置"), x + 20, y + 14, w - 70, 34, juce::Justification::left);
    }
    else
    {
        // 中文：标题用正文字体（标题字体可能没有汉字），下方小字保留英文品牌名
        g.setFont(AppFonts::font(24.0f, true));
        g.drawText(Loc::tr("设置"), x + 20, y + 16, w - 70, 34, juce::Justification::left);
        g.setFont(AppFonts::font(14.0f));
        g.drawText("Settings", x + 21, y + 50, w - 40, 18, juce::Justification::left);
    }

    // 标题与内容之间的细线
    g.setColour(theme->ringOutline.withAlpha(0.35f));
    g.drawLine((float) x + 20, (float) y + 70, (float) x + w - 20, (float) y + 70, 1.0f);

    // 左栏与内容区的分隔线
    g.setColour(theme->ringOutline.withAlpha(0.3f));
    g.drawLine((float) x + 20 + kTabRailW, (float) y + 82,
               (float) x + 20 + kTabRailW, (float) y + card.getHeight() - 16, 1.0f);
}

void SettingsOverlay::resized()
{
    auto card = getCardBounds();

    closeX.setBounds(card.getRight() - 46, card.getY() + 14, 30, 30);

    // 左侧固定标签栏
    for (int i = 0; i < SettingsContent::numTabs; ++i)
        tabButtons[(size_t) i].setBounds(card.getX() + 18, card.getY() + 82 + i * 68,
                                         kTabRailW - 14, 60);

    // 右侧可滚动内容
    const int vx = card.getX() + 18 + kTabRailW;
    viewport.setBounds(vx, card.getY() + 80,
                       card.getRight() - 16 - vx, card.getHeight() - 96);

    const int h = content.getContentHeight();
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
    g.setFont(AppFonts::displayFont(28.0f));
    g.drawText("3D", x + 20, y + 14, w - 70, 34, juce::Justification::left);
    g.setColour(theme->text);
    g.setFont(AppFonts::font(14.0f));
    g.drawText(Loc::tr("3D 倾斜效果"), x + 21, y + 50, w - 40, 18, juce::Justification::left);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f));
    g.drawText(Loc::tr("倾斜强度"), x + 20, y + 110, w - 40, 20, juce::Justification::left);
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

// ---------------- OnboardingOverlay ----------------

// 全局「已完成初始化」标记文件：%APPDATA%\CircleChord\onboarded.flag
// 删掉该文件（并重开新工程）即可重新看到初始化向导。
static juce::File onboardingFlagFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
               .getChildFile("CircleChord").getChildFile("onboarded.flag");
}

OnboardingOverlay::OnboardingOverlay(CircleChordProcessor& p, const Theme*& t,
                                     std::function<void()> changedCb,
                                     std::function<void()> finishedCb)
    : proc(p), theme(t), onChanged(std::move(changedCb)), onFinished(std::move(finishedCb))
{
    // step 1：语言卡片（每张卡片用自己的语言写自己的名字）
    for (int i = 0; i < 2; ++i)
    {
        auto c = std::make_unique<CardButton>(i == 0 ? juce::String("Chinese") : juce::String("English"), "");
        c->onClick = [this, i]
        {
            proc.setLanguage(i);
            if (onChanged) onChanged();
            rebuildTexts();
        };
        addAndMakeVisible(*c);
        langCards[(size_t) i] = std::move(c);
    }

    // step 2：主题（与「主题」页相同的 8 个预设，点一下立即生效、可实时预览）
    const auto& presets = ThemeManager::presets();
    const auto& palettes = ThemeManager::themes();
    for (int i = 0; i < (int) presetCards.size() && i < (int) presets.size(); ++i)
    {
        auto card = std::make_unique<CardButton>(presets[(size_t) i].name, "");
        const auto& pal = palettes[(size_t) presets[(size_t) i].palette];
        juce::Array<juce::Colour> dots;
        dots.add(pal.background); dots.add(pal.panel); dots.add(pal.noteActive);
        dots.add(pal.rootActive); dots.add(pal.accent);
        card->setDots(dots);
        card->onClick = [this, i]
        {
            proc.applyAppearancePreset(i);
            if (onChanged) onChanged();
            rebuildTexts();
        };
        addAndMakeVisible(*card);
        presetCards[(size_t) i] = std::move(card);
    }

    nextButton.setLookAndFeel(&laf);
    nextButton.onClick = [this]
    {
        if (step == 0) setStep(1);
        else if (onFinished) onFinished();
    };
    addAndMakeVisible(nextButton);

    backButton.setLookAndFeel(&laf);
    backButton.onClick = [this] { setStep(0); };
    addAndMakeVisible(backButton);

    skipButton.setLookAndFeel(&laf);
    skipButton.onClick = [this] { if (onFinished) onFinished(); };
    addAndMakeVisible(skipButton);

    rebuildTexts();
    refresh();
}

OnboardingOverlay::~OnboardingOverlay()
{
    nextButton.setLookAndFeel(nullptr);
    backButton.setLookAndFeel(nullptr);
    skipButton.setLookAndFeel(nullptr);
}

juce::Rectangle<int> OnboardingOverlay::getCardBounds()
{
    const int cardW = juce::jlimit(420, 560, getWidth() - 48);
    const int cardH = 506;
    return { (getWidth() - cardW) / 2, (getHeight() - cardH) / 2, cardW, cardH };
}

void OnboardingOverlay::setStep(int s)
{
    step = juce::jlimit(0, 1, s);
    rebuildTexts();
    resized();
    repaint();
}

void OnboardingOverlay::rebuildTexts()
{
    // 语言卡片
    if (auto* c = langCards[0].get())
    {
        c->setDetails("Chinese", Loc::tr("简体中文界面"));
        c->setSelected(proc.getLanguage() == 0);
    }
    if (auto* c = langCards[1].get())
    {
        c->setDetails("English", Loc::tr("英文界面"));
        c->setSelected(proc.getLanguage() == 1);
    }

    // 主题卡片
    const auto& presets = ThemeManager::presets();
    const auto& palettes = ThemeManager::themes();
    for (int i = 0; i < (int) presetCards.size() && i < (int) presets.size(); ++i)
    {
        if (presetCards[(size_t) i] == nullptr) continue;
        const auto& p = presets[(size_t) i];
        const juce::String style = p.circleStyle == 1 ? Loc::tr("点阵") : Loc::tr("环带");
        presetCards[(size_t) i]->setDetails(p.name, palettes[(size_t) p.palette].name + " · " + style);
        presetCards[(size_t) i]->setSelected(proc.getAppearancePreset() == i);
    }

    nextButton.setButtonText(step == 0 ? Loc::tr("下一步") : Loc::tr("完成"));
    backButton.setButtonText(Loc::tr("上一步"));
    skipButton.setButtonText(Loc::tr("跳过"));
}

void OnboardingOverlay::refresh()
{
    if (theme != nullptr)
    {
        for (auto& c : langCards)   if (c != nullptr) c->applyTheme(theme);
        for (auto& c : presetCards) if (c != nullptr) c->applyTheme(theme);

        auto styleBtn = [this](juce::TextButton& b, bool primary)
        {
            b.setColour(juce::TextButton::buttonColourId, primary ? theme->buttonOn : theme->button);
            b.setColour(juce::TextButton::buttonOnColourId, theme->buttonOn);
            b.setColour(juce::TextButton::textColourOffId, primary ? juce::Colours::white : theme->text);
            b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        };
        styleBtn(nextButton, true);
        styleBtn(backButton, false);
        styleBtn(skipButton, false);
    }

    rebuildTexts();
    repaint();
}

void OnboardingOverlay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black.withAlpha(0.62f));
    if (theme == nullptr) return;

    auto card = getCardBounds();
    g.setColour(theme->panel);
    g.fillRoundedRectangle(card.toFloat(), 12.0f);
    g.setColour(theme->ringOutline.withAlpha(0.6f));
    g.drawRoundedRectangle(card.toFloat(), 12.0f, 1.0f);

    const int x = card.getX(), y = card.getY(), w = card.getWidth();

    // 标题 + 步骤计数
    g.setColour(theme->text);
    g.setFont(AppFonts::font(21.0f, true));
    g.drawText(Loc::tr("欢迎使用 CircleChord"), x + 24, y + 16, w - 130, 30,
               juce::Justification::left, false);

    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(13.0f));
    g.drawText(Loc::tr("初始化") + "  " + juce::String(step + 1) + " / 2",
               x + w - 124, y + 22, 100, 20, juce::Justification::right, false);

    // 分隔线
    g.setColour(theme->ringOutline.withAlpha(0.35f));
    g.drawLine((float) x + 24, (float) y + 56, (float) x + w - 24, (float) y + 56, 1.0f);

    // 步骤小标题
    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(step == 0 ? Loc::tr("选择界面语言") : Loc::tr("选择主题"),
               x + 24, y + 68, w - 48, 22, juce::Justification::left, false);

    // 底部提示
    g.setColour(theme->textDim);
    g.setFont(AppFonts::font(12.5f));
    g.drawText(Loc::tr("之后可在「设置」中随时更改"),
               x + 24, card.getBottom() - 26, w - 48, 18, juce::Justification::left, false);
}

void OnboardingOverlay::resized()
{
    auto card = getCardBounds();
    const int x = card.getX() + 24;
    const int w = card.getWidth() - 48;
    const int y = card.getY();

    const int btnH = 34, bw = 96, gap = 10;
    const int btnY = card.getBottom() - 62;

    skipButton.setBounds(x, btnY + 10, 68, 22);
    nextButton.setBounds(x + w - bw, btnY, bw, btnH);
    backButton.setBounds(x + w - bw - gap - bw, btnY, bw, btnH);
    backButton.setVisible(step == 1);

    const bool langStep = (step == 0);

    // step 1：两张语言卡片
    {
        const int cw = (w - 14) / 2;
        for (int i = 0; i < 2; ++i)
        {
            if (auto* c = langCards[(size_t) i].get())
            {
                c->setVisible(langStep);
                c->setBounds(x + i * (cw + 14), y + 136, cw, 96);
            }
        }
    }

    // step 2：主题卡片 2 列 × 4 行
    {
        const int cw = (w - 12) / 2;
        for (int i = 0; i < (int) presetCards.size(); ++i)
        {
            if (auto* c = presetCards[(size_t) i].get())
            {
                c->setVisible(! langStep);
                c->setBounds(x + (i % 2) * (cw + 12), y + 104 + (i / 2) * 82, cw, 74);
            }
        }
    }
}

// ---------------- Editor ----------------
CircleChordEditor::CircleChordEditor(CircleChordProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      historyPanel(p, theme, useFlats,
                   [this](std::function<void()> action) { showConfirm(std::move(action)); })
{
    setSize(720, 540);

    addAndMakeVisible(canvas);
    canvas.setInterceptsMouseClicks(false, true);

    canvas.addAndMakeVisible(circle);
    canvas.addAndMakeVisible(historyPanel);

    gearButton.onClick = [this] { openSettings(); };
    canvas.addAndMakeVisible(gearButton);

    // 标题层最后加：压在圈组件（含节点波纹）之上，波纹从标题下方穿过
    titleLayer.setInterceptsMouseClicks(false, false);
    titleLayer.onPaint = [this](juce::Graphics& g) { paintTitle(g); };
    canvas.addAndMakeVisible(titleLayer);

    applyEditorScale();
    applyTheme();
    startTimerHz(30);

    // 0.7.4 首次运行：弹出「初始化」向导（step1 语言 → step2 主题）。
    // 全局标记文件存在时视为老用户，直接跳过。
    if (! processor.getOnboarded())
    {
        if (onboardingFlagFile().existsAsFile())
            processor.setOnboarded(true);
        else
            openOnboarding();
    }
}

CircleChordEditor::~CircleChordEditor()
{
    stopTimer();
    closeAbout();
    closeTd();
    closeSettings();
    closeOnboarding();
}

void CircleChordEditor::openSettings()
{
    if (settingsOverlay != nullptr) return;
    settingsOverlay = std::make_unique<SettingsOverlay>(
        processor, theme,
        [this] { applyTheme(); },
        [this] { titleEgg = ! titleEgg; if (settingsOverlay != nullptr) settingsOverlay->refresh(); repaint(); },
        [this] { applyLanguage(); },
        [this] { closeSettings(); },
        [this](std::function<void()> action) { showConfirm(std::move(action)); },
        titleEgg);
    settingsOverlay->setBounds(canvas.getLocalBounds());
    canvas.addAndMakeVisible(settingsOverlay.get());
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
    aboutOverlay->setBounds(canvas.getLocalBounds());
    canvas.addAndMakeVisible(aboutOverlay.get());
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
    tdOverlay->setBounds(canvas.getLocalBounds());
    canvas.addAndMakeVisible(tdOverlay.get());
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

void CircleChordEditor::openOnboarding()
{
    if (onboardingOverlay != nullptr || theme == nullptr) return;

    onboardingOverlay = std::make_unique<OnboardingOverlay>(
        processor, theme,
        [this] { applyTheme(); },
        [this]
        {
            processor.setOnboarded(true);
            auto f = onboardingFlagFile();
            f.getParentDirectory().createDirectory();
            f.replaceWithText("1");
            closeOnboarding();
        });
    onboardingOverlay->setBounds(canvas.getLocalBounds());
    canvas.addAndMakeVisible(onboardingOverlay.get());
    onboardingOverlay->toFront(false);
    onboardingOverlay->refresh();
}

void CircleChordEditor::closeOnboarding()
{
    if (onboardingOverlay != nullptr)
    {
        canvas.removeChildComponent(onboardingOverlay.get());
        onboardingOverlay.reset();
    }
}

void CircleChordEditor::applyTheme()
{
    int idx = processor.getThemeIndex();

    // 字体 + 调色板/自定义颜色 → 本次生效的主题实例
    // 中文界面下纯拉丁字体不能做正文：自动回退到 Noto Sans SC（和弦字体保持用户选择）
    if (! AppFonts::uiAllowed(processor.getUiFont()))
        processor.setUiFont(AppFonts::NotoSans);

    AppFonts::setFonts(processor.getUiFont(), processor.getChordFont(), processor.getTitleFont());

    std::array<juce::Colour, Theme::numColours> overrides {};
    for (int i = 0; i < Theme::numColours; ++i)
        overrides[(size_t) i] = processor.getCustomColour(i);

    // 主题 = 调色板/自定义色 → 再整体旋转色相（滑杆）
    const Theme next = ThemeManager::withHueShift(
        ThemeManager::resolved(idx, processor.getCustomColours(), overrides),
        (float) processor.getHueShift());

    // 「图片」背景：路径变化时重新解码（空路径 = 内置默认图）
    if (processor.getBgImagePath() != bgImagePathLoaded || ! bgImage.isValid())
    {
        bgImagePathLoaded = processor.getBgImagePath();
        bgImage = juce::Image();

        if (bgImagePathLoaded.isNotEmpty())
        {
            juce::File f(bgImagePathLoaded);
            if (f.existsAsFile())
                bgImage = juce::ImageFileFormat::loadFrom(f);
        }

        if (! bgImage.isValid())
            bgImage = juce::ImageFileFormat::loadFrom(BinaryData::bg_default_png,
                                                      BinaryData::bg_default_pngSize);

        bgPainter.setImage(bgImage);
    }

    // 颜色补间：动效开启且已有前一份主题时，250ms 缓动过渡到新配色
    if (theme != nullptr && processor.getAnimLevel() > 0)
    {
        tweenFrom = liveTheme;          // liveTheme 仍是上一份（或上一帧插值结果）
        tweenTarget = next;
        themeTweenStartMs = juce::Time::getMillisecondCounterHiRes();
        themeTweening = true;
    }
    else
    {
        themeTweening = false;
    }

    liveTheme = next;
    theme = &liveTheme;

    if (clockStartMs <= 0.0)
        clockStartMs = juce::Time::getMillisecondCounterHiRes();

    // 动效帧率：30 / 60
    startTimerHz(processor.getAnimFps() == 1 ? 60 : 30);

    useFlats = processor.getUseFlats();

    Loc::set(processor.getLanguage());   // 语言全局状态（文案在 paint 中读取）

    // 折叠侧边栏时窗口收窄到仅容纳圈（圈位置/尺寸不变，避免跳动）
    bool collapsed = processor.getSidebarCollapsed();
    {
        const float s = (float) juce::jlimit(60, 130, processor.getEditorScale()) / 100.0f;
        setSize(juce::roundToInt((collapsed ? 498 : 720) * s), juce::roundToInt(540 * s));
    }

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
    circle.setTdSpeed(processor.get3dSpeed());
    circle.setArrow(processor.getArrowEnabled(), processor.getArrowColorMode());
    circle.setAppearance(processor.getCircleStyle(), processor.getChordWeb());
    circle.setGlowStyle(processor.getGlowStyle());
    circle.setAnim(processor.getAnimLevel());

    gearButton.setIconSize(20.0f);
    gearButton.setIconColour(theme->text);
    historyPanel.refresh();

    if (settingsOverlay != nullptr)
        settingsOverlay->refresh();
    if (tdOverlay != nullptr)
        tdOverlay->refresh();
    if (confirmOverlay != nullptr)
        confirmOverlay->refresh();
    if (onboardingOverlay != nullptr)
        onboardingOverlay->refresh();

    repaint();
}

// 语言切换：更新全局语言、重设所有打开中的弹窗文案并整体重绘
void CircleChordEditor::applyLanguage()
{
    Loc::set(processor.getLanguage());

    // 字体列表随语言变化：纯拉丁字体在中文下不可作正文，自动回退
    if (! AppFonts::uiAllowed(processor.getUiFont()))
        processor.setUiFont(AppFonts::NotoSans);

    AppFonts::setFonts(processor.getUiFont(), processor.getChordFont(), processor.getTitleFont());

    if (settingsOverlay != nullptr)
        settingsOverlay->rebuildTexts();
    if (tdOverlay != nullptr)
        tdOverlay->rebuildTexts();
    if (aboutOverlay != nullptr)
        aboutOverlay->rebuildTexts();
    if (onboardingOverlay != nullptr)
        onboardingOverlay->rebuildTexts();

    circle.setArrow(processor.getArrowEnabled(), processor.getArrowColorMode());
    historyPanel.refresh();
    circle.repaint();
    historyPanel.repaint();
    repaint();
}

// 主题颜色补间（250ms）
void CircleChordEditor::updateThemeTween()
{
    if (! themeTweening) return;

    const double span = 250.0;
    const float p = (float) juce::jlimit(0.0, 1.0,
                      (juce::Time::getMillisecondCounterHiRes() - themeTweenStartMs) / span);

    liveTheme = lerpTheme(tweenFrom, tweenTarget, p);
    circle.setTheme(liveTheme);

    if (p >= 1.0f)
    {
        themeTweening = false;
        liveTheme = tweenTarget;
        circle.setTheme(liveTheme);
        if (settingsOverlay != nullptr)
            settingsOverlay->refresh();
    }
}

void CircleChordEditor::timerCallback()
{
    Loc::set(processor.getLanguage());

    applyEditorScale();
    updateThemeTween();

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

void CircleChordEditor::paintTitle(juce::Graphics& g)
{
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
}

void CircleChordEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme != nullptr ? theme->background : juce::Colours::black);
    if (theme == nullptr) return;

    // 之后统一按 720×540 逻辑坐标绘制，再整体缩放到窗口
    const int logicalW = processor.getSidebarCollapsed() ? 498 : 720;
    g.addTransform(juce::AffineTransform::scale((float) getWidth() / (float) logicalW));

    // 背景层（纯色 / 网格 / 渐变 / 极光 / 纸纹），由主题色推导
    {
        const double tsec = (juce::Time::getMillisecondCounterHiRes() - clockStartMs) / 1000.0;
        bgPainter.paint(g, juce::Rectangle<int>(0, 0, logicalW, 540), *theme,
                        processor.getBgStyle(),
                        processor.getBgIntensity() / 100.0f,
                        tsec,
                        processor.getBgMotion() && processor.getAnimLevel() > 0,
                        processor.getBgImageFit());
    }

    if (processor.getSidebarCollapsed()) return;   // 折叠模式：不绘制右侧当前音符面板


    // 右侧"当前音符"面板（贴底）
    auto notes = processor.getActiveNotesSnapshot();
    const int px = 514, pw = 176;
    const int sbY = 344;                       // 当前音符卡片：贴在圈底部
    juce::Rectangle<float> sb(498.0f, (float) sbY, 208.0f, 178.0f);
    g.setColour(theme->subPanel);           // 与「和弦进行」面板同色
    g.fillRoundedRectangle(sb, 10.0f);

    g.setColour(theme->text);
    g.setFont(AppFonts::font(15.0f, true));
    g.drawText(Loc::tr("当前音符"), px, sbY + 12, pw, 22, juce::Justification::left);

    if (notes.empty())
    {
        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(13.0f));
        g.drawText(Loc::tr("暂无发声音符"), px, sbY + 48, pw, 24, juce::Justification::left);
    }
    else
    {
        juce::StringArray names;
        for (int n : notes)
            names.add(ThemeManager::noteNameWithOctave(n, useFlats));
        g.setColour(theme->text);
        g.setFont(AppFonts::font(14.0f));
        g.drawText(names.joinIntoString("  "), px, sbY + 46, pw, 26, juce::Justification::left);

        g.setColour(theme->textDim);
        g.setFont(AppFonts::font(12.0f));
        g.drawText(Loc::tr("活动: ") + juce::String(notes.size())
                   + "   " + Loc::tr("音高: ") + juce::String(processor.getChordSnapshot().tonePcs.size()),
                   px, sbY + 78, pw, 22, juce::Justification::left);

        auto snap = processor.getChordSnapshot();
        if (snap.valid)
        {
            juce::String cn = ThemeManager::chordName(snap.rootPc, snap.templateIndex,
                                                      snap.bassPc, snap.isInversion, useFlats,
                                                      processor.getKey(), processor.getChordNotation());
            g.setColour(theme->accent);
            g.setFont(AppFonts::font(15.0f, true));
            g.drawText(cn, px, sbY + 118, pw, 26, juce::Justification::left);
        }
    }
}

void CircleChordEditor::resized()
{
    bool collapsed = processor.getSidebarCollapsed();

    // 画布固定逻辑尺寸 720×540（折叠侧边栏 498×540），整体按窗口缩放系数放大
    const int logicalW = collapsed ? 498 : 720;
    const float k = (float) getWidth() / (float) logicalW;

    canvas.setBounds(0, 0, logicalW, 540);
    canvas.setTransform(juce::AffineTransform::scale(k));

    // 圈组件 660 见方、四边扩出画布（盘心仍在 249,287）：五度圈本体 R=219 与旧版一致，
    // 扩出的部分只作为节点波纹的扩散余量；越出画布的部分在绘制时按可见区淡出。
    circle.setBounds(-81, -43, 660, 660);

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

    titleLayer.setBounds(0, 0, logicalW, 540);

    if (settingsOverlay != nullptr)
        settingsOverlay->setBounds(canvas.getLocalBounds());
    if (aboutOverlay != nullptr)
        aboutOverlay->setBounds(canvas.getLocalBounds());
    if (confirmOverlay != nullptr)
        confirmOverlay->setBounds(canvas.getLocalBounds());
    if (onboardingOverlay != nullptr)
        onboardingOverlay->setBounds(canvas.getLocalBounds());
}

void CircleChordEditor::applyEditorScale()
{
    const int pct = juce::jlimit(60, 130, processor.getEditorScale());
    if (pct == appliedScale) return;
    appliedScale = pct;

    const int logicalW = processor.getSidebarCollapsed() ? 498 : 720;
    const float s = (float) pct / 100.0f;
    setSize(juce::roundToInt(logicalW * s), juce::roundToInt(540 * s));
    resized();
    repaint();
}






