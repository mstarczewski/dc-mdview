# dc-mdview

[![Build Status](https://github.com/mstarczewski/dc-mdview/actions/workflows/ci.yml/badge.svg)](https://github.com/mstarczewski/dc-mdview/actions/workflows/ci.yml)
[![Latest Release](https://img.shields.io/github/v/release/mstarczewski/dc-mdview?include_prereleases&label=Release)](https://github.com/mstarczewski/dc-mdview/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/mstarczewski/dc-mdview/total?label=Downloads)](https://github.com/mstarczewski/dc-mdview/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

[![Linux](https://img.shields.io/badge/Linux-Qt6%20%7C%20Wayland%20%26%20X11-success?logo=linux&logoColor=white)](#installation)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](#building-from-source)
[![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt&logoColor=white)](#requirements)
[![KDE Frameworks 6](https://img.shields.io/badge/KF6-SyntaxHighlighting-1D99F3?logo=kde&logoColor=white)](#requirements)

Fast, native **WLX (Lister)** Markdown preview plugin for **Double Commander (Qt6)** on Linux — built as an instant, MDView-style viewer under `F3` and QuickView (`Ctrl+Q`), without Chromium/WebEngine startup overhead or Wayland layout glitches.

---

## Screenshots

### Dark Theme (with TOC)
![dc-mdview Dark Theme](docs/preview-dark.png)

### Light Theme (with Math & GFM Tables)
![dc-mdview Light Theme](docs/preview-light.png)

---

## Features

- **Instant startup (~10 ms warm):** Native `Qt6::Widgets` (`QTextBrowser`) + `md4c` C parser — no Electron, no Chromium subprocesses, smooth `Ctrl+Q` file-by-file previewing.
- **Native Wayland & KDE Plasma 6 support:** Zero detached-window glitches in `Ctrl+Q` and clean `QPalette` isolation.
- **GitHub Flavored Markdown & extensions (`md4c`):**
  - Headings `H1`–`H6` with GitHub-compatible anchors (including diacritic-tolerant `#anchor` jumps)
  - Tables with column alignment & zebra striping
  - Task lists (`[x]` / `[ ]`), nested blockquotes, custom-start ordered lists
  - GitHub alerts: `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]`, `[!CAUTION]`
  - Footnotes with bidirectional jump & return (`↩`)
  - YAML front matter highlighting, `==highlight==`, `~~strikethrough~~`, `++insert++`, `^superscript^`, `~subscript~`, `||spoiler||`, `<kbd>`
- **Syntax highlighting for 300+ languages:** Powered by system **KDE Frameworks 6 (`KSyntaxHighlighting`)** with GitHub Light / GitHub Dark themes.
- **Native LaTeX math renderer (pure C++, zero JS):** Inline `$...$` and centered display `$$...$$` formulas with superscripts/subscripts, fractions, square roots, integrals, sums, and Greek symbols.
- **Images & graphics:** Local PNG/JPG/WebP/GIF, crisp HiDPI **SVG** (`Qt6::Svg`), automatic downscaling to reading column width, inline `data:` URIs, and toggleable asynchronous `http(s)://` remote image loading.
- **Rich viewer UX:**
  - Collapsible **Table of Contents (TOC)** sidebar with active-section tracking
  - Live **Find bar** (`Ctrl+F`) with match highlighting & count, plus Double Commander's `F7` (`ListSearchText`)
  - **Raw Markdown source toggle** (`Ctrl+U`)
  - **Theme switcher** (`Auto` / `Light` / `Dark`), **Zoom** (`Ctrl+Wheel`, `Ctrl+±`, `Ctrl+0`), **Centered reading column vs Full width**
  - **In-viewer link navigation** for relative `.md` links & `[[wikilinks]]` with Back/Forward history (`Alt+←` / `Alt+→`)
  - **Live auto-reload** on file save (`QFileSystemWatcher` + `F5`)
  - **Print / Export PDF** (`Ctrl+P` and DC `ListPrint`)

---

## Keyboard Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `Esc` | Close Find bar (if open), otherwise close `F3` Lister window (safe in `Ctrl+Q`) |
| `PgUp` / `PgDn` / `Space` | Scroll page up / down |
| `↑` / `↓` / `Home` / `End` | Scroll lines / jump to top or bottom |
| `Ctrl+F` | Open live Find bar |
| `Ctrl+T` | Toggle Table of Contents (TOC) sidebar |
| `Ctrl+U` | Toggle raw Markdown source view |
| `Ctrl++` / `Ctrl+-` / `Ctrl+0` / `Ctrl+Wheel` | Zoom in / out / reset |
| `Alt+←` / `Alt+→` | Navigate Back / Forward across `.md` links & anchors |
| `Ctrl+P` | Print / Export to PDF |
| `F5` | Reload file from disk |

---

## Requirements

This plugin targets **Double Commander built with Qt6** (`x86_64-Linux-qt6`) on Linux.

### Arch Linux / CachyOS / EndeavourOS / Manjaro
```bash
sudo pacman -S cmake ninja qt6-base qt6-svg md4c syntax-highlighting
```

### Fedora
```bash
sudo dnf install cmake ninja-build gcc-c++ qt6-qtbase-devel qt6-qtsvg-devel md4c-devel kf6-syntax-highlighting-devel
```

### Debian / Ubuntu (24.04+)
```bash
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-svg-dev libmd4c-dev libkf6syntaxhighlighting-dev
```
*(Note: GitHub alerts, footnotes, `==highlight==`, and `^sup^`/`~sub~` require `md4c >= 0.6.0`; on older `md4c 0.5.x`, core GFM builds and works automatically.)*

---

## Building from Source

```bash
git clone https://github.com/mstarczewski/dc-mdview.git
cd dc-mdview
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The compiled plugin is created at `build/mdview.wlx`.

Optional install to user directory (`~/.local/lib/doublecmd/wlx/mdview.wlx`):
```bash
cmake --install build
```

---

## Installation in Double Commander

1. Open **Configuration → Options → Plugins → Plugins WLX (Lister)**.
2. Click **Add** and select `mdview.wlx` (from a [GitHub Release](https://github.com/mstarczewski/dc-mdview/releases), `build/mdview.wlx`, or `~/.local/lib/doublecmd/wlx/mdview.wlx`).
3. Click **OK** — Double Commander automatically imports the detect string for `.md`, `.markdown`, `.mdown`, `.mkd`, `.mkdn`, `.mdwn`, `.mdtxt`, `.rmd`, `.qmd`.
4. If you previously mapped an external `View` command for `.md` in **Configuration → File Associations** (e.g., `glow`), remove that `View` action so `F3` uses the internal Lister.
5. Restart Double Commander if updating an already-loaded plugin.

---

## Testing Standalone

You can preview any Markdown file or run the automated WLX/UX test suite without launching Double Commander:

```bash
./build/mdview_test samples/test_all.md
QT_QPA_PLATFORM=offscreen ./build/mdview_test samples/test_all.md --test-esc
```

---

## License

Licensed under the [MIT License](LICENSE).
