#include "CircleOfFifths.h"
#include "AppFonts.h"

namespace
{
    inline float ccSrgbToLinear(float c)
    {
        return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    }

    // 相对亮度（WCAG）：用于判断字色在某个底色上是否够醒目
    inline float ccLuminance(const juce::Colour& c)
    {
        return 0.2126f * ccSrgbToLinear(c.getFloatRed())
             + 0.7152f * ccSrgbToLinear(c.getFloatGreen())
             + 0.0722f * ccSrgbToLinear(c.getFloatBlue());
    }

    // 把半透明色叠在不透明底色上，得到"眼睛最终看到的"颜色
    inline juce::Colour ccBlendOver(const juce::Colour& base, const juce::Colour& top)
    {
        const float a = juce::jlimit(0.0f, 1.0f, top.getFloatAlpha());
        return juce::Colour::fromFloatRGBA(base.getFloatRed()   * (1.0f - a) + top.getFloatRed()   * a,
                                           base.getFloatGreen() * (1.0f - a) + top.getFloatGreen() * a,
                                           base.getFloatBlue()  * (1.0f - a) + top.getFloatBlue()  * a,
                                           1.0f);
    }

    // 字色：白字优先；白字对比度不足 3:1 才改近黑字
    inline juce::Colour ccTextOnFill(const juce::Colour& fill)
    {
        const float l = ccLuminance(fill);
        const float whiteContrast = 1.05f / (l + 0.05f);
        return whiteContrast >= 3.0f ? juce::Colours::white.withAlpha(0.96f)
                                     : juce::Colour(0xff14181f).withAlpha(0.93f);
    }

    // 与该字色相反的颜色，用作 1px 描边
    inline juce::Colour ccOutlineOf(const juce::Colour& text)
    {
        return ccLuminance(text) > 0.5f ? juce::Colour(0xff000000).withAlpha(0.55f)
                                        : juce::Colours::white.withAlpha(0.45f);
    }
}

CircleOfFifths::CircleOfFifths()
{
    setOpaque(false);
    noteOnMs.fill(-1.0e9);
}

void CircleOfFifths::setCurrentChord(const DetectedChord& c)
{
    // 和弦/音集变化时触发脉冲与节点 ripple
    const double now = juce::Time::getMillisecondCounterHiRes();
    int mask = 0;
    if (c.valid)
    {
        mask |= 1 << juce::jlimit(0, 11, c.rootPc);
        for (int pc : c.tonePcs)
            mask |= 1 << juce::jlimit(0, 11, pc);
    }

    if (mask != animToneMask)
    {
        chordPulseMs = now;
        for (int pc = 0; pc < 12; ++pc)
            if ((mask & (1 << pc)) != 0 && (animToneMask & (1 << pc)) == 0)
                noteOnMs[(size_t) pc] = now;
        animToneMask = mask;
    }

    current = c;
    repaint();
}
void CircleOfFifths::setHistory(const ChordHistory& h) { history = &h; }
void CircleOfFifths::setTheme(const Theme& t) { theme = &t; repaint(); }
void CircleOfFifths::setUseFlats(bool f) { useFlats = f; repaint(); }
void CircleOfFifths::setKey(int pc) { keyPc = pc; repaint(); }
void CircleOfFifths::setNotation(int n)
{
    if (notation != n) { notation = n; repaint(); }
}
void CircleOfFifths::setCircleMode(int m)
{
    if (circleMode != m) { circleMode = m; repaint(); }
}
void CircleOfFifths::setPlayMode(int m)
{
    if (playMode != m) { playMode = m; repaint(); }
}
void CircleOfFifths::setMelodyTransition(int prevPc, int currPc, double timeMs)
{
    melPrevPc = prevPc;
    melCurrPc = currPc;
    melTimeMs = timeMs;
    repaint();
}
void CircleOfFifths::set3d(bool enabled, int strength, bool highlight, bool thickness)
{
    tdEnabled = enabled;
    tdStrength = strength;
    tdHighlight = highlight;
    tdThickness = thickness;
    repaint();
}

void CircleOfFifths::setArrow(bool enabled, int colorMode)
{
    if (arrowEnabled != enabled || arrowColorMode != colorMode)
    {
        arrowEnabled = enabled;
        arrowColorMode = colorMode;
        repaint();
    }
}

void CircleOfFifths::setAppearance(int style, bool web)
{
    if (circleStyle != style || chordWeb != web)
    {
        circleStyle = style;
        chordWeb = web;
        repaint();
    }
}

void CircleOfFifths::setAnim(int level)
{
    level = juce::jlimit(0, 3, level);
    if (animLevel != level)
    {
        animLevel = level;
        repaint();
    }
}

void CircleOfFifths::setGlowStyle(int style)
{
    style = juce::jlimit(0, 2, style);
    if (glowStyle != style)
    {
        glowStyle = style;
        repaint();
    }
}

