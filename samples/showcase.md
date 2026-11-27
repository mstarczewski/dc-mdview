---
title: dc-mdview Showcase
author: Marcin
version: 1.0.0
tags: [double-commander, markdown, qt6, linux]
---

# dc-mdview — Szybki podgląd Markdown pod Double Commander

Plugin WLX dla **Double Commander (Qt6)** napisany w C++20 z parserem `md4c` i kolorowaniem składni z **KDE Frameworks 6** (`KSyntaxHighlighting`). Obsługuje `F3`, `Ctrl+Q` oraz automatyczne przeładowanie przy zmianie pliku.

> [!TIP]
> Wciśnij `Ctrl+T`, aby włączyć lub ukryć panel **Spisu treści (TOC)**, `Ctrl+F` do wyszukiwania na żywo oraz `Ctrl+U`, aby przełączyć się na kolorowany kod źródłowy Markdown.

> [!NOTE]
> Zwykłe skróty Listera (`Esc`, `4`, `1`–`3`, `F7`) działają bez zmian — wtyczka ich nie przechwytuje.

> [!WARNING]
> Zdalne obrazki `http(s)://` ładują się asynchronicznie w tle i można je jednym kliknięciem wyłączyć na pasku narzędzi.

## Obsługiwane elementy GFM

- **Pogrubienie**, *kursywa*, ~~przekreślenie~~, ==wyróżnienie tekstu==, indeks górny x^2^ oraz `kod inline`.
- Przypisy dolne z powrotem do miejsca cytowania[^1].
- Autolinki takie jak https://doublecmd.sourceforge.io oraz linki wewnętrzne do sekcji: [skocz do tabeli](#porownanie-silnikow).

### Lista zadań

- [x] Natywny widżet Qt6 (zero problemów z Waylandem)
- [x] Pełny GitHub Flavored Markdown (tabele, alerty, przypisy, tasklisty)
- [x] Kolorowanie składni przez `KF6::SyntaxHighlighting`
- [x] Spis treści, historia nawigacji, zoom, motyw jasny/ciemny, drukowanie/PDF
- [ ] Własne motywy CSS użytkownika (opcjonalny pomysł na przyszłość)

## Porównanie silników

| Cecha | `dc-mdview` (`QTextBrowser`) | `QWebEngineView` | `glow` (TUI) |
| :--- | :---: | :---: | ---: |
| Czas otwarcia (`F3`) | **~5–20 ms** | ~300–800 ms | ~80 ms |
| Wayland + `Ctrl+Q` | Bez zarzutu | Bywają glitche | Terminal |
| Kolorowanie składni | KF6 (300+ języków) | highlight.js | Chroma |
| Lokalne obrazki i SVG | Tak (HiDPI) | Tak | Nie |

## Kolorowanie składni

```cpp
#include <iostream>
#include <vector>

// Szybkie renderowanie bez narzutu Chromium
int main() {
    std::vector<std::string> items = {"md4c", "Qt6", "KF6"};
    for (const auto &name : items) {
        std::cout << "Loaded: " << name << '\n';
    }
    return 0;
}
```

```csharp
public record DocumentStats(int Lines, int Words, double RenderMs);

var stats = new DocumentStats(Lines: 120, Words: 840, RenderMs: 4.2);
Console.WriteLine($"Rendered in {stats.RenderMs:F1} ms");
```

## Lokalne obrazki (SVG / PNG)

![Architektura wtyczki dc-mdview](diagram.svg)

> „Najlepszy podgląd pod `F3` to taki, który otwiera się zanim puścisz klawisz.”

[^1]: Przypisy są automatycznie numerowane i mają dwukierunkowe linki.
