Matching decomp
===============

The optional last step: C that the original compiler turns into the same bytes as MICRO1.EXE.
The port does not need it. It proves the decomp is exact.

The compiler
------------

MICRO1.EXE was linked by **Microsoft LINK 5.60**, which came with **Visual C++ 1.5**
(C compiler `cl` 8.00c). Get **Microsoft Visual C++ 1.52** (the last 16-bit version, also sold
as "Visual C++ 1.52c"; it also came with the 32-bit Visual C++ 2.x/4.x boxes as the 16-bit
part). It has the same compiler and linker, plus the Windows 3.1 headers and libraries
(`WINDOWS.H`, `LIBW.LIB`, `MLIBCEW.LIB`). We can't ship it: you need your own copy.

It runs in **DOSBox** (or DOSBox-X), on every system the port supports. Only the command-line
tools are needed (`CL.EXE`, `C1.EXE`, `C2.EXE`, `C3.EXE`, `LINK.EXE`, `RC.EXE`), not the IDE.

Setting up
----------

Nothing has to be installed from the CD. Copy (or extract, from an ISO) the CD's `MSVC15` folder
into a folder of its own, for example `~/vc152` or `C:\dev\vc152`, so the compiler is in
`vc152/MSVC15/BIN`, and set `MSVC_DIR` to that folder. Then install DOSBox and capstone
(`pip install capstone`). `match.py` writes its own DOSBox set-up for each compile.

By hand, in DOSBox:

```
mount c ~/vc152
mount d ~/micromandecomp
set PATH=C:\MSVC15\BIN
set INCLUDE=C:\MSVC15\INCLUDE
set LIB=C:\MSVC15\LIB
```

`cl` then prints "Microsoft (R) C/C++ Optimizing Compiler Version 8.00c".

What is known
-------------

- **The flags:** `cl /c /AM /G2s /Oxs /Zp1 /W3`, that is: medium model, 286 code, no stack
  checks, optimised for size. Found by compiling the first functions until they matched
  (`decomp/match/first.c`).
- No Windows prolog (`inc bp` / `push ds`), even in the window and dialog procedures, so no
  `/Gw` or `/GA`.
- Three segments: 1 (code, 0xBF38 bytes) the WAP engine, 2 (code, 0xA96F) the game
  (0000-8A04), the C run-time (8A04-A220) and more WAP (A220-end), 3 (data, 0x2FB0) DGROUP.
  See [NOTES.md](NOTES.md).
- The C run-time in segment 2 is `MLIBCEW.LIB`; it is linked in, not written.
- `src/game` and `src/wap` are one file per original module, with functions in the original
  order (the `/* 2:1f0e */` comments are their addresses), so each file is one object file.
- The port's C uses 32-bit types and the Win16 layer's names; for a matching build these become
  the 16-bit originals (`int` is 16 bits, `FAR` pointers). That conversion is the main work.

Matching functions
------------------

`decomp/tools/match.py` compiles a C file with the real compiler (in DOSBox, headless, a few
seconds) and compares every function that has its address in a comment on the line before it
with MICRO1.EXE, byte for byte, masking only the bytes fixups fill in (calls, globals'
addresses). A function that differs is shown side by side with the original:

```
MSVC_DIR=~/vc152/iso python decomp/tools/match.py cmp decomp/match/first.c
```

`MSVC_DIR` is the folder holding `MSVC15\BIN` (the CD's files, copied or extracted; nothing has
to be installed). It needs `dosbox` and `pip install capstone`.

Comparing whole executables
---------------------------

`tools/ne_compare.py` compares the segments of two NE executables, with the bytes of relocation
records masked out on both sides:

```
python tools/ne_compare.py gamefiles/MICRO1.EXE build16/MICRO1.EXE --seg 2 --from 0 --to 8A04
```

With one file it lists the segments.
