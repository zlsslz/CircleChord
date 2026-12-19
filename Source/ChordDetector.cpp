#include "ChordDetector.h"

// 跨平台统计位 1 的个数（替代 GCC 的 __builtin_popcount，MSVC 不提供）
static inline int countSetBits(uint32_t v)
{
    v = v - ((v >> 1) & 0x55555555u);
    v = (v & 0x33333333u) + ((v >> 2) & 0x33333333u);
    return (int) (((v + (v >> 4)) & 0x0F0F0F0Fu) * 0x01010101u >> 24);
}

uint32_t ChordDetector::maskFor(std::initializer_list<int> intervals)
{
    uint32_t m = 0;
    for (int i : intervals)
        m |= (1u << (i % 12));
    return m;
}

ChordDetector::ChordDetector()
{
    // 优先级：常见三和弦/七和弦最高，扩展和弦次之
    // 音程均以根音为 0，使用 pitch class（14=2 等会自动取模）
    templates = {
        { "",       maskFor({0, 4, 7}),         100 },  // major
        { "m",      maskFor({0, 3, 7}),         100 },  // minor
        { "aug",    maskFor({0, 4, 8}),          80 },  // augmented
        { "dim",    maskFor({0, 3, 6}),          80 },  // diminished triad
        { "sus2",   maskFor({0, 2, 7}),          70 },
        { "sus4",   maskFor({0, 5, 7}),          70 },
        { "5",      maskFor({0, 7}),             60 },  // power chord

        { "maj7",   maskFor({0, 4, 7, 11}),      95 },
        { "m7",     maskFor({0, 3, 7, 10}),      95 },
        { "7",      maskFor({0, 4, 7, 10}),      95 },
        { "dim7",   maskFor({0, 3, 6, 9}),       85 },
        { "m7b5",   maskFor({0, 3, 6, 10}),      85 },  // half-diminished
        { "maj6",   maskFor({0, 4, 7, 9}),       85 },
        { "m6",     maskFor({0, 3, 7, 9}),       85 },
        { "7sus4",  maskFor({0, 5, 7, 10}),      80 },

        { "add9",   maskFor({0, 4, 7, 14}),      70 },
        { "madd9",  maskFor({0, 3, 7, 14}),      70 },
        { "maj9",   maskFor({0, 4, 7, 11, 14}),  65 },
        { "m9",     maskFor({0, 3, 7, 10, 14}),  65 },
        { "9",      maskFor({0, 4, 7, 10, 14}),  65 },
        { "11",     maskFor({0, 4, 7, 10, 14, 17}), 50 },
        { "maj13",  maskFor({0, 4, 7, 11, 14, 21}), 50 },
        { "m13",    maskFor({0, 3, 7, 10, 14, 21}), 50 },
        { "13",     maskFor({0, 4, 7, 10, 14, 21}), 50 },

        // ---- 冷门 / 爵士类和弦（精确命中优先，所以优先级只影响极少数同音符集合的并列） ----
        { "mMaj7",   maskFor({0, 3, 7, 11}),     60 },  // 小大七
        { "maj7#5",  maskFor({0, 4, 8, 11}),     55 },  // 增大七
        { "7#5",     maskFor({0, 4, 8, 10}),     55 },  // 增七
        { "7b5",     maskFor({0, 4, 6, 10}),     55 },
        { "m7#5",    maskFor({0, 3, 8, 10}),     50 },
        { "dimMaj7", maskFor({0, 3, 6, 11}),     50 },  // 减大七
        { "maj7sus4",maskFor({0, 5, 7, 11}),     50 },
        { "7sus2",   maskFor({0, 2, 7, 10}),     50 },
        { "add11",   maskFor({0, 4, 7, 17}),     55 },
        { "madd11",  maskFor({0, 3, 7, 17}),     50 },
        { "6/9",     maskFor({0, 4, 7, 9, 14}),  60 },
        { "m6/9",    maskFor({0, 3, 7, 9, 14}),  50 },
        { "7b9",     maskFor({0, 4, 7, 10, 13}), 60 },
        { "7#9",     maskFor({0, 4, 7, 10, 15}), 60 },
        { "7#11",    maskFor({0, 4, 7, 10, 18}), 55 },
        { "maj9#11", maskFor({0, 4, 7, 11, 18}), 55 },
        { "9sus4",   maskFor({0, 5, 7, 10, 14}), 55 },
        { "m11",     maskFor({0, 3, 7, 10, 14, 17}), 45 },
    };
}

