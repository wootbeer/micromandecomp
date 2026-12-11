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

1. Install Visual C++ 1.52 (or copy its `MSVC` folder from an existing install) into a folder
   that DOSBox will use as drive C, for example `C:\dev\dos` on Windows or `~/dos` elsewhere, so
   the compiler ends up in `dos/MSVC/BIN`.
2. In DOSBox:

   ```
   mount c ~/dos
   mount d ~/micromandecomp
   set PATH=C:\MSVC\BIN;%PATH%
   set INCLUDE=C:\MSVC\INCLUDE
   set LIB=C:\MSVC\LIB
   ```

3. Check it: `cl` should print "Microsoft (R) C/C++ Optimizing Compiler Version 8.00c".

What is known
-------------

- Three segments: 1 (code, 0xBF38 bytes) the WAP engine, 2 (code, 0xA96F) the game
  (0000-8A04), the C run-time (8A04-A220) and more WAP (A220-end), 3 (data, 0x2FB0) DGROUP.
  See [NOTES.md](NOTES.md).
- Medium model (far code, near data), so `/AM`. Functions use the Windows prolog
  (`inc bp` / `push ds` ...), so `/Gw` or `/GA`; 286 code, so `/G2`. The optimisation flags are
  not known yet: start with `/Oxw /Gs /Zp1` and compare one function at a time.
- The C run-time in segment 2 is `MLIBCEW.LIB`; it is linked in, not written.
- `src/game` and `src/wap` are one file per original module, with functions in the original
  order (the `/* 2:1f0e */` comments are their addresses), so each file is one object file.
- The port's C uses 32-bit types and the Win16 layer's names; for a matching build these become
  the 16-bit originals (`int` is 16 bits, `FAR` pointers). That conversion is the main work.

Comparing
---------

`tools/ne_compare.py` compares the segments of two NE executables, with the bytes of relocation
records masked out on both sides:

```
python tools/ne_compare.py gamefiles/MICRO1.EXE build16/MICRO1.EXE --seg 2 --from 0 --to 8A04
```

With one file it lists the segments. Work a function at a time, with `--from`/`--to` set to its
address range, until segment by segment it prints `MATCH`.