// 和弦切换脉冲：以 240ms 衰减，强度随档位变化
float CircleOfFifths::animPulse() const
{
    if (animLevel <= 0) return 0.0f;

    const double age = juce::Time::getMillisecondCounterHiRes() - chordPulseMs;
    if (age < 0.0 || age > 240.0) return 0.0f;

    const float amp = animLevel == 1 ? 0.06f : animLevel == 3 ? 0.20f : 0.12f;
    const float t = (float) (age / 240.0);
    return amp * (1.0f - t) * (1.0f - t);
}

// 发光呼吸：2.4s 一个周期
float CircleOfFifths::animBreath() const
{
    if (animLevel <= 0) return 1.0f;

    const double now = juce::Time::getMillisecondCounterHiRes();
    const float amp = animLevel == 1 ? 0.05f : animLevel == 3 ? 0.16f : 0.09f;
    return 1.0f + amp * std::sin((float) (now / 2400.0 * juce::MathConstants<double>::twoPi));
}

// 按真实时间推进 phi / beta 平滑：与定时器频率（30/60Hz）无关，
// 速度由 tdSpeed 决定（0=慢 1=标准 2=快）。
void CircleOfFifths::updateAnimation()
{
    static const float betaDeg[3] = { 7.0f, 14.0f, 20.0f };
    float gearBeta = juce::degreesToRadians(betaDeg[juce::jlimit(0, 2, tdStrength)]);

    const double now = juce::Time::getMillisecondCounterHiRes();
    float dt = (lastAnimMs > 0.0) ? (float) ((now - lastAnimMs) / 1000.0) : (1.0f / 30.0f);
    lastAnimMs = now;
    dt = juce::jlimit(0.002f, 0.10f, dt);         // 卡帧时不让动画跳跃

    const float speedMul = tdSpeed == 0 ? 0.55f : tdSpeed == 2 ? 1.8f : 1.0f;

    // 指数平滑：以「30Hz 下每帧 0.22 / 0.18」为基准换算成时间常数
    const float tauPhi  = -(1.0f / 30.0f) / std::log(1.0f - 0.22f);   // ≈0.134s
    const float tauBeta = -(1.0f / 30.0f) / std::log(1.0f - 0.18f);   // ≈0.168s
    const float aPhi  = 1.0f - std::exp(-dt * speedMul / tauPhi);
    const float aBeta = 1.0f - std::exp(-dt * speedMul / tauBeta);

    int apc = activePc();
    if (apc >= 0)
    {
        int slot = ThemeManager::pcToSlotForMode(apc, circleMode);
        float targetPhi = slotAngleDeg(slot);
        if (! hasPhi) { smoothPhi = targetPhi; hasPhi = true; }
        else
        {
            // 最短角差，归一到 (-180,180]。
            // 注意 C++ std::fmod 对负数保留符号，不能用 fmod(x+180,360)-180 取巧。
            float d = std::fmod(targetPhi - smoothPhi, 360.0f);
            if (d > 180.0f) d -= 360.0f;
            if (d <= -180.0f) d += 360.0f;
            smoothPhi += d * aPhi;
        }
        smoothPhi = std::fmod(smoothPhi + 360.0f, 360.0f);
    }

    // 倾角：有激活音趋向档位，无音回正
    float targetBeta = (tdEnabled && apc >= 0) ? gearBeta : 0.0f;
    if (! hasBeta) { smoothBeta = targetBeta; hasBeta = true; }
    smoothBeta += (targetBeta - smoothBeta) * aBeta;
}

void CircleOfFifths::setTdSpeed(int speed)
{
    const int s = juce::jlimit(0, 2, speed);
    if (tdSpeed != s) { tdSpeed = s; lastAnimMs = 0.0; }
}

// 依据两个音的"半音距离"（0..6）映射箭头颜色，与圈模式无关
static juce::Colour transitionColour(int fromPc, int toPc)
{
    int diff = std::abs(toPc - fromPc);
    int d = juce::jmin(diff, 12 - diff);
    switch (d)
    {
        case 0:  return juce::Colour(0xffe8e8e8);
        case 1:  return juce::Colour(0xfffb8c00);
        case 2:  return juce::Colour(0xfffdd835);
        case 3:  return juce::Colour(0xff4caf50);
        case 4:  return juce::Colour(0xff2196f3);
        case 5:  return juce::Colour(0xff9c27b0);
        default: return juce::Colour(0xffe53935);
    }
}

// 调式主音所在的 slot（“无”按 C 计算）
int CircleOfFifths::rotationAnchorSlot() const
{
    const int anchorPc = (keyPc >= 0) ? keyPc : 0;
    const int s = ThemeManager::pcToSlotForMode(anchorPc, circleMode);
    return s < 0 ? 0 : s;
}

