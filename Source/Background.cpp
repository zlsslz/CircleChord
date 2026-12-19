#include "Background.h"

void BackgroundPainter::ensureNoise()
{
    if (noise.isValid()) return;

    const int n = 128;
    noise = juce::Image(juce::Image::ARGB, n, n, true);
    juce::Graphics ig(noise);
    juce::Random rnd(20241213);

    // 逐点噪点：白/黑交替做纸纤维感，alpha 很低
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x)
        {
            const int v = rnd.nextInt(256);
            const bool bright = rnd.nextBool();
            const auto c = bright ? juce::Colours::white : juce::Colours::black;
            ig.setColour(c.withAlpha((juce::uint8) (v / 8)));
            ig.fillRect(x, y, 1, 1);
        }
}

void BackgroundPainter::setImage(const juce::Image& img)
{
    bgImage = img;
}

void BackgroundPainter::paint(juce::Graphics& g, juce::Rectangle<int> area, const Theme& th,
                              int style, float intensity, double timeSec, bool animate,
                              int imageFit)
{
    if (style <= 0) return;
    if (style != 4 && intensity <= 0.001f) return;   // 图片背景不受「背景强度」影响

    const float a = juce::jlimit(0.0f, 1.0f, intensity);
    const double t = animate ? timeSec : 0.0;

    switch (style)
    {
        case 1:   // 网格：细线 + 每 5 格一条主线，缓慢斜向漂移
        {
            const float sp = 40.0f;
            const float ox = (float) std::fmod(t * 7.0, (double) sp);
            const float oy = (float) std::fmod(t * 4.0, (double) sp);

            for (int pass = 0; pass < 2; ++pass)
            {
                const bool major = pass == 1;
                g.setColour(th.bgGlow1.withAlpha((major ? 0.085f : 0.045f) * a));

                int i = 0;
                for (float x = area.getX() - sp + ox; x < (float) area.getRight(); x += sp, ++i)
                {
                    if (major != (i % 5 == 0)) continue;
                    g.fillRect(juce::Rectangle<float>(x, (float) area.getY(),
                                                      1.0f, (float) area.getHeight()));
                }
                i = 0;
                for (float y = area.getY() - sp + oy; y < (float) area.getBottom(); y += sp, ++i)
                {
                    if (major != (i % 5 == 0)) continue;
                    g.fillRect(juce::Rectangle<float>((float) area.getX(), y,
                                                      (float) area.getWidth(), 1.0f));
                }
            }
            break;
        }

        case 2:   // 渐变：由强调色/和弦音色推导的双层径向渐变
        {
            const float cx = (float) area.getCentreX();
            const float cy = (float) area.getCentreY() + 40.0f;

            juce::ColourGradient g1(th.bgGlow1.withAlpha(0.20f * a), cx, cy,
                                    th.bgGlow1.withAlpha(0.0f), cx, cy + area.getHeight() * 0.68f,
                                    true);
            g.setGradientFill(g1);
            g.fillRect(area);

            juce::ColourGradient g2(th.bgGlow2.withAlpha(0.14f * a),
                                    cx - area.getWidth() * 0.26f, cy - area.getHeight() * 0.22f,
                                    th.bgGlow2.withAlpha(0.0f),
                                    cx - area.getWidth() * 0.02f, cy + area.getHeight() * 0.10f,
                                    true);
            g.setGradientFill(g2);
            g.fillRect(area);
            break;
        }

        case 3:   // 极光：大半径软色团 + 三级降采样模糊，只留极淡的整体色雾
        {
            const int LW = 220, LH = 160;     // 绘制缓冲

            if (! aurora.isValid() || aurora.getWidth() != LW)
                aurora = juce::Image(juce::Image::ARGB, LW, LH, true);
            if (! auroraBlur.isValid() || auroraBlur.getWidth() != LW)
                auroraBlur = juce::Image(juce::Image::ARGB, LW, LH, true);
            if (! auroraSmall.isValid() || auroraSmall.getWidth() != 32)
                auroraSmall = juce::Image(juce::Image::ARGB, 32, 24, true);

            // 颜色先向背景融合并降饱和：避免出现高对比的彩色斑块
            const juce::Colour c1 = th.bgGlow1.interpolatedWith(th.background, 0.45f).withSaturation(0.62f);
            const juce::Colour c2 = th.bgGlow2.interpolatedWith(th.background, 0.45f).withSaturation(0.62f);
            const juce::Colour cm = c1.interpolatedWith(c2, 0.5f);
            const juce::Colour cols[3] = { c1, cm, c2 };

            const float baseAlpha = 0.20f * a;

            // 极光运动很慢：最多每 50ms 重算一次离屏图，其余帧直接复用（省 CPU）
            const double nowMs = t * 1000.0;
            const bool needRender = ! auroraBlur.isValid()
                                    || c1 != auroraC1
                                    || c2 != auroraC2
                                    || std::abs (a - auroraA) > 0.001f
                                    || (nowMs - auroraLastMs) > 50.0
                                    || (nowMs - auroraLastMs) < 0.0;

            if (needRender)
            {
                auroraLastMs = nowMs;
                auroraC1 = c1;
                auroraC2 = c2;
                auroraA = a;

                juce::Graphics ig(aurora);
                ig.fillAll(juce::Colours::transparentBlack);

                // 3 个大色团（半径远超画布，彼此大幅重叠 → 只留缓慢流动的色雾）
                for (int i = 0; i < 3; ++i)
                {
                    const float bx = 0.5f + 0.30f * std::sin((float) t * (0.090f + 0.020f * i) + 1.7f * i);
                    const float by = 0.46f + 0.24f * std::cos((float) t * (0.070f + 0.018f * i) + 2.3f * i);
                    const float rr = 0.62f + 0.12f * std::sin((float) t * 0.11f + i * 1.1f);

                    // 四段渐变得极缓：中心 → 30% → 60% → 85% → 边缘完全透明
                    juce::ColourGradient grad(cols[i].withAlpha(baseAlpha * 0.85f),
                                              bx * LW, by * LH,
                                              cols[i].withAlpha(0.0f),
                                              bx * LW + rr * LW, by * LH + rr * LH, true);
                    grad.addColour(0.30, cols[i].withAlpha(baseAlpha * 0.72f));
                    grad.addColour(0.60, cols[i].withAlpha(baseAlpha * 0.40f));
                    grad.addColour(0.85, cols[i].withAlpha(baseAlpha * 0.12f));
                    ig.setGradientFill(grad);
                    ig.fillAll();
                }

                // 三级「缩小 → 放大」双线性模糊：等效半径很大的高斯，彻底化开色团边界
                const int sizes[3][2] = { { 32, 24 }, { 18, 13 }, { 18, 13 } };
                const juce::Image* src = &aurora;
                for (int pass = 0; pass < 3; ++pass)
                {
                    const juce::Image small(juce::Image::ARGB, sizes[pass][0], sizes[pass][1], true);
                    {
                        juce::Graphics sg(small);
                        sg.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                        sg.drawImage(*src, 0, 0, sizes[pass][0], sizes[pass][1], 0, 0, LW, LH);
                    }
                    {
                        juce::Graphics bg(auroraBlur);
                        bg.fillAll(juce::Colours::transparentBlack);
                        bg.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                        bg.drawImage(small, 0, 0, LW, LH, 0, 0, sizes[pass][0], sizes[pass][1]);
                    }
                    src = &auroraBlur;
                }
            }

            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(auroraBlur, area.toFloat());

            // 再压一层背景色：让极光只作为极淡的色偏存在，不抢画面
            g.setColour(th.background.withAlpha(0.26f - 0.10f * a));
            g.fillRect(area);
            break;
        }

        case 4:   // 图片：按「图片比例」绘制，0.7.4 起不再叠加半透明背景色，保留原图色彩
        {
            if (! bgImage.isValid()) break;

            const juce::Rectangle<float> ar = area.toFloat();
            const float iw = (float) bgImage.getWidth(), ih = (float) bgImage.getHeight();
            if (iw <= 1.0f || ih <= 1.0f) break;

            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(area);

            const int fit = juce::jlimit(0, 3, imageFit);

            if (fit == 0)   // 拉伸：忽略原始比例铺满窗口
            {
                g.drawImage(bgImage, ar, juce::RectanglePlacement::stretchToFit, false);
            }
            else if (fit == 1)   // 适应：完整显示图片，空白处露出主题底色
            {
                const float scale = juce::jmin(ar.getWidth() / iw, ar.getHeight() / ih);
                const float dw = iw * scale, dh = ih * scale;
                g.drawImage(bgImage,
                            juce::Rectangle<float>(ar.getCentreX() - dw * 0.5f,
                                                   ar.getCentreY() - dh * 0.5f, dw, dh),
                            juce::RectanglePlacement::stretchToFit, false);
            }
            else if (fit == 3)   // 平铺：按图片原始像素尺寸重复排列
            {
                const int cols = juce::jmax(1, (int) std::ceil(ar.getWidth() / iw));
                const int rows = juce::jmax(1, (int) std::ceil(ar.getHeight() / ih));
                const float startX = ar.getX() - (cols * iw - ar.getWidth()) * 0.5f;
                const float startY = ar.getY() - (rows * ih - ar.getHeight()) * 0.5f;
                for (int r = 0; r < rows; ++r)
                    for (int c = 0; c < cols; ++c)
                        g.drawImage(bgImage,
                                    juce::Rectangle<float>(startX + c * iw, startY + r * ih, iw, ih),
                                    juce::RectanglePlacement::stretchToFit, false);
            }
            else             // 2 填充（默认）：等比放大到刚好盖满，居中裁切
            {
                const float scale = juce::jmax(ar.getWidth() / iw, ar.getHeight() / ih);
                const float dw = iw * scale, dh = ih * scale;
                g.drawImage(bgImage,
                            juce::Rectangle<float>(ar.getCentreX() - dw * 0.5f,
                                                   ar.getCentreY() - dh * 0.5f, dw, dh),
                            juce::RectanglePlacement::stretchToFit, false);
            }

            break;
        }

        default: break;
    }
}


