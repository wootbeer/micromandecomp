MicroMan Decomp
===============

A decompile of **The Adventures of MicroMan, Adventure 1: Crazy Computers** (Brian L. Goble, 1993-1995,
Windows 3.1) into readable C, and a port of it to modern systems: Windows 10/11, Linux, the Steam Deck,
and later Android.

This is an unofficial fan project, not affiliated with the author. No game files are included.
You need your own copy of the game to play.

Status
------

Early work. See [docs/PLAN.md](docs/PLAN.md) for the road map and [docs/NOTES.md](docs/NOTES.md) for
how the original is put together.

| Part | Where | Status |
|---|---|---|
| Analysis tools (NE reader, disassembler, resources) | `decomp/tools/` | done |
| Function map, 214 functions | `decomp/functions.txt` | done |
| WAP engine (segment 1) in C | `src/wap/` | in progress |
| Game (segment 2) in C | `src/game/` | in progress |
| Windows 3.1 layer on SDL2 | `src/sys/` | in progress |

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
