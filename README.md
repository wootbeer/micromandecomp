MicroMan Decomp
===============

A decompile of **The Adventures of MicroMan, Adventure 1: Crazy Computers** (Brian L. Goble, 1993-1995,
Windows 3.1) into readable C, and a port of it to modern systems: Windows 10/11, Linux, the Steam Deck,
and Android.

This is an unofficial fan project, not affiliated with the author. No game files are included.
You need your own copy of the game to play.

Status
------

**Playable.** The whole of MICRO1.EXE is in C and runs on SDL2: the title pages, the demo, the game,
menus, dialogs, saves, sound effects and music. See [docs/PLAN.md](docs/PLAN.md) for the road map and
[docs/NOTES.md](docs/NOTES.md) for how the original is put together.

| Part | Where | Status |
|---|---|---|
| Analysis tools (NE reader, disassembler, resources) | `decomp/tools/` | done |
| Function map, 214 functions | `decomp/functions.txt` | done |
| WAP engine (segment 1) in C | `src/wap/` | done |
| Game (segment 2) in C | `src/game/` | done |
| Names for functions, globals and fields | [docs/NAMES.md](docs/NAMES.md) | done, a few unknown |
| Windows 3.1 layer on SDL2 | `src/sys/` | done |
| Windows, Linux, Steam Deck builds | `CMakeLists.txt` | done |
| Android | `android/` | done |
| Modern features: remapping, save states, rewind, fast-forward, screen effects | `src/sys/` | done |

The C keeps the original's structure: one C function for each function of the EXE, in the same order,
each marked with its address (`/* 1:179A */`), and the structures note each field's offset in the
original. Functions, globals and fields have real names (`JumpBossProc`, `g_timerMs`,
`spr->draw_flags`); the few still named by their offset are unknown, or mean different things for
different sprites. The original's bugs are kept and commented.

Building
--------

Needs CMake 3.16+ and a C and C++ compiler (C++ only for the music chip). SDL2 is used from the
system if CMake finds it; otherwise it is downloaded and built in. `-DMICROMAN_BUNDLE_SDL2=ON`
always builds it in (the downloadable builds do), and `-DMICROMAN_TESTS=ON` adds the tests (`ctest`).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

- **Windows**: Visual Studio 2019+ (open the folder, or the commands above), or MinGW.
  To cross-build the exe on Linux: `cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64.cmake`.
  Both link the C run-time in, so `microman.exe` needs no Visual C++ Redistributable or MinGW DLLs:
  only Windows' own DLLs (Windows 7 and later).
