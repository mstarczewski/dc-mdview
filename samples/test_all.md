---
title: Pełny test możliwości Markdown (dc-mdview)
author: Marcin
date: 2026-11-27
encoding: UTF-8 (zażółć gęślą jaźń)
features: [GFM, SVG, PNG, data-URI, Math, Alerts, Footnotes, TOC, SyntaxHighlighting]
---

# Pełny dokument testowy Markdown (`test_all.md`)

Ten plik testuje **wszystkie** elementy składni Markdown, rozszerzenia GFM, grafiki (SVG, PNG, Base64, sieciowe), wzory matematyczne, tabele, przypisy dolne, kolorowanie składni oraz nawigację między dokumentami w **dc-mdview**.

Sprawdź przy okazji skróty: <kbd>Ctrl</kbd>+<kbd>T</kbd> (spis treści), <kbd>Ctrl</kbd>+<kbd>F</kbd> (szukanie), <kbd>Ctrl</kbd>+<kbd>U</kbd> (źródło), <kbd>Ctrl</kbd>+<kbd>±</kbd> (zoom), <kbd>Ctrl</kbd>+<kbd>P</kbd> (druk/PDF), <kbd>F5</kbd> (odśwież), <kbd>Esc</kbd> (zamknij podgląd).

---

## 1. Nagłówki H1–H6 (test hierarchii TOC)

### Nagłówek poziomu 3 (H3)
#### Nagłówek poziomu 4 (H4)
##### Nagłówek poziomu 5 (H5)
###### Nagłówek poziomu 6 (H6 — wyciszony kolor)

---

## 2. Formatowanie tekstu i rozszerzenia inline