// slot 的屏幕方位角：以主音为 0°（12 点），顺时针递增
float CircleOfFifths::slotAngleDeg(int slot) const
{
    if (slot < 0) return 0.0f;
    const int off = (slot - rotationAnchorSlot() + 12) % 12;
    return (float) (off * 30);
}

int CircleOfFifths::activePc() const
{
    if (playMode == 1)
        return melCurrPc;
    return current.valid ? current.rootPc : -1;
}

// 采样投影后的整圈环（半径 rho）
void CircleOfFifths::appendProjectedRing(juce::Path& path, float rho)
{
    const int steps = 72;
    for (int i = 0; i <= steps; ++i)
    {
        float a = (float) i / steps * 360.0f;
        auto p = proj.project(a, rho);
        if (i == 0) path.startNewSubPath(p);
        else path.lineTo(p);
    }
    path.closeSubPath();
}

// 构建倾斜后的环带扇区（外弧 alphaL→alphaR，内弧返回）
void CircleOfFifths::buildAnnularSector(juce::Path& path, float alphaL, float alphaR,
                                        float rIn, float rOut)
{
    // 每约 3° 一个采样点，按角度跨度计算步数，保证整圈与单扇区都平滑
    int segSteps = juce::jmax(1, juce::roundToInt((alphaR - alphaL) / 3.0f));
    bool first = true;
    for (int i = 0; i <= segSteps; ++i)
    {
        float a = alphaL + (alphaR - alphaL) * i / segSteps;
        auto p = proj.project(a, rOut);
        if (first) { path.startNewSubPath(p); first = false; }
        else path.lineTo(p);
    }
    for (int i = segSteps; i >= 0; --i)
    {
        float a = alphaL + (alphaR - alphaL) * i / segSteps;
        path.lineTo(proj.project(a, rIn));
    }
    path.closeSubPath();
}

