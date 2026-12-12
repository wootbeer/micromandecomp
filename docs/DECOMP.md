# Decomp

The whole of MICRO1.EXE is in C. Each C function is one function of the EXE, in the same order,
marked with its address (`/* 1:179A */`). Structures note each field's offset in the original.
The original's bugs are kept and commented.

| Part | Where |
|---|---|
| Analysis tools (NE reader, disassembler, resources) | `decomp/tools/` |
| Function map, 214 functions | `decomp/functions.txt` |
| WAP engine (segment 1) | `src/wap/` |
| Game (segment 2) | `src/game/` |
| Names for functions, globals and fields | [NAMES.md](NAMES.md) |
| Windows 3.1 layer on SDL2 | `src/sys/` |
| Byte-matching build | `decomp/match/`, [MATCHING.md](MATCHING.md) |

More: [NOTES.md](NOTES.md) (how the original works), [PLAN.md](PLAN.md),
[CONVERTING.md](CONVERTING.md).

## Tools
Needs Python 3 and capstone (`pip install capstone`).

```
python decomp/tools/mmtool.py check       # check your game files
python decomp/tools/mmtool.py funcs       # find every function -> decomp/functions.txt
python decomp/tools/mmtool.py list        # annotated disassembly -> build/micro1.lst
python decomp/tools/mmtool.py list 2:31a0 # one function (WinMain)
python decomp/tools/mmtool.py res         # menus, dialogs, sounds, icons -> build/res/
python decomp/tools/mmtool.py strings     # the data segment's strings
```

The listing names every Windows call, follows far calls and shows the strings data offsets point to.
Names in `decomp/symbols.txt` show up in it. `MICRO1.DLL` (SHA-1
`6e7237937f3d65f7c9be1baf0f84fc7218066637`) is only needed by these tools.
