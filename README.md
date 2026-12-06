# CircleChord
https://github.com/zlsslz/CircleChord
By zlsslz

CircleChord is a JUCE-based MIDI chord-detection VST3 plugin. It recognizes chords in real time and renders the active notes and chord on a circular diagram; when the chord changes, a fading arc arrow indicates the direction of the progression. A non-profit, personal/educational project.

<img src="Readme/screenshot1_en.png" alt="Main Interface" width="600">
<img src="Readme/screenshot2_en.png" alt="Settings" width="600">
<img src="Readme/screenshot3_en.png" alt="3D Lean Effect" width="600">

## Features

- **Real-time MIDI detection** — receives MIDI notes (including notes played from the FL Studio piano roll), deduplicates them, and analyzes them by pitch class.
- **Rich chord types** — Supports the recognition of 42 types of chords, such as `C`, `Dsus4`, `EmMaj7`.
- **Inversion detection** — slash chords are shown automatically when the lowest note is not the root, e.g. `C/E`.
- **Two working modes** — chord mode and melody mode.
- **Two circle layouts** — Circle of Fifths (ascending by perfect fifths clockwise) and a chromatic layout; the selected key always sits at the top of the circle, and the transition arrow rotates with it.
- **Chord notation** — display chord names either as note names (`Cmaj7`) or as roman-numeral degrees relative to the selected key (`Imaj7`).
- **3D tilt effect** — the entire diagram (ring, arrows, note names, and center text) tilts in perspective toward the active note, with three strength levels and optional highlight and thickness.
- **Transition arrow** — drawn along an arc from the previous chord to the current one.
- **Progression panel** — lists the recent chord sequence on the side, with the latest entry highlighted; copy the whole list to the clipboard or export it to a text file.
- **Built-in themes**: Choose a color scheme theme according to personal preference.
- **Multiple Languages**: Currently Chinese and English are available, more languages may added in future.
- Sharp/flat preference, MIDI pass-through toggle, and history clearing.
- Fonts are bundled into the binary for consistent cross-machine rendering.

## Installation (Windows)

1. Copy the whole `CircleChord.vst3` folder to your VST# folder (e.g.`C:\Program Files\Common Files\VST3\`).
2. In the FL Studio plugin manager, run **Refresh plugin list** (fast scan).
3. Load it as an instrument in the channel rack (it provides a piano roll and receives MIDI).
4. Select your language (in the first item of settings).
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
├── Theme.*             Color themes and note/chord name helpers
├── Localization.*      Language localization
├── AppFonts.h          Bundled font loading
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

# CircleChord 中文介绍
https://github.com/zlsslz/CircleChord
开发者：zlsslz

CircleChord是基于 JUCE 的 MIDI 和弦检测 VST3 插件。它实时识别当前和弦，并把激活音符与和弦呈现在环形图上；和弦切换时用渐隐的弧形箭头表示进行方向。非盈利的个人/学习项目。

<img src="Readme/screenshot1_zh.png" alt="主界面" width="600">
<img src="Readme/screenshot2_zh.png" alt="设置" width="600">
<img src="Readme/screenshot3_zh.png" alt="3D倾斜效果" width="600">

## 功能

- **实时 MIDI 检测**：接收 MIDI 音符（含 FL Studio 钢琴窗播放的音符），自动去重并按 pitch class 分析。
- **丰富的和弦类型**：支持识别 42 种和弦，如`C`, `Dsus4`, `EmMaj7`。
- **转位识别**：最低音非根音时自动显示 slash 和弦，如 `C/E`。
- **两种工作模式**：和弦模式与旋律模式。
- **两种圈布局**：五度圈（顺时针按纯五度排列）与半度圈（半音阶）；选定的调式主音永远位于圈的正上方，进行箭头同步旋转。
- **和弦记法**：和弦名可按音名显示（`Cmaj7`），也可按相对调式主音的罗马数字级数显示（`Imaj7`）。
- **3D 倾斜效果**：整个画面（环、箭头、音名、中心文字）朝激活音方向透视倾斜，提供三档强度，可选高光与厚度。
- **进行箭头**：沿圆弧从上一和弦指向当前和弦。可选颜色配置。
- **和弦进行面板**：在侧栏列出最近的和弦序列，可将全部记录复制到剪贴板或导出为文本文件。
- **内置主题**：可按个人喜好选择配色主题。
- **多语言**：目前提供中文和英文两种语言。之后的更新可能会提供更多。
- 支持升降号偏好、MIDI 透传开关与清空记录。
- 字体捆绑进二进制文件，跨机器显示一致。

## 安装（Windows）

1. 把整个 `CircleChord.vst3` 文件夹复制到您的VST3文件夹（如`C:\Program Files\Common Files\VST3\`）。
2. 在您的宿主软件中识别它。
3. 将其作为乐器在通道机架中加载（提供钢琴窗并接收 MIDI）。
4. 选择您的语言（在设置的第一项）。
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
├── Theme.*             配色主题与音名/和弦名工具
├── Localization.*      本地化
├── AppFonts.h          捆绑字体加载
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

