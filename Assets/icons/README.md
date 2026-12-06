# 图标来源 / Icon credits

本目录下的 `copy.svg`、`save.svg`、`trash.svg`、`settings.svg` 来自
[Lucide](https://lucide.dev) 图标库（https://lucide.dev/icons/）。

The icons in this folder (`copy.svg`, `save.svg`, `trash.svg`, `settings.svg`)
come from [Lucide](https://lucide.dev).

## 许可证 / License

- Lucide 整体以 **ISC 许可证**发布，全文见同目录 `LICENSE.txt`。
- 其中部分图标源自 [Feather](https://feathericons.com) 项目，这部分同时受
  **MIT 许可证**约束：Copyright (c) 2013-2022 Cole Bemis。

Lucide is distributed under the **ISC License** (see `LICENSE.txt`).
Icons that originate from the Feather project are additionally covered by the
**MIT License**, Copyright (c) 2013-2022 Cole Bemis.

ISC 与 MIT 均为宽松许可证，与本项目自身的 GPLv3 兼容：可以随本项目一起分发，
只需保留上述版权声明与许可声明（即本文件与 `LICENSE.txt`），无需在界面中署名。

Both ISC and MIT are permissive and GPLv3-compatible: the icons may be shipped
with this GPLv3 project as long as the copyright and permission notices above
are retained (this file and `LICENSE.txt`). No in-app attribution is required.

## 使用方式 / How they are used

SVG 在编译期通过 `juce_add_binary_data` 嵌入二进制，运行时由 JUCE 的
`Drawable` 解析为矢量图，再按主题色重新上色（`replaceColour`），
因此在高 DPI 屏幕上依然清晰。

The SVGs are embedded at build time via `juce_add_binary_data`, parsed at
runtime by JUCE's `Drawable` (vector), and recoloured per theme.