void CircleOfFifths::paint(juce::Graphics& g)
{
    if (theme == nullptr) return;

    const auto& th = *theme;
    auto bounds = getLocalBounds().toFloat();
    auto centre = bounds.getCentre();

    // 三档倾角（度）
    static const float betaDeg[3] = { 7.0f, 14.0f, 20.0f };
    float gearBeta = juce::degreesToRadians(betaDeg[juce::jlimit(0, 2, tdStrength)]);

    const auto& slotPcs = ThemeManager::slotToPcForMode(circleMode);

    // 动画状态（smoothPhi / smoothBeta）由 updateAnimation() 在固定 30Hz 定时器中推进，
    // paint 只读取当前值，保证重绘频率波动不会影响动画速度。

    // 组件比五度圈本体大一圈（660 见方，超出画布的部分作装饰余量）：
    // 五度圈本体仍按旧版 470 的几何绘制，R 不变；多出的空间给节点外发光与波纹。
    static constexpr float kDecorPad = 95.0f;   // (660 - 470) / 2
    const float avail = (std::min(bounds.getWidth(), bounds.getHeight())
                         - 2.0f * kDecorPad) * 0.5f;
    const float margin = 16.0f;     // 描边、调式圆点、厚度下移所需余量
    float baseR = avail * 0.95f;
    float camD = 2.4f * baseR;

    // 可见区（画布范围）到盘心的最近距离，用来保证倾斜近侧（20° 档约 1.17 倍）也不出界
    auto visible = getLocalBounds().toFloat();
    if (auto* parent = getParentComponent())
        visible = visible.getIntersection(parent->getLocalBounds().toFloat()
                                          .translated((float) -getX(), (float) -getY()));
    const float roomToEdge = juce::jmin(centre.x - visible.getX(), visible.getRight() - centre.x,
                                        centre.y - visible.getY(), visible.getBottom() - centre.y);

    // R 不随 3D 开关变化（不再"一倾斜就缩小"），只按可见余量留出一点倾斜透视的放大空间
    float R = juce::jmin(avail - margin, roomToEdge / 1.17f);
    float r = R * 0.60f;
    float midR = (R + r) * 0.5f;

    // 配置投影器
    proj.centre = centre;
    proj.phi = smoothPhi;
    proj.beta = smoothBeta;
    proj.camD = camD;
    proj.enabled = tdEnabled;

    // 点阵样式与环带样式二选一（中心圆与箭头两者共用）
    if (circleStyle == 1)
    {
        paintDots(g, R, r, slotPcs);
    }
    else
    {
    // ================= 环带样式 =================

    // 厚度：先画向下偏移的暗环，正面环带覆盖后下缘露出厚度边
    if (tdEnabled && tdThickness)
    {
        juce::Path thick;
        TiltProjector tp = proj;
        tp.centre = centre + juce::Point<float>(0.0f, 9.0f);
        const int steps = 72;
        for (int i = 0; i <= steps; ++i)
        {
            float a = (float) i / steps * 360.0f;
            auto p = tp.project(a, R);
            if (i == 0) thick.startNewSubPath(p); else thick.lineTo(p);
        }
        thick.closeSubPath();
        for (int i = steps; i >= 0; --i)
        {
            float a = (float) i / steps * 360.0f;
            thick.lineTo(tp.project(a, r));
        }
        thick.closeSubPath();
        g.setColour(th.ringTrack.darker(0.55f));
        g.fillPath(thick);
    }

    // 1) 环带底色（整圈）
    {
        juce::Path base;
        buildAnnularSector(base, 0.0f, 360.0f, r, R);
        g.setColour(th.ringTrack);
        g.fillPath(base);
    }

    // 2) 激活音符扇区
    for (int slot = 0; slot < 12; ++slot)
    {
        int pc = slotPcs[slot];
        float a = slotAngleDeg(slot);

        bool isRoot = current.valid && pc == current.rootPc && current.templateIndex >= 0;
        bool isTone = current.valid &&
                      std::find(current.tonePcs.begin(), current.tonePcs.end(), pc) != current.tonePcs.end();

        if (isTone || isRoot)
        {
            juce::Path seg;
            buildAnnularSector(seg, a - 15.0f, a + 15.0f, r, R);
            g.setColour((isRoot ? th.rootActive : th.noteActive)
                            .withAlpha(juce::jlimit(0.55f, 1.0f,
                                                    0.92f * animBreath() * (1.0f + animPulse() * 0.8f))));
            g.fillPath(seg);
        }
    }

    // 2.5) 方向渐变高光：沿激活方向（凸起迎光侧）施加平滑白色光泽，回正时淡出
    if (tdEnabled && tdHighlight)
    {
        float tiltFrac = smoothBeta / juce::jmax(0.0001f, gearBeta);
        float aMax = 0.16f * juce::jlimit(0.0f, 1.0f, tiltFrac);
        auto pHi = proj.project(smoothPhi, midR);
        auto pLo = proj.project(smoothPhi + 180.0f, midR);
        juce::ColourGradient grad(juce::Colours::white.withAlpha(aMax), pHi,
                                  juce::Colours::white.withAlpha(0.0f), pLo, false);
        juce::Path ringPath;
        buildAnnularSector(ringPath, 0.0f, 360.0f, r, R);
        g.setGradientFill(grad);
        g.fillPath(ringPath);
    }

    // 3) 外/内边框（投影环）
    {
        juce::Path outer;
        appendProjectedRing(outer, R);
        g.setColour(th.ringOutline);
        g.strokePath(outer, juce::PathStrokeType(2.0f));

        juce::Path inner;
        appendProjectedRing(inner, r);
        g.strokePath(inner, juce::PathStrokeType(2.0f));
    }

    // 4) 分隔线与音名
    for (int slot = 0; slot < 12; ++slot)
    {
        int pc = slotPcs[slot];
        float a = slotAngleDeg(slot);

        bool isRoot = current.valid && pc == current.rootPc && current.templateIndex >= 0;
        bool isTone = current.valid &&
                      std::find(current.tonePcs.begin(), current.tonePcs.end(), pc) != current.tonePcs.end();

        auto pOut = proj.project(a - 15.0f, R);
        auto pIn = proj.project(a - 15.0f, r);
        g.setColour(th.ringOutline.withMultipliedAlpha(0.55f));
        g.drawLine(pOut.x, pOut.y, pIn.x, pIn.y, 1.0f);

        auto labelPos = proj.project(a, midR);
        float scl = proj.scaleAt(a, midR);
        bool isKey = keyPc >= 0 && pc == keyPc;
        bool active = isTone || isRoot;

        // 该音名实际压着的底色：激活时是「和弦音/根音色」按动画 alpha 叠在环带底上
        const juce::Colour fillUnder =
            active ? ccBlendOver(th.ringTrack,
                                 (isRoot ? th.rootActive : th.noteActive)
                                     .withAlpha(juce::jlimit(0.55f, 1.0f, 0.92f * animBreath()
                                                                  * (1.0f + animPulse() * 0.8f))))
                   : th.ringTrack;

        // 字色跟着实际底色走：激活音与调式主音自动选黑/白，其余用次级文字色
        const juce::Colour textCol = (active || isKey) ? ccTextOnFill(fillUnder) : th.textDim;

        if (isKey)
        {
            bool darkBg = th.background.getPerceivedBrightness() < 0.5f;
            juce::Colour keyColour = darkBg ? juce::Colours::white : juce::Colour(0xff4a4036);
            auto kp = proj.project(a, R + 7.0f);
            g.setColour(keyColour);
            g.fillEllipse(kp.x - 3.5f, kp.y - 3.5f, 7.0f, 7.0f);
        }

        {
            const float fs = juce::jlimit(14.0f, 18.0f, 18.0f * scl);
            const float w = isKey ? 56.0f : 52.0f;
            const float h = isKey ? 26.0f : 24.0f;
            juce::GlyphArrangement ga;
            ga.addFittedText(AppFonts::chordFont(fs, true),
                             AppFonts::musicalText(ThemeManager::noteName(pc, useFlats)),
                             labelPos.x - w * 0.5f, labelPos.y - h * 0.5f, w, h,
                             juce::Justification::centred, 1);
            juce::Path tp;
            ga.createPath(tp);

            // 1px 反色描边：底色再怎么特殊，字形轮廓都还在
            if (active || isKey)
            {
                g.setColour(ccOutlineOf(textCol));
                g.strokePath(tp, juce::PathStrokeType(1.1f));
            }
            g.setColour(textCol);
            g.fillPath(tp);
        }
    }

    }   // end 环带样式

    // 5) 中心圆（倾斜后为椭圆）
    float centreR = r * 0.80f;
    {
        juce::Path cc;
        const int steps = 60;
        for (int i = 0; i <= steps; ++i)
        {
            float a = (float) i / steps * 360.0f;
            auto p = proj.project(a, centreR);
            if (i == 0) cc.startNewSubPath(p); else cc.lineTo(p);
        }
        cc.closeSubPath();
        g.setColour(th.chordCenter);
        g.fillPath(cc);
        g.setColour(th.ringOutline);
        g.strokePath(cc, juce::PathStrokeType(1.5f));
    }

    // 中心文字
    juce::String chordLabel, subLabel;
    if (! current.valid)
    {
        chordLabel = U8("—");
        subLabel = U8("");
    }
    else if (current.templateIndex == -2)
    {
        chordLabel = AppFonts::musicalText(ThemeManager::noteName(current.rootPc, useFlats));
        subLabel = U8("");
    }
    else if (current.templateIndex < 0)
    {
        chordLabel = AppFonts::musicalText(ThemeManager::noteName(current.bassPc, useFlats)) + U8("…");
        subLabel = U8("");
    }
    else
    {
        chordLabel = AppFonts::musicalText(
                         ThemeManager::chordName(current.rootPc, current.templateIndex,
                                                 current.bassPc, current.isInversion, useFlats,
                                                 keyPc, notation));
        juce::StringArray tones;
        for (int pc : current.tonePcs)
            tones.add(AppFonts::musicalText(ThemeManager::noteName(pc, useFlats)));
        subLabel = tones.joinIntoString("  ");
    }

    // 中心文字：套用盘面局部仿射变换，随圈一起倾斜、近大远小
    float nameFont = juce::jlimit(18.0f, 40.0f, centreR * 0.34f);
    auto base = proj.projectCart(0.0f, 0.0f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(proj.localTransform(base));

        g.setColour(th.text);
        g.setFont(AppFonts::chordFont(nameFont, true));
        g.drawText(chordLabel,
                   -centreR, -nameFont * 0.7f, centreR * 2, nameFont * 1.2f,
                   juce::Justification::centred, false);
        g.setColour(th.textDim);
        g.setFont(AppFonts::chordFont(juce::jlimit(10.0f, 15.0f, centreR * 0.15f), false));
        g.drawText(subLabel,
                   -centreR, nameFont * 0.55f, centreR * 2, 22.0f,
                   juce::Justification::centred, false);
    }

    // 6) 箭头（此时中心变换已恢复，使用正常的全局坐标）
    drawTransitionArrow(g, R, juce::Time::getMillisecondCounterHiRes());
}

