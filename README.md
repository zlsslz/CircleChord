### [English](#CircleChord) / [中文](#中文)

## English

# CircleChord
https://github.com/zlsslz/CircleChord
By zlsslz

CircleChord is a JUCE-based MIDI chord-detection VST3 plugin. It recognizes chords in real time and renders the active notes and chord on a circular diagram; when the chord changes, a fading arc arrow indicates the direction of the progression. A non-profit, personal/educational free project.

<img src="Readme/1_en.png" alt="Main Interface" width="600">
<img src="Readme/3_en.png" alt="Settings" width="600">
<img src="Readme/2_en.png" alt="3D Lean Effect" width="600">

## Features

- **Real-time detection** — 42 chord types, automatic slash chords for inversions, chord and melody modes.
- **Time-aware merge** — chord recognition with three modes (off / legacy / new); rolled or two-hand chords stay one chord, releasing a note no longer rewrites history.
- **Two circle layouts** — Circle of Fifths or chromatic; the chosen key always sits at twelve o'clock, and a fading arc arrow shows the motion from the previous chord.
- **Two circle looks** — band or 12-node dot matrix; 3D perspective tilt towards the active note, with three strengths plus optional highlight, thickness and transition speed.
- **Readable chords** — note names (`Cmaj7`) or roman-numeral degrees (`Imaj7`); optional chord-web lines in dot mode.
- **Full visual customization** — 11 palettes and 8 presets, 16 individually editable colour slots, global hue shift, three font roles, five background styles (solid / grid / gradient / aurora / your own image), animation strength and frame rate.
- **Themes you can keep** — three personal slots plus `.cctheme` import and export.
- **Side panels** — recent progression (copy to clipboard or export) and the notes currently sounding.
- **Comfort details** — window size 60–130 %, Chinese/English UI, sharp/flat preference, MIDI pass-through, and all appearance settings saved with the project.

See [`Releases/CHANGELOG.md`](Releases/CHANGELOG.md) for the full change log.

## Installation (Windows)

> You can download the latest version from GitHub's [`Releases`](https://github.com/zlsslz/CircleChord/releases) page, which includes both the Windows version and the standalone build version.

1. Copy the whole `CircleChord.vst3` folder to your VST# folder (e.g.`C:\Program Files\Common Files\VST3\`).
2. In the FL Studio plugin manager, run **Refresh plugin list** (fast scan).
3. Load it as an instrument in the channel rack (it provides a piano roll and receives MIDI).
4. Select language and theme according to the guide.
5. Play or sequence notes to see the chord and transition arrow.

The plugin is declared as a synth but produces no audio output (the output is silenced); use it as a visual analyzer alongside an instrument.

## Building from source

Requirements: CMake ≥ 3.20 and a C++17 compiler. JUCE is pulled in automatically through CMake and is expected at the sibling path `../JUCE`.

Windows (Visual Studio):

```
cmake -B build -G "Visual Studio 18 2026"
cmake --build build --config Release
```

Other platforms / generators:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The build produces both a VST3 bundle and a Standalone executable.

## Project structure

```
Source/
├── PluginProcessor.*   MIDI handling, detection scheduling, parameter persistence
├── PluginEditor.*      UI layout, theme switching, settings and history panels
├── ChordDetector.*     Chord templates and matching algorithm
├── CircleOfFifths.*    Circular rendering, 3D tilt projection, transition arrow
├── ChordHistory.*      Thread-safe chord history
├── Theme.*             Color themes, palettes, presets and note/chord name helpers
├── Background.*        Background renderer (solid / grid / gradient / aurora / image)
├── Localization.*      Language localization
├── AppFonts.h          Bundled font registry
└── JuceHeader.h        Aggregated module header
```

## Declaration
- This project is completed with AI assistance by only one person, and it is unlikely to be frequently maintained and modified.
- The testing scope of this project is limited, so there may be unknown bugs in your operating environment.
- This project only supports Windows.
- There is an easter egg hided lol

## License

CircleChord is licensed under the **GNU General Public License v3.0** — see [`LICENSE`](LICENSE). 

