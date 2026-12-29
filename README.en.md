<div align="center">

<img src="native-rebuild/ui/assets/obliq.png" width="96" alt="The icon of Obliq">

# Obliq

**The whole Windows desktop in one style. Free and open source.**

Live wallpapers, a dock, an island at the top of the screen, widgets, and 15 themes that change everything at once.

[**Download for Windows**](https://github.com/KhaysK/obliq/releases/latest/download/Obliq-Setup.exe) · [All versions](https://github.com/KhaysK/obliq/releases) · [Русский](README.md)

![Seven themes one after another: the dock, the widgets and the clock change](docs/en/themes.gif)

</div>

## What it does

- **15 themes.** One click changes the dock, the island, widgets, quick settings and the program's own window.
- **Live wallpapers.** Five are included, and more than 10,000 are on a free site you can open inside the program. Wallpaper Engine wallpapers work too, if you own it.
- **Search on Win+S.** Apps, files, windows, settings. It works out "15% of 8400" and understands "timer 10 tea".
- **Alt+Tab with live pictures of windows.** Hold Alt and type a name.
- **The island.** Music, timers, screenshots, codes from notifications, Claude Code and Codex.
- **Everyday helpers.** Copy text straight from the screen, mute the microphone with one key, text snippets, saved window layouts.
- **Hidden icons stay hidden** and do not pop up when you move the mouse.

English and Russian. No account, no ads.

| Search | Alt+Tab |
|---|---|
| ![Search works out a percentage](docs/en/search.jpg) | ![Windows with pictures](docs/en/alt-tab.jpg) |
| **The island** | **The usual look, no theme** |
| ![The island says Claude Code is waiting](docs/en/island.jpg) | ![Northern lights, clock, weather](docs/en/desktop.jpg) |

## Install

1. Download [`Obliq-Setup.exe`](https://github.com/KhaysK/obliq/releases/latest/download/Obliq-Setup.exe) and run it. No administrator rights are needed.
2. Windows may warn about an unknown publisher: press "More info", then "Run anyway".

**Why Windows warns you.** The program has no paid digital signature, and Windows builds trust in new files from the number of installs. All the code is here, and GitHub builds the program from it: see the [Actions](https://github.com/KhaysK/obliq/actions) tab.

The program finds new versions itself: Settings, About, "Update". Remove it in Windows Settings, under Apps.

<details>
<summary>Without installing</summary>

Download `obliq.zip` from the [latest version](https://github.com/KhaysK/obliq/releases/latest), unpack it into an ordinary folder, for example `C:\Obliq`, and run `Obliq.exe`. Not into `Program Files`: the program cannot write there. Settings and wallpapers are kept in the same folder. If you run the installer later, it finds that folder and installs over it.

</details>

## Themes

Settings → Themes. You can return to the usual look at any time.

| | | |
|---|---|---|
| ![](docs/en/theme-material.jpg)<br>Material: colours from your wallpaper | ![](docs/en/theme-race.jpg)<br>Race | ![](docs/en/theme-tokyo-night.jpg)<br>Tokyo Night |
| ![](docs/en/theme-sakura.jpg)<br>Sakura | ![](docs/en/theme-andrea.jpg)<br>Andrea | ![](docs/en/theme-jan.jpg)<br>Jan |
| ![](docs/en/theme-synth-wave.jpg)<br>Synth Wave | ![](docs/en/theme-edge-runner.jpg)<br>Edge Runner | ![](docs/en/theme-h4ck3r.jpg)<br>H4ck3r |

There are also Caelestia with a frame around the screen, Gruvbox, Catppuccin Mocha, Decay Green, Graphite and Z0mbi3. The themes follow the open projects end-4, Caelestia, HyDE, gh0stzk and RBR Desktop.

## More

<details>
<summary>All the tools</summary>

The page "Tools" under "Desktop styles"; each has a switch of its own.

- **Search, Win+S:** apps, Steam games, files, open windows, Windows settings. It does sums and understands "timer 10 tea" and "dentist tomorrow 3 pm".
- **Windows, Alt+Tab:** live pictures of the windows. Hold Alt and type a name.
- **A screenshot** appears on the island, ready to be dragged into a chat.
- **A code from a notification** is shown on the island; one click copies it.
- **Microphone and camera:** a dot on the island while something uses them.
- **Claude Code and Codex:** the island shows their limits, who is busy, who has finished and who is waiting for you.
- **Microphone, Ctrl+Alt+M:** muted in every app at once. **Text from the screen, Ctrl+Alt+T:** drag over an area and its text is copied.
- **Phrases, workspaces, wallpapers by the time of day, a Formula 1 widget** (data: [jolpica-f1](https://github.com/jolpica/jolpica-f1), not official).
- **Updates** with one button in Settings, About.
- **Control center:** volume of each app, power mode, colour picker.
- **Dock:** drag the picture of a window and the window goes where you let it go. The glass can take a tint from the wallpaper.
- **Widgets:** screen time and GitHub activity.

Notifications, limits and screen time stay on your computer.

</details>

<details>
<summary>Wallpapers: included, from the internet, from Steam</summary>

#### Included wallpapers

They are in "My wallpapers". Live: Northern Lights, Mountains in the Mist, Sunset at Sea, House in the Snow, Waves. Still, 4K: Mountain Sunset, Milky Way, Dunes, Pines in the Mist, Dark Waves, Light Waves. All of them were made for this project.

#### Wallpapers from the internet

Free and without an account. Open the "Catalog" tab and choose a site; it opens in a window of the program:

- [MotionBGS](https://motionbgs.com/): live wallpapers, more than 10,000. Use the download button of the site.
- [Wallhaven](https://wallhaven.cc/): pictures. Open a picture and save it with the right mouse button.

What you download goes to "My wallpapers" by itself. The sites belong to other people, the program only shows them. The wallpapers belong to their authors: use them yourself, do not hand them out as your own.

#### Wallpapers from Steam

The "Steam" tab shows the live wallpapers you have subscribed to in the Workshop. Steam downloads them by itself; the program reads the files in Steam's folder and changes nothing there.

[Wallpaper Engine](https://store.steampowered.com/app/431960/Wallpaper_Engine/) has to be bought and installed in Steam: without it Steam does not allow the downloads. It does not have to run. Videos, scenes and web pages work; only wallpapers that are programs do not.

Scenes are drawn by a separate program from the [frame-rust](https://github.com/aliumutidiz/frame-rust) project. It stops by itself when a window or a game covers the desktop. The most complex scenes may look slightly different from Wallpaper Engine.

#### The "Now playing" wallpaper

It is in "My wallpapers": the cover, the song and bars that follow the sound. It works with any player that Windows knows, such as Spotify or Apple Music. Wallpaper Engine is not needed.

</details>

## Found a bug?

Write in [Issues](https://github.com/KhaysK/obliq/issues), ideally with a screenshot. If you like the program, give it a star: it helps other people find it.

## Where it comes from

This is a reworked [Lume Desktop 1.1.7](https://github.com/HLoongDev/Lumedesktop), commit `a0435a7`. The interface is in English and Russian; themes, search, Alt+Tab, tools, an installer and updates were added, and bugs were fixed. The work has been going on since December 2026 with an AI agent: the ideas, choices and testing are mine, most of the code is its. The author's untouched source is kept in the history, commit `0a00c67`.

The wallpaper catalogue and signing in use the server of the author of Lume Desktop. Song lyrics come from the open catalogue LRCLIB; the title and the artist are sent there to search.

Licence: [AGPL-3.0](LICENSE). Other people's parts are listed in [THIRD-PARTY.md](THIRD-PARTY.md). How to build it: [BUILDING.md](BUILDING.md).
