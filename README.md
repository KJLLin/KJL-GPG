# KJL-GPG

> **KJL-GPG** 是基于 [GpgFrontend](https://github.com/saturneric/GpgFrontend)
> 2.1.14（`release/2.1` 分支，GPL-3.0）的二次开发版本，面向 Windows 7 及以上
> 系统，保留 OpenPGP 全部核心能力，并逐步重做界面与中文体验。
>
> 上游项目与作者：Saturneric 及 GpgFrontend 贡献者。本仓库不是上游官方版本，
> 问题请反馈到 [KJLLin/KJL-GPG](https://github.com/KJLLin/KJL-GPG/issues)。

![KJL-GPG](https://img.shields.io/badge/KJL--GPG-2.1.14--kjl.14-blue)
![Platform](https://img.shields.io/badge/platform-Windows%207%2B-lightgrey)
![License](https://img.shields.io/badge/License-GPL--3.0-orange)

## 与原版的差异（当前）

- 应用名、窗口标题、关于页、向导文案改为 **KJL-GPG**。
- 全新 **浅色 / 深色** 双主题设计系统，可在「设置 → 外观 → 界面主题」切换。
- 无边框自绘标题栏：应用图标、标题与最小化/最大化/关闭按钮融入主题，Windows 7 的 Aero 蓝条不再出现。
  如果更想要系统原生窗口边框，可在「设置 → 外观 → 使用系统标题栏」勾选后重启；Windows 7 上该项默认勾选。
- 统一扁平化单色图标、8–12px 圆角卡片、克制的蓝色强调色和更舒展的表格行高。
- 中文覆盖到 GnuPG 的口令框：启动时为 gpg-agent 与 pinentry 同步设置 `LANG`/`LANGUAGE`，口令提示随界面语言切换。
- 默认构建为 **Qt 5.15 / Windows x86_64**，可在 Windows 7 SP1 上运行。
- 便携包内置 **GnuPG 2.4.8**（2.4.x 是最后一代稳定支持 Win7 的 GnuPG）。
- 应用图标由 `tools/make_icon.py` 代码绘制：超椭圆深色底板 + 单色描边环 + 白色钥匙孔，纯平涂、无渐变无发光，可按任意尺寸重渲染。
- 保留 GPL-3.0 许可证与上游版权声明；源码完全公开。

## 界面预览

| 浅色主题 | 深色主题 |
| --- | --- |
| ![浅色主题](resource/screenshots/ui-light.png) | ![深色主题](resource/screenshots/ui-dark.png) |

勾选「使用系统标题栏」后，窗口交还给 Windows 自己的边框与标题栏：

![系统标题栏](resource/screenshots/ui-system-titlebar.png)

「生成密钥」对话框：页签内容在窗口不够高时滚动，底部的引擎版本日志与「生成」按钮始终各占各位：

![生成密钥对话框](resource/screenshots/ui-generate-key.png)

---

# GpgFrontend（上游说明）

![Languages](https://img.shields.io/badge/languages-C%2B%2B%20%7C%20Rust-blue)
![License](https://img.shields.io/badge/License-GPL--3.0-orange)
[![Codacy Badge](https://app.codacy.com/project/badge/Grade/d1750e052a85430a8f1f84e58a0fceda)](https://www.codacy.com/gh/saturneric/GpgFrontend/dashboard?utm_source=github.com&utm_medium=referral&utm_content=saturneric/GpgFrontend&utm_campaign=Badge_Grade)
[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/saturneric/GpgFrontend)

A modern "Enigma" for OpenPGP. It makes encryption, signing, and key management
easier and more trustworthy in everyday privacy workflows.

<img width="100" height="100" align="right" style="position: absolute;right: 0;padding: 12px;top:12px;z-index: 1000;" src="https://image.cdn.bktus.com/i/2024/02/24/248b2e18-a120-692e-e6bc-42ca30be9011.webp" alt="GpgFrontend"/>

**Key Features**

- Easy: Encrypt and sign your texts, files and more.
- Cross-platform: Native support for Windows, macOS and Linux.
- Portable: Run directly from a USB drive and carry your keys.
- Flexible: Manage keys separately through multiple key databases.
- Privacy-focused: Using multiple approaches to enhance safety.

> If you like GpgFrontend, you can give it a ⭐ on GitHub as donation. :)

## Table of Contents

- [GpgFrontend](#gpgfrontend)
  - [Table of Contents](#table-of-contents)
  - [User Manual](#user-manual)
  - [Release Channels](#release-channels)
  - [Supported Languages](#supported-languages)
  - [Modules](#modules)
  - [Contributing \& Bug Reports](#contributing--bug-reports)
    - [For Developers](#for-developers)
  - [Project's Logo](#projects-logo)
  - [Mission and Origins](#mission-and-origins)
  - [Project Maintainer](#project-maintainer)
  - [LICENSES](#licenses)

## User Manual

For detailed instructions on installation, usage, and troubleshooting, please
refer to the [User Manual](https://www.gpgfrontend.bktus.com/overview/glance).
The User Manual is the primary and most up-to-date resource for all users who
want to use GpgFrontend. It provides guidance on basic concepts, common
workflows, and recommended practices for using GpgFrontend effectively.

> The source code for the user manual is maintained in this
> [repository](https://github.com/saturneric/GpgFrontend-Manual.git).

## Release Channels

- **v2.2.0+ (Mainline):** The main branch includes an experimental rPGP engine
  for OpenPGP v6 (RFC 9580), while **GnuPG** remains the default, primary, and
  recommended backend for mature workflows. rPGP-related features are under
  active development and may evolve over time.

- **v2.1.x (Legacy):** The previous GnuPG-only stable series. It remains in
  maintenance mode, focusing on bug fixes and security updates, with no new
  major features or breaking changes planned. It is also the only series that
  can still be built with Qt5; v2.2.x requires Qt6.

## Supported Languages

GpgFrontend currently supports an array of languages including:

- English
- Chinese
- French
- German
- Italian
- Spanish
- Russian

And these translations are contributed by our community: [SHOW](TRANSLATORS)

If you find an error in any of the translations or need to add a new one, we
welcome you to [join our translation
work](https://www.gpgfrontend.bktus.com/appendix/translate-interface).

## Modules

GpgFrontend supports extensive module development, allowing users to customize
their experience and enable only the features they need. Modules can encapsulate
functionality, enabling users to enable or disable features as needed. Users can
refer to existing module code for guidance [Module
Repository](https://github.com/saturneric/GpgFrontend-Modules.git) to reach a
broader audience.

## Contributing & Bug Reports

Contributions, bug reports, and suggestions are welcome. You can [open an
issue](https://github.com/saturneric/GpgFrontend/issues/new) or submit PRs if
you prefer to use GitHub. For anonymous users, Git patches can be delivered by
[mail](mailto:eric@bktus.com). If you don't have a GitHub account or prefer not
to register, you are welcome to communicate with me via email.

[Contributing Guide](https://www.gpgfrontend.bktus.com/appendix/contribute)

### For Developers

Although GpgFrontend's UI looks simple, its architecture is not trivial,
especially for developers unfamiliar with C++, Qt, asynchronous workflows, and
multithreading. An [AI-assisted
Wiki](https://deepwiki.com/saturneric/GpgFrontend) is available based on
source-code analysis. It can be helpful for navigation and high-level
understanding, but it may not be fully accurate in all implementation details.
Please use it together with the source code rather than as a replacement for it.

For setting up the development environment, please refer to the [Development
Environment Setup Guide](https://gpgfrontend.bktus.com/appendix/setup-dev-env).

## Project's Logo

<img width="256" height="256" src="https://image.cdn.bktus.com/i/2024/02/24/f3f2f26a-96b4-65eb-960f-7ac3397a0a40.webp" alt="Logo"/>

## Mission and Origins

GpgFrontend inherits the codebase from the discontinued but easy-to-use
**[gpg4usb](https://git.bktus.com/gpgfrontend/gpg4usb/)**. As described in my
blog post _["The Past and Present of GpgFrontend: My Journey with an Open-Source
Encryption Tool"](https://blog.bktus.com/en/archives/u8hywl/)_, the project
began with a simple question:

> "What if everyone could have a small, reliable, and secure 'crypto machine'. A
> tool that makes encryption as tangible and trustworthy as turning a key in a
> lock?"

## Project Maintainer

[@Saturneric](https://github.com/saturneric)

You can refer to [HERE](https://www.gpgfrontend.bktus.com/overview/contact) for
my contact details.

## LICENSES

GpgFrontend itself is licensed under the [GPLv3](COPYING).

[![FOSSA Status](https://app.fossa.com/api/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend.svg?type=large)](https://app.fossa.com/projects/git%2Bgithub.com%2Fsaturneric%2FGpgFrontend?ref=badge_large)
