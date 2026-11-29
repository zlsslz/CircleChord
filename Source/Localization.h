#pragma once

#include <JuceHeader.h>

// 轻量本地化：以中文原文为 key，查表得到当前语言文案。
// 只在消息线程（UI/paint）使用，无需加锁。
namespace Loc
{
    enum Lang { Chinese = 0, English = 1 };

    void set(int lang);
    int get();

    // 查找翻译；未登记的 key 原样返回中文
    juce::String tr(const char* zhKey);
}