It is built on the JUCE framework, which is dual-licensed under commercial or GPL v3 terms. See [`https://github.com/juce-framework/JUCE`](https://github.com/juce-framework/JUCE).

UI icons come from [Lucide](https://lucide.dev) and are used under the **ISC License** (portions derived from Feather are under MIT). See [`Assets/icons/LICENSE.txt`](Assets/icons/LICENSE.txt). ISC and MIT are permissive and compatible with GPLv3.

---

## 中文

# CircleChord
https://github.com/zlsslz/CircleChord
开发者：zlsslz

CircleChord是基于 JUCE 的 MIDI 和弦检测 VST3 插件。它实时识别当前和弦，并把激活音符与和弦呈现在环形图上；和弦切换时用渐隐的弧形箭头表示进行方向。非盈利的免费插件。

<img src="Readme/1_zh.png" alt="主界面" width="600">
<img src="Readme/3_zh.png" alt="设置" width="600">
<img src="Readme/2_zh.png" alt="3D倾斜效果" width="600">

## 功能

- **实时识别**：支持 42 种和弦，转位自动显示 slash 和弦（如 `C/E`），提供和弦与旋律两种模式。
- **按住合并三档**：关 / 旧版 / 新版；滚奏与双手分开按的和弦不会被拆开，抬手不再改写已有记录。
- **两种圈布局**：五度圈或半度圈；调式主音永远在正上方，渐隐弧形箭头表示从上个和弦到当前和弦的进行方向。
- **两种圈样式**：环带与十二节点点阵；3D 透视倾斜朝向激活音，三档强度，可选高光、厚度与过渡速度。
- **和弦记法**：可按音名（`Cmaj7`）或罗马数字级数（`Imaj7`）显示，点阵下可开和声连线。
- **外观全面可调**：11 套配色与 8 套预设、16 个可单独编辑的颜色槽、整体色相偏移、三组字体、5 种背景（纯色 / 网格 / 渐变 / 极光 / 自定义图片）、动效强度与帧率。
- **主题可保存**：3 个个人槽位，支持 `.cctheme` 导入导出。
- **侧栏面板**：和弦进行记录（可复制、导出）与当前发声音符。
- **更多功能**：窗口大小 60–130%，中英双语，升降号偏好，MIDI 透传，外观设置随工程保存等多种功能。

各版本的具体改动见 [`Releases/CHANGELOG.md`](Releases/CHANGELOG.md)。

## 安装（Windows）

> 您可以在 GitHub 的 [`Releases`](https://github.com/zlsslz/CircleChord/releases) 页面下载最新版，包含 Windows 版本与 Standalone 构建版本。

1. 把整个 `CircleChord.vst3` 文件夹复制到您的VST3文件夹（如`C:\Program Files\Common Files\VST3\`）。
2. 在您的宿主软件中识别它。
3. 将其作为乐器在通道机架中加载（提供钢琴窗并接收 MIDI）。
4. 根据向导选择语言和主题。
5. 尝试弹奏或编写音符，查看效果。

插件被声明为合成器但不产生音频输出（输出已静音），可作为可视化分析器与发声乐器配合使用。

## 从源码构建

依赖 CMake ≥ 3.20 与 C++17 编译器。JUCE 通过 CMake 自动引用，预期位于同级目录 `../JUCE`。

Windows（Visual Studio）：

```
cmake -B build -G "Visual Studio 18 2026"
cmake --build build --config Release
```

其他平台 / 生成器：

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

构建会同时生成 VST3 bundle 与 Standalone 可执行文件。

## 目录结构

```
Source/
├── PluginProcessor.*   MIDI 处理、检测调度、参数持久化
├── PluginEditor.*      界面布局、主题切换、设置与历史面板
├── ChordDetector.*     和弦模板与匹配算法
├── CircleOfFifths.*    环形绘制、3D 倾斜投影、进行箭头
├── ChordHistory.*      线程安全的和弦历史
├── Theme.*             配色主题、调色板、预设与音名/和弦名工具
├── Background.*        背景绘制
├── Localization.*      本地化
├── AppFonts.h          捆绑字体注册表
└── JuceHeader.h        模块聚合头

```
## 声明
- 该项目仅由一人使用AI辅助完成，大概不会经常维护修改。
- 该项目测试范围有限，可能在您的运行环境上有未知的bug出现。
- 该项目只支持Windows。
- 藏了一个小彩蛋23333

## 许可

CircleChord 基于 **GNU General Public License v3.0** 发布，详见 [`LICENSE`](LICENSE)。

本项目构建于 JUCE 框架之上，JUCE 采用商业或 GPL v3 双许可。详见[`https://github.com/juce-framework/JUCE`](https://github.com/juce-framework/JUCE)。

界面图标来自 [Lucide](https://lucide.dev)，以 **ISC 许可证**使用（部分源自 Feather 的图标为 MIT）。详见 [`Assets/icons/LICENSE.txt`](Assets/icons/LICENSE.txt)。ISC 与 MIT 均为宽松许可证，与 GPLv3 兼容。