- **Pogrubienie (`**bold**`)**, *kursywa (`*italic*`)*, ***pogrubiona kursywa (`***both***`)***
- ~~Przekreślenie (`~~strike~~`)~~, ==wyróżnienie zakreślaczem (`==mark==`)==, ++tekst wstawiony/podkreślony (`++ins++`)++
- Kod inline: `std::vector<int> v{1, 2, 3};` oraz znaki specjalne w kodzie: `<div class="x"> & "test"`
- Indeks górny: $E = mc^2$ oraz składnia md4c: `2^10^` → 2^10^ = 1024, `x^n+1^` → x^n+1^
- Indeks dolny (HTML): H<sub>2</sub>O, CO<sub>2</sub>, log<sub>2</sub>(n)
- Spoiler (zaznacz myszą, aby podejrzeć): ||Tajna odpowiedź to 42||
- Skróty klawiszowe HTML: <kbd>F3</kbd>, <kbd>Ctrl</kbd>+<kbd>Q</kbd>, <kbd>Alt</kbd>+<kbd>←</kbd>
- Polskie znaki i encje: *Zażółć gęślą jaźń — ZAŻÓŁĆ GĘŚLĄ JAŹŃ* &copy; 2026 &mdash; &ndash; &hellip; &euro; &hearts; 🚀 ✅ ⚡
- Twardy podział linii (dwie spacje lub `\` na końcu):  
  Pierwsza linia akapitu,  
  druga linia po `<br>`.

---

## 3. Wszystkie 5 alertów GitHub (Admonitions)

> [!NOTE]
> **Note:** Podstawowa uwaga informacyjna — przydatna jako kontekst, o którym użytkownik powinien pamiętać podczas czytania dokumentacji.

> [!TIP]
> **Tip:** Wskazówka! W trybie `Ctrl+Q` (QuickView) przesuwaj kursor strzałkami po liście plików — przełączanie dokumentu trwa ok. **10 ms**.

> [!IMPORTANT]
> **Important:** Kluczowa informacja wymagana do poprawnego wykonania instrukcji lub zrozumienia architektury.

> [!WARNING]
> **Warning:** Ostrzeżenie o potencjalnym problemie, np. niezgodności wersji albo wyłączonej opcji ładowania obrazków z internetu.

> [!CAUTION]
> **Caution:** Operacja niebezpieczna lub nieodwracalna (np. `rm -rf`, nadpisanie bazy danych bez kopii zapasowej).

---

## 4. Cytaty (zwykłe i zagnieżdżone)

> „Prostota jest szczytem wyrafinowania.”
> — Leonardo da Vinci
>
> > Cytat zagnieżdżony drugiego poziomu z **formatowaniem** i `kodem inline`.
> >
> > > A nawet trzeciego poziomu!

---

## 5. Listy, zagnieżdżenia i listy zadań

### Lista wielopoziomowa (mieszana)
1. Pierwszy punkt listy numerowanej
   - Podpunkt nieuporządkowany A
   - Podpunkt nieuporządkowany B
     1. Zagnieżdżony krok 1
     2. Zagnieżdżony krok 2 z `kodem`
2. Drugi punkt główny
   > Cytat osadzony wewnątrz elementu listy.
3. Trzeci punkt główny

### Lista numerowana od niestandardowego numeru (`42.`)
42. Odpowiedź na Wielkie Pytanie o Życie, Wszechświat i Całą Resztę
43. Kolejny element (powinien mieć numer 43)
44. Ostatni element (44)

### Lista zadań (Task List)
- [x] Natywny podgląd WLX pod Double Commander Qt6 (Wayland)
- [x] Błyskawiczne zamykanie pod `Esc` (bez zamykania głównego okna DC w `Ctrl+Q`)
- [x] Kolorowanie składni przez `KF6::SyntaxHighlighting`
- [x] Obsługa lokalnych SVG, PNG, Base64 i obrazków z sieci
- [ ] Ewentualny renderer wzorów matematycznych do SVG (LaTeX → obrazek)
- [ ] Eksport do samodzielnego pliku HTML

---

## 6. Wzory matematyczne (LaTeX inline i blokowe)

Wzory w tekście (inline):
- Równanie Einsteina: $E = mc^2$
- Wzór na sumę ciągu arytmetycznego: $\sum_{i=1}^{n} i = \frac{n(n+1)}{2}$
- Tożsamość Eulera: $e^{i\pi} + 1 = 0$
- Rozwiązanie równania kwadratowego: $x_{1,2} = \frac{-b \pm \sqrt{b^2 - 4ac}}{2a}$

Wzory blokowe (display math):

$$
\int_{-\infty}^{+\infty} e^{-x^2}\,dx = \sqrt{\pi}
$$

$$
\mathbf{A}\mathbf{x} = \lambda \mathbf{x}, \qquad \det(\mathbf{A} - \lambda \mathbf{I}) = 0
$$

> [!NOTE]
> `QTextBrowser` nie uruchamia JavaScriptu (KaTeX/MathJax), więc wzory `$...$` i `$$...$$` są stylizowane natywnie kursywą w czcionce stałoszerokościowej z akcentem kolorystycznym. Jeśli potrzebujesz graficznego składu wzorów (ułamki piętrowe, całki), można w kolejnym kroku dorzucić opcjonalne renderowanie wzorów do SVG/PNG!

---

## 7. Tabele GFM

### Tabela z wyrównaniem kolumn i zebrą

| Język / Technologia | Typ | Szybkość | Wyrównanie do prawej | Status |
| :--- | :---: | :---: | ---: | :---: |
| **C++20 + Qt6** | Kompilowany | ⚡ Bardzo wysoka | `10 ms` | ✅ Aktywny |
| **Rust** | Kompilowany | ⚡ Bardzo wysoka | `12 ms` | 🟡 Opcja |
| **C# (.NET)** | JIT / NativeAOT | 🟢 Wysoka | `45 ms` | 🔵 Ulubiony |
| **Python** | Interpretowany | 🟡 Średnia | `180 ms` | 🟢 Skrypty |
| **Electron (MarkText)** | Chromium + Node | 🔴 Wolny start | `950 ms` | ⚪ Edytor `F4` |

### Tabela z kodem, linkami i wieloma wierszami

| Skrót | Akcja w `dc-mdview` | Uwagi |
| :--- | :--- | :--- |
| `F3` | Otwórz w Listerze | Zamykane przez `Esc` |
| `Ctrl+Q` | Szybki podgląd (QuickView) | Nie kradnie focusu |
| `Ctrl+T` | Pokaż / ukryj Spis treści (TOC) | Ukrywa się automatycznie w wąskim panelu |
| `Ctrl+F` | Wyszukiwanie na żywo | Podświetla wszystkie trafienia + licznik |
| `Ctrl+U` | Przełącz na źródło Markdown | Z kolorowaniem składni Markdown |
| `Ctrl+P` | Drukuj / Eksportuj do PDF | Systemowy dialog drukowania Qt/KDE |
| `Alt+←` / `Alt+→` | Historia nawigacji | Działa dla linków `.md` oraz `#kotwic` |

---

## 8. Grafiki i obrazy (SVG, PNG, skalowanie, Base64, sieć)

### 8.1. Lokalny diagram wektorowy SVG (HiDPI)
![Przepływ danych w dc-mdview](architecture.svg "Diagram architektury w formacie SVG")

### 8.2. Drugi plik SVG (gradient i typografia)
![Banner SVG dc-mdview](diagram.svg)

### 8.3. Lokalny wykres PNG (wygenerowany w Matplotlib)
![Wykres wydajności i funkcji tłumionej](chart.png "Wykres porównawczy PNG")

### 8.4. Bardzo szeroki obrazek PNG (1600×260 px — test automatycznego skalowania)
Spróbuj zmienić szerokość okna albo przełączyć przycisk **Column** na pasku narzędzi — obrazek powinien płynnie dopasowywać się bez poziomego scrollbara:

![Szeroki baner testowy 1600px](banner_wide.png)

### 8.5. Obrazek osadzony inline jako `data:image/svg+xml;base64,...`
![Inline Base64 Badge](data:image/svg+xml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHdpZHRoPSIyNTAiIGhlaWdodD0iMzYiPjxyZWN0IHdpZHRoPSIyNTAiIGhlaWdodD0iMzYiIHJ4PSI2IiBmaWxsPSIjMWY2ZmViIi8+PHRleHQgeD0iMTI1IiB5PSIyMyIgdGV4dC1hbmNob3I9Im1pZGRsZSIgZmlsbD0iI2ZmZiIgZm9udC1mYW1pbHk9InNhbnMtc2VyaWYiIGZvbnQtc2l6ZT0iMTMiIGZvbnQtd2VpZ2h0PSI3MDAiPkJhc2U2NCBkYXRhOlVSSSBTVkcgd29ya3MhPC90ZXh0Pjwvc3ZnPg==)

### 8.6. Obrazki zdalne (`https://` — ładowane asynchronicznie, kontrolowane przez `Web Img`)
![Qt6](https://img.shields.io/badge/Qt-6.12-41CD52?style=for-the-badge) ![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge) ![Linux](https://img.shields.io/badge/CachyOS-Wayland-8957E5?style=for-the-badge)

### 8.7. Brakujący obrazek (test eleganckiego placeholdera)
![Nieistniejący plik](nieistniejacy_obrazek_test.png)

---

## 9. Bloki kodu z kolorowaniem składni

### C++20
```cpp
#include <concepts>
#include <format>
#include <iostream>
#include <vector>

template <std::floating_point T>
T clamp01(T value) noexcept {
    return value < T{0} ? T{0} : (value > T{1} ? T{1} : value);
}

int main() {
    std::vector<double> samples = {-0.2, 0.42, 1.7};
    for (double x : samples) {
        std::cout << std::format("clamp01({:.2f}) = {:.2f}\n", x, clamp01(x));
    }
}
```

### C# (.NET)
```csharp
using System;
using System.Linq;

namespace FinTeczka.Demo;

public record Transaction(DateOnly Date, string Category, decimal Amount);

public static class Summary
{
    public static decimal TotalByCategory(IEnumerable<Transaction> items, string cat) =>
        items.Where(t => t.Category.Equals(cat, StringComparison.OrdinalIgnoreCase))
             .Sum(t => t.Amount);
}
```

### Rust
```rust
use std::collections::HashMap;

fn word_frequency(text: &str) -> HashMap<&str, usize> {
    let mut map = HashMap::new();
    for word in text.split_whitespace() {
        *map.entry(word).or_insert(0) += 1;
    }
    map
}
```

### Python
```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Benchmark:
    name: str
    cold_ms: float
    warm_ms: float

    def speedup(self) -> float:
        return self.cold_ms / self.warm_ms if self.warm_ms > 0 else float("inf")

b = Benchmark("dc-mdview", cold_ms=195.0, warm_ms=9.5)
print(f"{b.name}: {b.speedup():.1f}x faster warm")
```

### Bash / Shell
```bash
#!/usr/bin/env bash
set -euo pipefail

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
echo "Zainstalowano mdview.wlx!"
```

### SQL
```sql
SELECT
    c.name AS category,
    COUNT(t.id) AS tx_count,
    ROUND(SUM(t.amount), 2) AS total_pln
FROM transactions t
JOIN categories c ON c.id = t.category_id
WHERE t.booked_at >= DATE('now', '-30 days')
GROUP BY c.name
HAVING SUM(t.amount) > 100.0
ORDER BY total_pln DESC;
```

### JSON
```json
{
  "plugin": "dc-mdview",
  "version": "1.0.0",
  "settings": {
    "theme": "auto",
    "zoom": 100,
    "toc": true,
    "remoteImages": true
  }
}
```

### Diff / Patch
```diff
--- a/src/MdViewerWidget.cpp
+++ b/src/MdViewerWidget.cpp
@@ -320,6 +320,7 @@ void MdViewerWidget::setupShortcuts()
     bind(QKeySequence(Qt::ALT | Qt::Key_Left), &MdViewerWidget::navigateBack);
     bind(QKeySequence(Qt::ALT | Qt::Key_Right), &MdViewerWidget::navigateForward);
+    bind(QKeySequence(Qt::Key_Escape), &MdViewerWidget::handleEscape);
 }
```

### Diagram Mermaid (źródło)
```mermaid
flowchart LR
    F3[Double Commander F3] --> WLX[mdview.wlx]
    WLX --> MD4C[md4c GFM]
    MD4C --> KF6[KF6 SyntaxHighlighting]
    KF6 --> QT[Qt6 QTextBrowser]
```

### Zwykły blok tekstu (bez języka)
```
+------------------+       +------------------+
|  Panel lewy DC   | <---> |  Panel prawy DC  |
+------------------+       +------------------+
```

---

## 10. Linki, kotwice i nawigacja między plikami

- **Link zewnętrzny:** [Double Commander na GitHubie](https://github.com/doublecmd/doublecmd)
- **Autolink URL:** https://cachyos.org
- **Autolink e-mail:** test@example.com
- **Skok do kotwicy w tym pliku:** [Wróć do sekcji 3 (Alerty)](#3-wszystkie-5-alertow-github-admonitions) | [Skocz do sekcji 7 (Tabele)](#7-tabele-gfm)
- **Względny link do innego pliku Markdown (otwiera się w tym samym oknie!):** [Otwórz subpage.md](subpage.md)
- **Wikilink (Obsidian-style):** [[subpage]]

---

## 11. Przypisy dolne (Footnotes)

Ten akapit odwołuje się do pierwszego przypisu[^1] oraz drugiego przypisu o własnej nazwie[^arch]. Można też ponownie przywołać ten sam przypis[^1] — na dole dokumentu pojawi się raz, z linkiem powrotnym `↩`.

---

[^1]: Pierwszy przypis dolny z **pogrubieniem**, `kodem` i linkiem powrotnym.
[^arch]: Architektura `dc-mdview` nie używa Chromium, dzięki czemu otwiera się poniżej 15 ms i nie ma problemów z Waylandem.
