#include "Localization.h"

#include <cstring>

namespace Loc
{
    static int currentLang = Chinese;

    struct Entry { const char* zh; const char* en; };

    // 中文原文 → 英文译文对照表
    static const Entry entries[] =
    {
        // ---- 设置卡片 ----
        { "设置",           "Settings" },
        { "配色主题",       "Theme" },
        { "调式主音",       "Key" },
        { "模式",           "Mode" },
        { "音程",           "Circle" },
        { "和弦记法",       "Chord notation" },
        { "音名",           "Note names" },
        { "级数",           "Roman numerals" },
        { "语言",           "Language" },
        { "进行箭头",       "Progression arrow" },
        { "显示进行箭头",   "Show progression arrow" },
        { "箭头颜色",       "Arrow color" },
        { "跟随主题",       "Follow theme" },
        { "彩色",           "Colorful" },
        { "按住合并",       "Merge while holding" },
        { "关",             "Off" },
        { "旧版",           "Legacy" },
        { "新版",           "New" },
        { "使用降号（b / #）", "Use flats (b) or sharps (#)" },
        { "MIDI 透传",      "MIDI passthrough" },
        { "折叠侧边栏",     "Collapse sidebar" },
        { "3D 设置",        "3D settings" },
        { "清空和弦记录",   "Clear chord history" },
        { "关于",           "About" },
        { "无",             "None" },
        { "半度",           "Chromatic" },
        { "五度",           "Fifths" },
        { "和弦模式",       "Chord mode" },
        { "旋律模式",       "Melody mode" },

        // ---- 3D 设置卡片 ----
        { "3D 倾斜效果",    "3D tilt effect" },
        { "启用 3D 倾斜",   "Enable 3D tilt" },
        { "高光",           "Highlight" },
        { "厚度",           "Thickness" },
        { "倾斜强度",       "Tilt strength" },
        { "低",             "Low" },
        { "中",             "Medium" },
        { "高",             "High" },

        // ---- 主界面 ----
        { "和弦进行",       "Chords Progression" },
        { "复制",           "Copy" },
        { "导出",           "Export" },
        { "清空",           "Clear" },
        { "已复制",         "Copied" },
        { "已清空",         "Cleared" },
        { "已导出：",       "Exported: " },
        { "导出失败",       "Export failed" },
        { "没有可导出的和弦", "No chords to export" },
        { "导出和弦进行",   "Export progression" },
        { "弹奏和弦后在此显示", "Play chords to see them here" },
        { "清空和弦进行",   "Clear progression" },
        { "确定要清空全部和弦记录吗？此操作不可撤销。", "Clear the whole chord progression? This cannot be undone." },
        { "取消",           "Cancel" },
        { "界面图标来自 Lucide（ISC 许可），详见 Assets/icons/LICENSE.txt。", "UI icons from Lucide (ISC licence) - see Assets/icons/LICENSE.txt." },
        { "当前音符",       "Current Notes" },
        { "暂无发声音符",   "No notes playing" },
        { "活动: ",         "Active: " },
        { "音高: ",         "Tones: " },

        // ---- 关于 ----
        { "五度圈和弦检测", "Chord detection on the circle" },
        { "GitHub 链接：",  "GitHub: " },
        { "本项目基于 GNU General Public License v3.0 发布。",
          "This project is released under the GNU General Public License v3.0." },
        { "本项目构建于 JUCE 框架之上，JUCE 采用商业或 GPL v3 双许可。",
          "Built on the JUCE framework, which is dual-licensed under commercial or GPL v3 terms." },

        // ---- 0.7.0 外观设置 ----
        { "预设",           "Presets" },
        { "配色",           "Colours" },
        { "五度圈",         "Circle of fifths" },
        { "字体",           "Fonts" },
        { "功能",           "Options" },
        { "环带",           "Ring band" },
        { "点阵",           "Dot nodes" },
        { "经典扇区",       "Classic sectors" },
        { "十二个节点",     "Twelve nodes" },
        { "深色",           "Dark" },
        { "浅色",           "Light" },
        { "正文与和弦",     "Body & chords" },
        { "和弦音",         "Chord notes" },
        { "标题（拉丁）",   "Titles (Latin)" },
        { "自定义颜色",     "Custom colours" },
        { "和声连线（点阵）", "Harmony web (dots)" },
        { "点击色块修改颜色", "Click a swatch to edit" },
        { "背景",           "Background" },
        { "面板",           "Panel" },
        { "环带底",         "Ring track" },
        { "环带描边",       "Ring outline" },
        { "主文字",         "Primary text" },
        { "次级文字",       "Secondary text" },
        { "根音",           "Root note" },
        { "中心圆",         "Center disc" },
        { "箭头",           "Arrow" },
        { "强调色",         "Accent" },
        { "按钮",           "Button" },
        { "主按钮",         "Primary button" },
        { "无",             "None" },

        // ---- 0.7.0 设置左栏与字体页 ----
        { "选项",           "Options" },
        { "显示",           "Display" },
        { "主题",           "Theme" },
        { "自定义外观",     "Custom look" },
        { "正文",           "Body" },
        { "和弦",           "Chords" },
        { "标题",           "Titles" },
        { "打开关于窗口",   "Open about window" },
        { "五度圈样式",     "Circle style" },
        { "作者：2155 · 五度圈和弦检测", "by 2155  ·  Chord detection on the circle" },
        { "外发光",         "Outer glow" },
        { "硬边",           "Hard edge" },
        { "柔光",           "Soft glow" },

        // ---- 0.7.0 Stage 2 背景与动效 ----
        { "纯色",           "Solid" },
        { "网格",           "Grid" },
        { "渐变",           "Gradient" },
        { "极光",           "Aurora" },
        { "纸纹",           "Paper grain" },
        { "背景强度",       "Background strength" },
        { "背景动画",       "Animate background" },
        { "动效",           "Motion" },
        { "动效强度",       "Motion level" },
        { "帧率",           "Frame rate" },
        { "关闭",           "Off" },
        { "轻",             "Light" },
        { "标准",           "Standard" },
        { "强",             "Strong" },
        { "过渡速度",       "Transition speed" },
        { "慢",             "Slow" },
        { "快",             "Fast" },
        { "背景光 1",       "Glow 1" },
        { "背景光 2",       "Glow 2" },
        { "自定义主题",     "Custom themes" },
        { "自定义 ",        "Custom " },
        { "点击应用",       "Click to apply" },
        { "空槽位",         "Empty slot" },
        { "存入此槽",       "Save here" },
        { "导出主题",       "Export theme" },
        { "导入主题",       "Import theme" },
        { "无法读取该主题文件", "Cannot read this theme file" },
        { "图片",           "Image" },
        { "导入图片",       "Import image" },
        { "选择背景图片",   "Choose background image" },
        { "整体色相偏移",   "Hue shift" },
        { "信息面板",       "Info panels" },
        { "勾选后，点击色块以修改颜色", "Tick above, then click a swatch to edit" },
        { "窗口大小",       "Window size" },
        { "默认背景图",     "Default image" },
        { "点击以替换背景图片", "Click to replace background image" },
        { "3D 倾斜",        "3D tilt" },

        // ---- 0.7.4 图片比例与首次运行「初始化」向导 ----
        { "图片比例",       "Image fit" },
        { "拉伸",           "Stretch" },
        { "适应",           "Fit" },
        { "填充",           "Fill" },
        { "平铺",           "Tile" },
        { "欢迎使用 CircleChord", "Welcome to CircleChord" },
        { "初始化",         "Setup" },
        { "选择界面语言",   "Choose your language" },
        { "选择主题",       "Choose a theme" },
        { "简体中文界面",   "Simplified Chinese UI" },
        { "英文界面",       "English UI" },
        { "下一步",         "Next" },
        { "上一步",         "Back" },
        { "完成",           "Done" },
        { "跳过",           "Skip" },
        { "之后可在「设置」中随时更改", "You can change this later in Settings" },
        { "字体：Noto Sans SC / Noto Serif SC / Unifont / Inter / JetBrains Mono / "
          "Orbitron / Space Grotesk / Press Start 2P / Salt，均为免费商用许可，"
          "详见 Assets/fonts/LICENSE.txt。",
          "Fonts: Noto Sans SC / Noto Serif SC / Unifont / Inter / JetBrains Mono / "
          "Orbitron / Space Grotesk / Press Start 2P / Salt, all free for commercial use - "
          "see Assets/fonts/LICENSE.txt." },
    };

    void set(int lang) { currentLang = (lang == English) ? English : Chinese; }
    int get() { return currentLang; }

    juce::String tr(const char* zhKey)
    {
        if (currentLang == English)
        {
            for (const auto& e : entries)
                if (std::strcmp(e.zh, zhKey) == 0)
                    return juce::String::fromUTF8(e.en);
        }
        return juce::String::fromUTF8(zhKey);
    }
}
