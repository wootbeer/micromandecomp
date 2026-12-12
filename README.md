# MicroMan Decomp and Port

A decompile of **The Adventures of MicroMan, Adventure 1: Crazy Computers** (Brian L. Goble, 1993,
Windows 3.1) into C, and a port of it to Windows 10/11, Linux, the Steam Deck and Android.

Unofficial fan project, not affiliated with the author. **No game files are included.** You need
your own copy of the game to play.

Optimized for retro handhelds but works with touch too.

## Features
- **Runs natively** on Windows, Linux, Steam Deck and Android, no Windows 3.1 needed
- **Gamepad support** with remappable keys and buttons, plus touch controls on phones
- **Save states** (quick save and load), with an autosave on Android
- **Rewind** and **fast-forward**
- **Screen filters** (Scanlines, CRT, LCD), sharp or smooth scaling, full screen
- **Music with nothing to install**: an emulated OPL3 (Sound Blaster) plays the MIDI, or use your own SoundFont
- **Cheat keys** from the original, which had no way to turn them on

## Download
Get the latest version from [Releases](https://github.com/wootbeer/micromandecomp/releases).
On Android, [Obtainium](https://github.com/ImranR98/Obtainium) can keep it updated: add
`https://github.com/wootbeer/micromandecomp`.

## Steam Deck and Linux
Use the `linux-x64` download. It needs nothing installed on SteamOS or any Linux from 2019 on.
1. In Desktop Mode, extract it and copy the game files into its `gamefiles` folder.
2. Add `microman` to Steam with "Add a Non-Steam Game". No Proton or compatibility tool is needed.
3. In Game Mode it starts full screen, and the Deck's controls work as a gamepad.

## Game Files
You need MicroMan version 1.5a. Copy these into the `gamefiles` folder next to the program:

| File | SHA-1 |
|---|---|
| MICRO1.EXE | `726aca99ef7788fc212bd5124a733c1cb499ea60` |
| MICRO1.IMG | `94b16af49199235c9c32dbd878b1cb74d3adf9cb` |
| MICRO1.RMP | `5453cf459d80d9ff5d8dfeff0ffceabda3c3d57f` |
| MICRO1.PG1 | `515e6dff5f389b762523b526e1a7455da4a10534` |
| MICRO1.PG2 | `53de8acab61273966457052c08675642e76fc1c0` |
| MICRO1.M01 | `579247742966c17bd10cfb35033e8e40c6fa2fca` |
| MICRO1.M02 | `c5af752c9a9d5bbfdec4f5466c1825bc2789c884` |
| MICRO1.M03 | `409615ba68a9d68dc80001ad8fa5cdd69791bf76` |
| MICRO1.M04 | `d6511b0af2332f74420a8ce8ac8e61e48b467c5e` |
| MICRO1.WAV | `21b0a31412c049b2d87c96f8d6e2a44f0a561d91` |

Bring `MICRO1.GSF` and `MICRO1.INI` too if you want to keep your saved games and settings.

On Android, start the app and pick your MicroMan zip or files when it asks. To change them later,
long-press the app icon and choose "Change game files".

## Controls
| | Keyboard | Gamepad |
|---|---|---|
| Move, climb | Arrow keys | D-pad, left stick |
| Jump | Space | A, LB |
| Fire | Insert, Z | B, X, RB |
| Pause | P | Start |
| Menu | F10, Esc | Back / Select |
| Fast-forward (hold) | F | RT |
| Rewind (hold) | R | LT |
| Quick save, quick load | F5, F7 | R3, L3 |
| Full screen | F11, Alt+Enter | |
| Port settings | F9 | Port menu |

Keys and buttons can be changed in Port Settings. On a touch screen there's a d-pad at the bottom
left, jump and fire at the bottom right and the menu at the top right. Android's Back button is Esc.

## Port Settings
F9, or the Port menu.
- **Display**: window or full screen, picture size, sharp or smooth pixels, screen filter, wide
  screen sides, and the original's white border (off by default)
- **Sound**: master, music and effects volume
- **Game**: fast-forward speed, rewind, cheat keys (1 to 5 give power-ups, 6 refills energy)
- **Keyboard** and **Gamepad**: remap controls

## Saves
- Quick saves are `micro1.st0` next to your saves, and last between sessions.
- On Android the game also autosaves when the app goes to the background (Port > Load Autosave).
- On 32-bit Android, quick saves only last until the app is closed. Use the game's own save for
  progress you want to keep.
- A quick save only loads in the same version of the port. The game's own saves always work.

Saves and settings go in the game folder. If it can't be written to, they go in
`%APPDATA%\MicroMan` on Windows or `~/.local/share/MicroMan` on Linux. `microman.log` is there too.

## Command Line
```
microman [--fullscreen | --window] [--saves FOLDER] [--soundfont FILE.sf2] [game folder]
```

## Music
The songs are MIDI files, played on an emulated OPL3 chip with the DMXOPL instruments, like a
Sound Blaster from 1993. To use a SoundFont instead, put a `.sf2` with the game files
(`soundfont.sf2`) or use `--soundfont`.

## Building
See [BUILDING.md](BUILDING.md).

## Decomp
The C follows the original EXE function by function, in the same order, each marked with its
address. The original's bugs are kept. See [docs/DECOMP.md](docs/DECOMP.md) for the tools and
progress, and [docs/MATCHING.md](docs/MATCHING.md) for the byte-matching build.

## Issues and Limitations
Known:
- Beta. Tested on Windows 10, Linux and Android (Retroid Pocket 6, phones).

Else:
- Please see the "Issues" section in GitHub.

## Credits
- Brian L. Goble, for the original game
- [SDL2](https://libsdl.org/): window, input and sound
- [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles: the OPL3 chip
- [ymfmidi](https://github.com/devinacker/ymfmidi) by Devin Acker: MIDI on the OPL3
- [DMXOPL](https://github.com/sneakernets/DMXOPL) by sneakernets: the OPL3 instruments
- [TinySoundFont](https://github.com/schellingb/TinySoundFont) by Bernhard Schelling: SoundFont playback
- [Spleen](https://github.com/fcambus/spleen) by Frederic Cambus: the menu font

Their licenses are in [licenses/](licenses).

## License
The project's own code is GPL-3.0; see [COPYING](COPYING). The game itself remains the property
of its rights holders.
