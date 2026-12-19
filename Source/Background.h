#pragma once

#include <JuceHeader.h>
#include "Theme.h"

// 主界面背景绘制（0.7.0 Stage 2）
// style: 0=纯色 1=网格 2=渐变 3=极光（低分辨率模拟动态模糊） 4=纸纹
// 所有样式都由主题色推导，强度 intensity 为 0..1
class BackgroundPainter
{
public:
    void setImage(const juce::Image& img);   // 自定义背景图片（style 4 用）

    // imageFit（style 4 图片背景）：0=拉伸，1=适应，2=填充（默认，新版 0.7.4 起无半透明遮罩），3=平铺
    void paint(juce::Graphics& g, juce::Rectangle<int> area, const Theme& th,
               int style, float intensity, double timeSec, bool animate,
               int imageFit = 2);

private:
    void ensureNoise();

    juce::Image bgImage;     // 用户导入 / 默认背景图

    juce::Image noise;       // 纸纹噪点（只生成一次）
    juce::Image aurora;      // 极光绘制缓冲
    juce::Image auroraBlur;  // 极光模糊结果
    juce::Image auroraSmall; // 模糊链的小尺寸缓冲
    double auroraLastMs = -1.0e9;   // 上次重算极光的时间（限流用）
    juce::Colour auroraC1, auroraC2; // 上次重算用的颜色
    float auroraA = -1.0f;          // 上次重算用的强度
};