- **Linux**: `sudo apt install build-essential cmake libsdl2-dev` (or your distro's), then the above.
- **Steam Deck** and Linux builds to hand out: build in the Steam Runtime (what Steam runs games in),
  so the program runs on SteamOS and on any distro with glibc 2.31 or later (2020 on):
  ```
  docker run --rm -v "$PWD":/src -w /src registry.gitlab.steamos.cloud/steamrt/sniper/sdk \
    sh -c 'cmake -S . -B build-deck -DCMAKE_BUILD_TYPE=Release -DMICROMAN_BUNDLE_SDL2=ON && cmake --build build-deck'
  ```
  With SDL2 built in, `microman` needs only the C library; SDL loads X11, Wayland, PipeWire,
  PulseAudio or ALSA itself, whichever the system has. Copy `microman` and the game files to the
  Deck and add it to Steam as a non-Steam game (Steam's Linux Runtime compatibility tool is not
  needed). On the Deck it starts full screen, and the controls are set up for its buttons.
- **Android** (5.0 and later): `cd android`, then `./gradlew assembleRelease` (needs the Android SDK
  with NDK 26.3 and CMake 3.22.1; Android Studio installs them if you open the `android` folder).
  The APK is `android/app/build/outputs/apk/release/app-release.apk`. On first start the asset
  picker asks for your MicroMan zip, the MICRO1 files, or their folder (folders under it and zips
  in it are searched too), or share the zip to the app from a file manager. On devices with no
  folder picker (Android TV) you can type the folder's path instead. The files are copied in with
  a progress bar; after that the app starts straight into the game. To pick other files later,
  long-press the app's icon and choose "Change game files". Touch the screen for
  the on-screen controls, or use a gamepad or keyboard. Handhelds with built-in controls (Retroid
  Pocket, AYN Odin, Anbernic and the like) work as gamepads, the setup screen included (d-pad and A).
  Nothing else needs installing: SDL2 and the C++ library are in the APK, which runs on 32- and
  64-bit ARM and x86-64, and on devices with 16 KB memory pages.

Every push is built for Linux, Windows and Android by GitHub Actions
(`.github/workflows/build.yml`); the programs are under the run's Artifacts. Ready-made downloads are
on the [Releases](https://github.com/wootbeer/micromandecomp/releases) page; on Android, Obtainium
can follow them for updates. How a release is made: [docs/RELEASING.md](docs/RELEASING.md).

Playing
-------

Put the game files in a `gamefiles` folder next to the program (or give their folder on the command
line, or set `MICROMAN_DIR`), and run `microman`.

```
microman [--fullscreen | --window] [--saves FOLDER] [--soundfont FILE.sf2] [game folder]
```

| | Keyboard | Gamepad |
|---|---|---|
| Move, climb | arrow keys, numeric keypad | d-pad, left stick |
| Jump | Space | A, LB |
| Fire | Insert, Z, keypad 0 | B, X, RB |
| Pause | P, Pause, Ctrl+P | Start |
| Menu bar | F10, Esc or right-click | Back / Select (View on the Deck), Guide |
| Fast-forward (hold) | F | RT |
| Rewind (hold) | R | LT |
| Quick save, quick load | F5, F7 | R3, L3 (stick clicks) |
| Full screen | F11 or Alt+Enter | |
| Port settings | F9, or Display > Port Settings | Back, then Display > Port Settings |

All but the last three can be changed in Port Settings (the Keyboard and Gamepad pages: two keys or
buttons for each). On a touch screen (Android, or any touch screen once you touch it) there is a d-pad
at the bottom left (or touch anywhere on the left half), jump and fire at the bottom right, and the
menu at the top right; in menus and dialogs you tap. Android's Back is Esc.

The menus have the original's shortcuts (Ctrl+N new game, Ctrl+L restore, ...). In menus and dialogs
the gamepad's d-pad moves, A chooses and B cancels.

Gamepads: any SDL knows (Xbox, PlayStation, Switch, 8BitDo, the Steam Deck, Android handhelds' built-in
controls, and the hundreds in SDL's list) can be plugged in or out while playing; one that goes away
lets go of its buttons. For one SDL doesn't know, put a `gamecontrollerdb.txt`
([community list](https://github.com/mdqinc/SDL_GameControllerDB)) with the game files, or set
`SDL_GAMECONTROLLERCONFIG`. Until then a joystick without a known layout still works: its hat or
first stick moves, buttons 1 and 4 (counting from 1) jump, 2 and 3 fire, 5 and 6 are the shoulders,
and the others open the menu.

**Port Settings** (F9, or the Port menu) has six pages; Tab, or RB and LB, changes page.

- Display: window or full screen; the picture's size (fit the window, whole multiples, or fill it);
  sharp or smooth pixels; a screen effect (scanlines, a CRT's stripes and dark corners, an LCD's
  grid); and what fills the sides of a screen wider than the picture (black, or the picture blurred); and
  whether to keep the white border around the play area that the original's window had (off by
  default).
  The game's rooms are one screen each, the size of its window, so there is no more of a room to
  show on a wide screen.
- Sound: the volume of everything, the music and the effects.
- Game: fast-forward speed (2x to 8x), rewind on or off, and the original's cheat keys.
- Keyboard and Gamepad: what each key and button does. Enter (or A) on a box waits for the key or
  button to put there; Backspace clears it.
- About: the port's version and credits.

**Save states**: quick save (F5, or R3 on a gamepad) keeps the whole game as it is, anywhere, and
quick load (F7, or L3) puts it back, also after the program has been closed: the state is in
`micro1.st0` next to the saves. Both are also in the Port menu (the menu button on a
touch screen, Back or Select on a gamepad). On a phone or handheld the game is also saved by
itself when the app goes to the background, in its own slot (`micro1.st9`): Game > Load Autosave
puts it back, as Android may close an app in the background without warning. A state file only
loads in the same build of the program it was saved with. The game's own Save, on the save disks,
is separate and stays as it was.

On 32-bit Android (older phones, many TV boxes) quick saves last only until the app is closed
(the game says "Saved until the app closes") and there is no autosave: use the game's own save
disks for progress you want to keep. 64-bit devices (most phones of recent years, the Retroid
Pocket) keep quick saves between sessions.

**Rewind**: hold R (or LT) to go back in time, up to 30 seconds, then let go to play on from there.
**Fast-forward**: hold F (or RT). The game's own speed setting (Game > Set Speed) is unchanged; the
game runs at the original's 18 frames a second, as its animation and timing are made for it.

**Cheat keys**: the original's cheat mode, whose code is in the game though nothing in it turns it
on. With it on, while playing: 1 to 5 give the five power-ups, 6 full energy.

Music: the songs are General MIDI files. The port plays them on an emulated OPL3, the Yamaha FM chip
of the Sound Blaster 16 and most sound cards of 1993, with the DMXOPL instrument bank. Both are built
into the program, so the music works with nothing to download or install. To use a SoundFont
instead, put a General MIDI `.sf2` next to the game files (`soundfont.sf2`, `GeneralUser GS.sf2`,
`FluidR3_GM.sf2`) or name one with `--soundfont`.

Settings and saves (`micro1.ini`, `micro1.gsf`) go in the game folder, or the `--saves` folder.
If the game folder can't be written to (a CD, Program Files, a read-only mount), they go in your
user data folder instead: `%APPDATA%\MicroMan` on Windows, `~/.local/share/MicroMan` on Linux.
`microman.log` there says what the port found and did.

Files: the game's own paths are DOS ones (`C:\WINDOWS\MICRO1.INI`); the port keeps only the file
name and looks for it in the game folder in any letter case, so `micro1.exe`, `Micro1.Img` and
`MICRO1.RMP` all work on Linux, whose file names are case-sensitive, as does a folder named
`GameFiles` or `GAMEFILES`. Folder names with any characters (accents, Chinese, Cyrillic) work on
Windows as well as Linux, spaces included.

Built in
--------

The program includes these, under their own licenses (all allow use in a free or commercial program;
the texts are in [licenses/](licenses)):

| What | Used for | License |
|---|---|---|
| [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles | the OPL3 FM chip | BSD 3-clause |
| [ymfmidi](https://github.com/devinacker/ymfmidi) by Devin Acker | playing MIDI on it | BSD 3-clause |
| [DMXOPL](https://github.com/sneakernets/DMXOPL) by sneakernets | the General MIDI FM instruments | MIT |
| [TinySoundFont](https://github.com/schellingb/TinySoundFont) by Bernhard Schelling | SoundFonts, MIDI files | MIT |
| [Spleen](https://github.com/fcambus/spleen) by Frederic Cambus | the menu and dialog font | BSD 2-clause |
| [SDL2](https://libsdl.org/) | window, input, audio; its Java part in the Android app | zlib |

Game Files
----------

The game is version **1.5a** (the EXE calls itself v1.5). Copy these from your MicroMan folder into
`gamefiles/` (or point `MICROMAN_DIR` at them):

| File | SHA-1 | Needed |
|---|---|---|
| MICRO1.EXE | `726aca99ef7788fc212bd5124a733c1cb499ea60` | yes (sounds, texts, menus) |
| MICRO1.IMG | `94b16af49199235c9c32dbd878b1cb74d3adf9cb` | yes |
| MICRO1.RMP | `5453cf459d80d9ff5d8dfeff0ffceabda3c3d57f` | yes |
| MICRO1.PG1 | `515e6dff5f389b762523b526e1a7455da4a10534` | yes |
| MICRO1.PG2 | `53de8acab61273966457052c08675642e76fc1c0` | yes |
| MICRO1.M01 | `579247742966c17bd10cfb35033e8e40c6fa2fca` | yes (music) |
| MICRO1.M02 | `c5af752c9a9d5bbfdec4f5466c1825bc2789c884` | yes (music) |
| MICRO1.M03 | `409615ba68a9d68dc80001ad8fa5cdd69791bf76` | yes (music) |
| MICRO1.M04 | `d6511b0af2332f74420a8ce8ac8e61e48b467c5e` | yes (music) |
| MICRO1.WAV | `21b0a31412c049b2d87c96f8d6e2a44f0a561d91` | yes |
| MICRO1.DLL | `6e7237937f3d65f7c9be1baf0f84fc7218066637` | only for the decomp tools |
| WAVEMIX.DLL | `5fd55a227ddf8a03668eb329507b0c53723e2e27` | no |

`MICRO1.GSF` (saved games) and `MICRO1.INI` (settings) are made by the game; bring them along to keep
your saves.

```
python decomp/tools/mmtool.py check
```

checks your files against the table.

Decomp tools
------------

Needs Python 3 and capstone (`pip install capstone`). Works the same on Windows, Linux and WSL.

```
python decomp/tools/mmtool.py funcs       # find every function -> decomp/functions.txt
python decomp/tools/mmtool.py list        # annotated disassembly -> build/micro1.lst
python decomp/tools/mmtool.py list 2:31a0 # one function (WinMain) to the screen
python decomp/tools/mmtool.py res         # menus, dialogs, sounds, icons -> build/res/
python decomp/tools/mmtool.py strings     # the data segment's strings
```

The listing names every Windows call (KERNEL, USER, GDI, MMSYSTEM, WaveMix, the GTIMER timer DLL),
follows the far calls to their targets and shows the string each data offset points to. Names given
to functions in `decomp/symbols.txt` show up in it.