// ---------------- 点阵样式 ----------------
// 12 个节点均匀分布在环带中线上；和弦音放大、根音最大、可选和声连线。
// 位置与半径都走同一个投影器，因此 3D 倾斜下与环带完全同一套几何。
void CircleOfFifths::paintDots(juce::Graphics& g, float R, float r,
                               const std::vector<int>& slotPcs)
{
    const auto& th = *theme;
    const float rho = (R + r) * 0.5f;
    const float base = juce::jlimit(16.0f, 40.0f, R * 0.165f);

    // 可见区域（父画布范围换算到本组件坐标）。组件向四边扩出画布，扩出的部分会被画布裁掉；
    // 波纹只在可见区内扩散，靠近边界时用透明度收尾，不再出现被裁成的直边。
    auto visible = getLocalBounds().toFloat();
    if (auto* parent = getParentComponent())
        visible = visible.getIntersection(parent->getLocalBounds().toFloat()
                                          .translated((float) -getX(), (float) -getY()));

    // 波纹统一上限：按未倾斜的 12 个节点到可见边界的最近距离取值，
    // 让所有节点的波纹尺寸一致；倾斜时再逐点按实际位置收紧。
    float ringRoom = 1.0e6f;
    {
        TiltProjector flat = proj;
        flat.enabled = false;
        for (int slot = 0; slot < 12; ++slot)
        {
            auto p = flat.project(slotAngleDeg(slot), rho);
            ringRoom = std::min(ringRoom, std::min(std::min(p.x - visible.getX(), visible.getRight() - p.x),
                                                      std::min(p.y - visible.getY(), visible.getBottom() - p.y)));
        }
    }

    auto angleOf = [this, &slotPcs](int pc)
    {
        const int slot = ThemeManager::pcToSlotForMode(pc, circleMode);
        juce::ignoreUnused(slotPcs);
        return slot >= 0 ? slotAngleDeg(slot) : -1.0f;
    };

    // 轨道参考圆
    {
        juce::Path ring;
        appendProjectedRing(ring, rho);
        g.setColour(th.ringOutline.withMultipliedAlpha(0.28f));
        g.strokePath(ring, juce::PathStrokeType(1.0f));
    }

    // 和声连线：把当前和弦音按圆周顺序连成闭合多边形
    if (chordWeb && current.valid && current.tonePcs.size() >= 2)
    {
        std::vector<std::pair<float, int>> pts;   // (角度, pc)
        for (int pc : current.tonePcs)
        {
            const float a = angleOf(pc);
            if (a >= 0.0f) pts.push_back({ a, pc });
        }
        std::sort(pts.begin(), pts.end(),
                  [](const auto& x, const auto& y) { return x.first < y.first; });

        if (pts.size() >= 2)
        {
            juce::Path web;
            for (size_t i = 0; i < pts.size(); ++i)
            {
                auto p = proj.project(pts[i].first, rho);
                if (i == 0) web.startNewSubPath(p); else web.lineTo(p);
            }
            web.closeSubPath();

            g.setColour(th.noteActive.withAlpha(0.10f));
            g.fillPath(web);
            g.setColour(th.accent.withAlpha(0.38f));
            g.strokePath(web, juce::PathStrokeType(1.5f));
        }
    }

    // 盘面透视形变：取盘心处的 2×2 线性部分（对称压缩矩阵）。
    // 所有节点共用同一个矩阵：字随倾斜沿激活方向被压扁、随倾斜方向转向，像印在盘面上；
    // 逐点取值会因透视各向异性把字拉伸/歪斜（踩过的坑），故统一用盘心矩阵。
    // beta=0（未倾斜）时为单位矩阵，音名与原来完全一致。
    juce::AffineTransform discSquash;   // 默认单位
    if (proj.enabled && proj.beta > 0.0005f)
    {
        const float ph = juce::degreesToRadians(proj.phi);
        const float sp = std::sin(ph), cp = std::cos(ph);
        const float cb = juce::jlimit(0.55f, 1.0f, std::cos(proj.beta));
        const float m00 = cp * cp + cb * sp * sp;
        const float m01 = sp * cp * (1.0f - cb);
        const float m11 = sp * sp + cb * cp * cp;
        discSquash = juce::AffineTransform(m00, m01, 0.0f, m01, m11, 0.0f);
    }

    // 节点分两遍绘制：先统一画完所有外发光与波纹（波纹层），再统一画所有圆点与音名（点阵层）。
    // 若按单遍绘制，后画的节点会把先画节点的波纹盖住，于是出现"有的波纹在点下面、有的在点上面"。
    struct NodeInfo
    {
        float x = 0.0f, y = 0.0f, rad = 0.0f, room = 0.0f, scl = 1.0f;
        bool isRoot = false, isTone = false, isKey = false;
        juce::Colour fillCol { juce::Colours::transparentBlack };
    };

    NodeInfo nodes[12];
    const float breath = animBreath();

    for (int slot = 0; slot < 12; ++slot)
    {
        const int pc = slotPcs[slot];
        const float a = slotAngleDeg(slot);
        const float scl = proj.scaleAt(a, rho);
        auto p = proj.project(a, rho);

        const bool isRoot = current.valid && pc == current.rootPc && current.templateIndex >= 0;
        const bool isTone = current.valid &&
                            std::find(current.tonePcs.begin(), current.tonePcs.end(), pc) != current.tonePcs.end();
        const bool isKey = keyPc >= 0 && pc == keyPc;

        float rad = base * scl * (isRoot ? 1.10f : isTone ? 1.00f : 0.86f)
                    * (1.0f + ((isRoot || isTone) ? animPulse() : 0.0f));

        // 本节点可用的扩散余量：统一上限与"到可见边界实际距离"取小
        const float nodeRoom = std::min(std::min(p.x - visible.getX(), visible.getRight() - p.x),
                                        std::min(p.y - visible.getY(), visible.getBottom() - p.y));

        auto& n = nodes[(size_t) slot];
        n.x = p.x;
        n.y = p.y;
        n.rad = rad;
        n.scl = scl;
        n.room = juce::jmin(ringRoom, nodeRoom);
        n.isRoot = isRoot;
        n.isTone = isTone;
        n.isKey = isKey;
        n.fillCol = isRoot ? th.rootActive
                   : isTone ? th.noteActive
                            : th.ringTrack.withMultipliedAlpha(0.92f);
    }

    // ---- 第一遍：波纹层（外发光 + 击键 ripple） ----
    if (glowStyle != 2)          // 2=关闭外发光
    for (int slot = 0; slot < 12; ++slot)
    {
        const auto& n = nodes[(size_t) slot];
        if (! (n.isRoot || n.isTone)) continue;

        // 外发光（同样不超过可用余量，避免被画布裁出直边）
        const float glowR = juce::jmin(n.rad * (glowStyle == 0 ? 1.7f : 1.9f),
                                      juce::jmax(n.rad, n.room));
        if (glowStyle == 0)
        {
            // 硬边：与原先完全一致的实心圆
            g.setColour(n.fillCol.withAlpha(0.16f * breath));
            g.fillEllipse(n.x - glowR, n.y - glowR, glowR * 2.0f, glowR * 2.0f);
        }
        else
        {
            // 柔光：中心略亮，向外按指数衰减到完全透明，边缘没有硬轮廓
            const float aC = 0.30f * breath;
            juce::ColourGradient grad(n.fillCol.withAlpha(aC), n.x, n.y,
                                      n.fillCol.withAlpha(0.0f), n.x + glowR, n.y, true);
            grad.addColour(0.30, n.fillCol.withAlpha(aC * 0.58f));
            grad.addColour(0.55, n.fillCol.withAlpha(aC * 0.26f));
            grad.addColour(0.78, n.fillCol.withAlpha(aC * 0.085f));
            grad.addColour(0.92, n.fillCol.withAlpha(aC * 0.025f));
            g.setGradientFill(grad);
            g.fillEllipse(n.x - glowR, n.y - glowR, glowR * 2.0f, glowR * 2.0f);
        }
    }

    for (int slot = 0; slot < 12; ++slot)
    {
        const int pc = slotPcs[slot];
        const auto& n = nodes[(size_t) slot];
        if (animLevel <= 0 || ! (n.isRoot || n.isTone)) continue;

        // 击键 ripple：新按下的音从节点向外扩散一圈
        const double age = juce::Time::getMillisecondCounterHiRes()
                             - noteOnMs[(size_t) juce::jlimit(0, 11, pc)];
        if (age < 0.0 || age >= 700.0) continue;

        const float t = (float) (age / 700.0);
        const float rr = n.rad + t * n.rad * 2.6f;
        // 越接近可用边界，透明度按剩余距离衰减；到边界时正好为 0，避免直边裁切
        const float edgeFade = juce::jlimit(0.0f, 1.0f, (n.room - rr) / 14.0f);
        const float aR = (1.0f - t) * (animLevel == 3 ? 0.55f : animLevel == 1 ? 0.24f : 0.40f)
                         * edgeFade;
        if (aR > 0.004f)
        {
            g.setColour((n.isRoot ? th.rootActive : th.noteActive).withAlpha(aR));
            g.drawEllipse(n.x - rr, n.y - rr, rr * 2.0f, rr * 2.0f, 1.6f);
        }
    }

    // ---- 第二遍：点阵层（圆点 + 主音环 + 音名） ----
    for (int slot = 0; slot < 12; ++slot)
    {
        const int pc = slotPcs[slot];
        const auto& n = nodes[(size_t) slot];

        if (n.isRoot || n.isTone)
        {
            g.setColour(n.fillCol.withAlpha(0.95f));
            g.fillEllipse(n.x - n.rad, n.y - n.rad, n.rad * 2.0f, n.rad * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.drawEllipse(n.x - n.rad, n.y - n.rad, n.rad * 2.0f, n.rad * 2.0f, 1.2f);
        }
        else
        {
            g.setColour(n.fillCol);
            g.fillEllipse(n.x - n.rad, n.y - n.rad, n.rad * 2.0f, n.rad * 2.0f);
            g.setColour(th.ringOutline.withMultipliedAlpha(0.85f));
            g.drawEllipse(n.x - n.rad, n.y - n.rad, n.rad * 2.0f, n.rad * 2.0f, 1.2f);
        }

        // 调式主音：外圈高亮环
        if (n.isKey)
        {
            g.setColour(th.accent.withAlpha(0.9f));
            const float kr = n.rad + 4.0f;
            g.drawEllipse(n.x - kr, n.y - kr, kr * 2.0f, kr * 2.0f, 1.6f);
        }

        // 音名（画在节点内部）：跟随盘面整体旋转角（取盘心处的方向，避免逐点透视方向不同
        // 导致的歪斜/倒立），字号与环带一致；不做各向异性拉伸，字形保持正常比例
        const bool lightFill = n.fillCol.getPerceivedBrightness() > 0.58f;
        g.setColour((n.isRoot || n.isTone) ? (lightFill ? juce::Colours::black.withAlpha(0.86f)
                                                        : juce::Colours::white.withAlpha(0.97f))
                                           : (lightFill ? juce::Colours::black.withAlpha(0.78f)
                                                        : th.text.withAlpha(0.88f)));

        {
            const float fs = juce::jlimit(13.0f, 18.0f, 17.0f * n.scl);
            juce::GlyphArrangement ga;
            ga.addFittedText(AppFonts::chordFont(fs, n.isRoot || n.isTone),
                             AppFonts::musicalText(ThemeManager::noteName(pc, useFlats)),
                             (int) std::floor(-n.rad), (int) std::floor(-fs * 0.72f),
                             (int) std::ceil(n.rad * 2.0f), (int) std::ceil(fs * 1.44f),
                             juce::Justification::centred, 1);
            juce::Path tp;
            ga.createPath(tp);

            // 音名路径生成在原点附近：线性部分（透视压缩）后平移到节点中心，只变形不缩放
            const float a00 = discSquash.mat00, a01 = discSquash.mat01;
            const float a10 = discSquash.mat10, a11 = discSquash.mat11;
            tp.applyTransform(juce::AffineTransform(a00, a01, n.x, a10, a11, n.y));
            g.fillPath(tp);
        }
    }
}

void CircleOfFifths::drawTransitionArrow(juce::Graphics& g, float R, double nowMs)
{
    if (theme == nullptr) return;
    if (! arrowEnabled) return;

    int fromPc = -1, toPc = -1;
    double eventTimeMs = 0.0;

    if (playMode == 0)
    {
        if (history == nullptr) return;
        HistoryEntry from, to;
        if (! history->latestTransition(from, to)) return;
        fromPc = from.rootPc;
        toPc = to.rootPc;
        eventTimeMs = to.timeMs;
    }
    else
    {
        if (melPrevPc < 0 || melCurrPc < 0) return;
        fromPc = melPrevPc;
        toPc = melCurrPc;
        eventTimeMs = melTimeMs;
    }

    double elapsed = nowMs - eventTimeMs;
    float alpha = 1.0f - (float) (elapsed / ChordHistory::arrowFadeMs);
    if (alpha < 0.05f) return;
    alpha = juce::jlimit(0.0f, 1.0f, alpha);

    int s1 = ThemeManager::pcToSlotForMode(fromPc, circleMode);
    int s2 = ThemeManager::pcToSlotForMode(toPc, circleMode);
    if (s1 < 0 || s2 < 0 || s1 == s2) return;

    float a1 = slotAngleDeg(s1);
    float a2 = slotAngleDeg(s2);
    float delta = a2 - a1;
    while (delta > 180.0f) delta -= 360.0f;
    while (delta <= -180.0f) delta += 360.0f;

    const float pad = 4.0f;
    float targetA = a1 + delta;
    float arcStart = a1 + (delta > 0 ? pad : -pad);
    float arcEnd = targetA - (delta > 0 ? pad : -pad);

    float ar = R * 0.555f;
    // 配色模式：0=跟随主题（固定取主题箭头色），1=按音程距离彩色
    juce::Colour arrowColour = (arrowColorMode == 1) ? transitionColour(fromPc, toPc)
                                                     : theme->arrow;

    // 弧线采样投影
    juce::Path arc;
    const int steps = 24;
    for (int i = 0; i <= steps; ++i)
    {
        float a = arcStart + (arcEnd - arcStart) * i / steps;
        auto p = proj.project(a, ar);
        if (i == 0) arc.startNewSubPath(p); else arc.lineTo(p);
    }
    g.setColour(arrowColour.withAlpha(alpha));
    g.strokePath(arc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));

    // 起点圆点
    auto startPt = proj.project(a1, ar);
    g.setColour(arrowColour.withAlpha(alpha));
    g.fillEllipse(startPt.x - 5.5f, startPt.y - 5.5f, 11.0f, 11.0f);

    // 箭头头部：用投影后的局部方向构造
    // 逆时针（delta<0）时，tip 处前进方向是角度减小，dir 采样要相应取负号
    float dirSign = delta > 0.0f ? 1.0f : -1.0f;
    auto tip = proj.project(targetA, ar);
    auto ahead = proj.project(targetA + dirSign * 1.5f, ar);
    auto aside = proj.project(targetA, ar + 1.5f);
    juce::Point<float> dir = ahead - tip;
    juce::Point<float> side = aside - tip;
    float headSize = 10.0f;
    float dl = dir.getDistanceFromOrigin();
    float sl = side.getDistanceFromOrigin();
    if (dl > 0.001f) dir *= headSize / dl;
    if (sl > 0.001f) side *= headSize * 0.6f / sl;

    juce::Path head;
    head.startNewSubPath(tip);
    head.lineTo(tip - dir + side);
    head.lineTo(tip - dir - side);
    head.closeSubPath();
    g.setColour(arrowColour.withAlpha(alpha));
    g.fillPath(head);
}