const std::vector<ChordTemplate>& ChordDetector::getTemplates() { static ChordDetector d; return d.templates; }

uint32_t ChordDetector::relativeMask(const std::vector<int>& pcs, int root)
{
    uint32_t m = 0;
    for (int pc : pcs)
        m |= (1u << ((pc - root + 12) % 12));
    return m;
}

DetectedChord ChordDetector::detect(const std::vector<int>& activeMidiNotes, int maxExtra) const
{
    DetectedChord result;

    // 去重 pitch class，同时找最低音（转位判断）
    std::vector<int> pcs;
    int bassMidi = 128;
    for (int note : activeMidiNotes)
    {
        int pc = note % 12;
        if (std::find(pcs.begin(), pcs.end(), pc) == pcs.end())
            pcs.push_back(pc);
        bassMidi = std::min(bassMidi, note);
    }
    std::sort(pcs.begin(), pcs.end());
    result.tonePcs = pcs;

    if (pcs.empty())
        return result;

    result.valid = true;
    result.bassPc = bassMidi % 12;

    // 单音：不作为和弦
    if (pcs.size() == 1)
    {
        result.rootPc = pcs[0];
        result.templateIndex = -2;
        return result;
    }

    int bestScore = -1000000;
    int bestRoot = -1;
    int bestTpl = -1;
    int bestExtra = 99;

    // 每个实际音高都尝试作为根音
    for (int root : pcs)
    {
        uint32_t rel = relativeMask(pcs, root);

        for (int t = 0; t < (int) templates.size(); ++t)
        {
            uint32_t tmask = templates[t].intervals;
            // 模板要求的音必须全部存在
            if ((tmask & ~rel) != 0)
                continue;

            int templateTones = countSetBits(tmask);
            int extra = (int) pcs.size() - templateTones;

            // 新版算法限制多余音个数：否则 {E,G,F,A} 这种混乱集合会被
            // 一个两音模板（E5）凑出“A5”这样毫无意义的结果
            if (extra > maxExtra)
                continue;

            // 精确命中（没有任何多余音）必须绝对优先：
            // 否则 C E G D 会被优先级更高的 C 大三和弦抢走，add9 永远出不来。
            // 非精确匹配时才比较“多余音越少越好 / 音越多越具体 / 优先级”。
            //
            // 另外：同一个音集合常有等价写法（Cm7#5 = Abadd9、C9sus4 = Bb6/9、
            // Cm11 = Ebmaj13、Am7 = C6）。根音正好是最低音时给一笔加权，
            // 让“以贝斯音为根”的读法胜出，两个方向都能标对。
            int score;
            if (extra == 0)
            {
                score = 100000 + templates[t].priority * 10 + templateTones;
                if (root == result.bassPc)
                    score += 250;
            }
            else
            {
                score = -extra * 30 + templateTones * 4 + templates[t].priority;
            }

            // 同分时优先让最低音（贝斯音）当根音，避免 C6 / Am7 这类
            // 对称结构在转位时给出别扭的根音
            bool better = score > bestScore
                       || (score == bestScore && root == result.bassPc && bestRoot != result.bassPc);
            if (better)
            {
                bestScore = score;
                bestRoot = root;
                bestTpl = t;
                bestExtra = extra;
            }
        }
    }

    result.rootPc = bestRoot;
    result.templateIndex = bestTpl;

    if (bestTpl >= 0)
    {
        result.isInversion = (result.bassPc != bestRoot);
        result.name = juce::String(bestRoot) + "|" + templates[bestTpl].suffix;  // 临时编码，editor 重新格式化
    }
    else
    {
        // 双音等无法命名的情况：根音取最低音
        result.rootPc = result.bassPc;
        result.templateIndex = -1;
    }

    juce::ignoreUnused(bestExtra);
    return result;
}
