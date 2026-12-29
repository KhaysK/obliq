# Чужой код и материалы

Программа целиком распространяется по AGPL-3.0 (файл `LICENSE`), как и исходная Lume Desktop.
Части ниже используются по своим лицензиям. Полные тексты лежат рядом с кодом: `licenses/`, `LICENSE`, `*NOTICE*`, `*SOURCES*`.

## GPL и AGPL

| Что | Лицензия | Где |
|---|---|---|
| Lume Desktop 1.1.7 | AGPL-3.0 | весь проект, <https://github.com/HLoongDev/Lumedesktop> |
| Folia Major (chthollyphile/folia-major) | AGPL-3.0 | `platform/windows/music_online_provider.cpp`, `platform/windows/music_providers/` |
| TranslucentTB 2026.2 | GPL-3.0 | `vendor/taskbar-runtime/2026.1/`, исходный коммит `d4636e439865df0a1a1419db408e055740ce5c74`, правки в `lume-taskbar-core.patch` |
| mpv с FFmpeg и libplacebo | GPL-2.0+ и LGPL | только в готовом архиве, `wallpaper-runtime/mpv.exe`. Отдельная программа, сборка [shinchiro/mpv-winbuild-cmake](https://github.com/shinchiro/mpv-winbuild-cmake/releases/tag/20261210) 20261210, коммит mpv `afd386480c`. Исходный код: <https://github.com/mpv-player/mpv>, <https://ffmpeg.org>, <https://code.videolan.org/videolan/libplacebo> |
| frame-rust 3.3.0 | GPL-3.0 | только в готовом архиве, `wallpaper-runtime/scenes/frame-tools.exe`. Отдельная программа, готовый файл автора без изменений. Исходный код: <https://github.com/aliumutidiz/frame-rust/tree/v3.3.0>. Описание обоев «Сейчас играет» в `wallpapers/now-playing/` взято оттуда же |
| Smooth 0.5.0 | GPL-3.0 | логика инструментов переписана с Rust на C++ в декабре 2026 года: `core/tools/`, `platform/windows/tools/`, `apps/shell/tools_session.cpp`. Исходный код: <https://github.com/fursonek/smooth>, коммит `54532c4` |
| Данные jolpica-f1 | CC BY-NC-SA 4.0 | виджет Формулы 1 загружает их с <https://api.jolpi.ca>, в программу они не входят |
| Меню, выбор цвета и положения виджетов | GPL | `platform/windows/widget_ui/` |

## MIT, ISC, Apache и другие свободные

| Что | Лицензия | Где |
|---|---|---|
| Lucide, Feather | ISC, MIT | значки интерфейса |
| Tiptap, ProseMirror, marked, linkifyjs, orderedmap, rope-sequence, w3c-keyname, commander | MIT | `ui/vendor/notes-editor/` |
| KaTeX | MIT | `ui/vendor/notes-math/` |
| nlohmann/json | MIT | `vendor/nlohmann/` |
| miniz 3.0.2 | MIT | `vendor/miniz/` |
| dr_flac | Public Domain или MIT-0 | `vendor/dr-flac/` |
| @neteasecloudmusicapienhanced/api 4.41.1 | MIT | `platform/windows/music_providers/netease_playback.cpp` |
| ybouane/liquidglass, iyinchao/liquid-glass-studio | MIT | `platform/windows/material/` |
| macos-minimize-animation (мод Windhawk) | MIT | `platform/windows/minimize_animation/` |

## Темы

Цвета, скругления и формы взяты из готовых тем, код рисования в этой программе свой. Картинок и обоев из этих тем здесь нет.

| Тема | Откуда | Лицензия |
|---|---|---|
| Material | [end-4/dots-hyprland](https://github.com/end-4/dots-hyprland) | GPL-3.0 |
| Caelestia | [caelestia-dots/shell](https://github.com/caelestia-dots/shell) | GPL-3.0 |
| Гонка | [Sjengstah/rbr-desktop](https://github.com/Sjengstah/rbr-desktop), без названий и знаков команды | GPL-3.0-or-later |
| Tokyo Night, Edge Runner, Gruvbox, Catppuccin Mocha, Decay Green, Synth Wave, Graphite, Sakura | [HyDE](https://github.com/prasanthrangan/hyprdots), [hyde-themes](https://github.com/prasanthrangan/hyde-themes) | GPL-3.0 |
| Andrea, Z0mbi3, Jan, H4ck3r | [gh0stzk/dotfiles](https://github.com/gh0stzk/dotfiles) | GPL-3.0 |

## Данные

| Что | Лицензия |
|---|---|
| Города: GeoNames, <https://www.geonames.org> | CC BY 4.0 |
| Русские названия городов: Natural Earth | общественное достояние |
| Прогноз: MET Norway, <https://api.met.no> | CC BY 4.0 |
| Тексты песен: LRCLIB, <https://lrclib.net> | запрашиваются по названию и исполнителю, в программе не хранятся |

## Картинки и шрифты

| Что | Лицензия |
|---|---|
| Обои в папке `wallpapers` | нарисованы для этого проекта программой `wallpapers/source/wallpapers.c`, AGPL-3.0 |
| Font Awesome Free 7.1.0 | CC BY 4.0 |
| Шрифты Allura, Quicksand | SIL OFL 1.1 |
| Шрифты тем: Google Sans, Sofia Sans Condensed, Rubik, JetBrains Mono (уменьшены и переименованы в Obliq Material, Obliq Race, Obliq Race Text, Obliq Mono) | SIL OFL 1.1, тексты в `ui/assets/fonts/themes` |
| Шрифты GeosansLight, Ruthligos, Anurati, Futurist Fixed-width и раскладки часов Welfare, Mond, Inside Dream | принадлежат своим авторам, в AGPL не входят. Перед публикацией для других проверьте их условия |
| Название, логотип и значок Lume | принадлежат автору Lume, в AGPL не входят. В этой программе вместо них свой значок (`native-rebuild/packaging/obliq.svg`) |

## Microsoft

| Что | Условия |
|---|---|
| WebView2 SDK | лицензия Microsoft WebView2 SDK |
| Библиотеки Visual C++ | `vendor/taskbar-runtime/`, `MSVC-RUNTIME-LICENSE.docx` |
| Microsoft.VCLibs.140.00 и Microsoft.UI.Xaml.2.8 | пакеты с подписью Microsoft, `FRAMEWORKS-SOURCES.md`, `WINUI-LICENSE.txt` |
