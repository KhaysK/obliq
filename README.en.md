<img src="native-rebuild/ui/assets/obliq.png" width="96" alt="The icon of Obliq">

# Obliq

[Русский](README.md) · English

A program that decorates the Windows desktop: live wallpapers, a dock, an island at the top of the screen, widgets, a transparent taskbar and hidden icons. Languages: Russian and English.

Based on [Lume Desktop 1.1.7](https://github.com/HLoongDev/Lumedesktop) (commit `a0435a7`), modified in December 2026. The author's code without changes is kept in the history, commit `0a00c67`: compare with it to see every change.

## Install

1. Open the [latest build](https://github.com/KhaysK/uyut-desktop/releases/tag/sborka-russkaya-versiya) and download `obliq.zip`.
2. Unpack it into an ordinary folder, for example `C:\Obliq`. Not into `Program Files`: the program cannot write there.
3. Run `Obliq.exe`. Windows may warn about an unknown publisher, because the program has no paid signature.

The player for live wallpapers is included.

## Tools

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

## Included wallpapers

They are in "My wallpapers". Live: Northern Lights, Mountains in the Mist, Sunset at Sea, House in the Snow, Waves. Still, 4K: Mountain Sunset, Milky Way, Dunes, Pines in the Mist, Dark Waves, Light Waves. All of them were made for this project.

## Wallpapers from the internet

Free and without an account. Open the "Catalog" tab and choose a site; it opens in a window of the program:

- [MotionBGS](https://motionbgs.com/): live wallpapers, more than 10,000. Use the download button of the site.
- [Wallhaven](https://wallhaven.cc/): pictures. Open a picture and save it with the right mouse button.

What you download goes to "My wallpapers" by itself. The sites belong to other people, the program only shows them. The wallpapers belong to their authors: use them yourself, do not hand them out as your own.

## Wallpapers from Steam

The "Steam" tab shows the live wallpapers you have subscribed to in the Workshop. Steam downloads them by itself; the program reads the files in Steam's folder and changes nothing there.

[Wallpaper Engine](https://store.steampowered.com/app/431960/Wallpaper_Engine/) has to be bought and installed in Steam: without it Steam does not allow the downloads. It does not have to run. Videos, scenes and web pages work; only wallpapers that are programs do not.

Scenes are drawn by a separate program from the [frame-rust](https://github.com/aliumutidiz/frame-rust) project. It stops by itself when a window or a game covers the desktop. The most complex scenes may look slightly different from Wallpaper Engine.

## The "Now playing" wallpaper

It is in "My wallpapers": the cover, the song and bars that follow the sound. It works with any player that Windows knows, such as Spotify or Apple Music. Wallpaper Engine is not needed.

## What differs from Lume

- No Chinese: no texts, fonts, lunar calendar or Chinese services in the interface.
- Hidden icons no longer come back when the mouse moves. A double click on an empty part of the desktop brings them back. The old behaviour can be switched on in the settings.
- The weather knows 6173 cities in 193 countries.
- Lyrics come from the open LRCLIB catalogue. The title and the artist are sent there for the search.
- The program does not install the author's updates, because they would replace this version with the original.

The wallpaper catalogue and the account work through the server of Lume's author.

## Licence

[AGPL-3.0](LICENSE), the same as the original program. Parts by other people are listed in [THIRD-PARTY.md](THIRD-PARTY.md). The Lume name, logo and icon belong to the author of Lume and are not covered by the licence. Obliq has a name and an icon of its own.
