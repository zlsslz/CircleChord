#include "ChordHistory.h"

ChordHistory::ChordHistory() = default;

void ChordHistory::push(int rootPc, int templateIndex, int bassPc, bool inversion, double timeMs)
{
    if (templateIndex < 0)
        return;  // 单音 / 无名和弦不进入历史

    const juce::ScopedLock sl(lock);

    if (! entries.empty())
    {
        const auto& last = entries.back();
        if (last.rootPc == rootPc && last.templateIndex == templateIndex
            && last.bassPc == bassPc)
            return;
    }

    entries.push_back({ rootPc, templateIndex, bassPc, inversion, timeMs });
    while (entries.size() > maxEntries)
        entries.pop_front();
}

void ChordHistory::replaceLast(int rootPc, int templateIndex, int bassPc, bool inversion, double timeMs)
{
    if (templateIndex < 0)
        return;  // 单音 / 无名和弦不进入历史

    const juce::ScopedLock sl(lock);

    if (entries.empty())
    {
        entries.push_back({ rootPc, templateIndex, bassPc, inversion, timeMs });
        return;
    }

    auto same = [&](const HistoryEntry& e)
    {
        return e.rootPc == rootPc && e.templateIndex == templateIndex && e.bassPc == bassPc;
    };

    auto& last = entries.back();
    if (same(last))
    {
        last.timeMs = timeMs;   // 内容未变，仅刷新箭头渐隐计时
        return;
    }

    last = { rootPc, templateIndex, bassPc, inversion, timeMs };

    // 覆盖后若与上一条完全相同，两条合并成一条（否则列表里会出现连续的重复和弦）
    if (entries.size() >= 2)
    {
        const auto& prev = entries[entries.size() - 2];
        const auto& cur = entries.back();
        if (prev.rootPc == cur.rootPc && prev.templateIndex == cur.templateIndex
            && prev.bassPc == cur.bassPc)
        {
            const double keepTime = prev.timeMs;
            entries.pop_back();
            entries.back().timeMs = keepTime;
        }
    }
}

void ChordHistory::pushMerged(int rootPc, int templateIndex, int bassPc, bool inversion, double timeMs)
{
    if (templateIndex < 0)
        return;

    const juce::ScopedLock sl(lock);

    if (! entries.empty())
    {
        auto& last = entries.back();
        if (last.rootPc == rootPc && last.templateIndex == templateIndex)
        {
            // 同根音同类型：只更新低音/转位与时间，不新增一行
            last.bassPc = bassPc;
            last.inversion = inversion;
            last.timeMs = timeMs;
            return;
        }
    }

    entries.push_back({ rootPc, templateIndex, bassPc, inversion, timeMs });
    while (entries.size() > maxEntries)
        entries.pop_front();
}

std::vector<HistoryEntry> ChordHistory::snapshot() const
{
    const juce::ScopedLock sl(lock);
    return std::vector<HistoryEntry>(entries.begin(), entries.end());
}

bool ChordHistory::latestTransition(HistoryEntry& from, HistoryEntry& to) const
{
    const juce::ScopedLock sl(lock);
    if (entries.size() < 2)
        return false;
    to = entries.back();
    from = entries[entries.size() - 2];
    return true;
}

void ChordHistory::clear()
{
    const juce::ScopedLock sl(lock);
    entries.clear();
}
