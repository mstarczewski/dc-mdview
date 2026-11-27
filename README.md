# dc-mdview

Szybka, natywna wtyczka **WLX (Lister)** dla **Double Commander (Qt6)** na Linuksa (KDE / Wayland / X11), renderująca pliki Markdown pod `F3` oraz w podglądzie `Ctrl+Q`.

Zbudowana w C++20 na **Qt6 (`QTextBrowser`) + `md4c` + `KF6::SyntaxHighlighting`** — bez Chromium/WebEngine, dzięki czemu otwiera się w kilka milisekund i nie ma problemów z Waylandem ani odklejającym się oknem w `Ctrl+Q`.

## Funkcjonalności

- **Pełny GFM i rozszerzenia (`md4c`)**: nagłówki, tabele z wyrównaniem i naprzemiennymi wierszami, listy zadań, alerty GitHub (`[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]`, `[!CAUTION]`), przypisy dolne, YAML front matter, `==wyróżnienie==`, `~~przekreślenie~~`, `^indeks^`, autolinki, wikilinki.
- **Kolorowanie składni** dla kilkuset języków przez systemowe **KDE Frameworks 6 (`KSyntaxHighlighting`)** z motywem GitHub Light / GitHub Dark.
- **Spis treści (TOC)** (`Ctrl+T`) — boczne drzewko nagłówków ze śledzeniem pozycji podczas przewijania.
- **Wyszukiwanie na żywo** (`Ctrl+F`) z podświetlaniem wszystkich trafień, licznikiem oraz integracją z wbudowanym `F7` Double Commandera.
- **Motyw Auto / Jasny / Ciemny** (w trybie Auto podąża za motywem KDE/DC).
- **Lokalne obrazki i SVG** (skalowane do szerokości kolumny, HiDPI) + opcjonalne asynchroniczne ładowanie obrazków z sieci `http(s)://`.
- **Nawigacja po linkach** — skoki do `#kotwic`, otwieranie linkowanych plików `.md` w tym samym oknie z historią Wstecz/Dalej (`Alt+←` / `Alt+→`), linki zewnętrzne w przeglądarce.
- **Podgląd źródła Markdown** (`Ctrl+U`), **Zoom** (`Ctrl+scroll` / `Ctrl+±` / `Ctrl+0`), **kolumna czytania vs pełna szerokość**, **auto-reload** po zapisie pliku, **drukowanie / eksport PDF** (`Ctrl+P`).

## Zależności (Arch / CachyOS)

```bash
sudo pacman -S cmake ninja qt6-base qt6-svg md4c syntax-highlighting
```

## Budowanie

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Gotowa wtyczka powstaje w `build/mdview.wlx`.

Opcjonalna instalacja do katalogu użytkownika:

```bash
cmake --install build
# Instaluje do: ~/.local/lib/doublecmd/wlx/mdview.wlx
```

## Podpięcie w Double Commander

1. Otwórz **Konfiguracja → Opcje → Wtyczki → Wtyczki WLX (Lister)**.
2. Kliknij **Dodaj** i wskaż plik `build/mdview.wlx` (lub `~/.local/lib/doublecmd/wlx/mdview.wlx`).
3. Zatwierdź **OK** — Double Commander automatycznie pobierze regułę wykrywania dla rozszerzeń `.md`, `.markdown`, `.mdown`, `.mkd`, `.mkdn`, `.mdwn`, `.mdtxt`, `.rmd`, `.qmd`.
4. Jeśli masz inne wtyczki ogólne, przesuń `mdview.wlx` wyżej na liście WLX.

## Testowanie bez uruchamiania Double Commandera

```bash
./build/mdview_test samples/showcase.md
```
