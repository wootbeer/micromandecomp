Plan
====

1. Map the original (done)
--------------------------
NE reader, relocation-aware disassembler, function finder, resource extractor
(`decomp/tools/mmtool.py`). 214 functions: about 80 in the WAP engine, 90 in the game, 45 in the
Microsoft C run-time.

2. Readable C
-------------
Every function of the WAP engine and the game, in C, in the original's order, with names and the
structures spelled out (the WAP context, images, pages, rooms, sprites with their behaviour
callbacks, the save file). The C run-time is not converted: the port uses the system's libc.

- `src/wap/`: the engine (segment 1 and 2:A220 on)
- `src/game/`: the game (2:0000 to 2:8A04)

The C keeps the original's logic, timings and bugs. Where the port needs a change (more than 8 bits of
colour, widescreen, a higher frame rate), the change goes in the platform layer or behind a setting,
and the original behaviour stays the default.

3. The Windows 3.1 layer on SDL2
--------------------------------
`src/sys/`: the few Windows functions the game calls, in plain C on SDL2:

- window and picture: an 8-bit framebuffer with a palette, `SetDIBitsToDevice` into it, scaled to
  the window with OpenGL (integer or aspect scaling, screen filters)
- input: `GetAsyncKeyState` from the keyboard and gamepads (SDL GameController), touch later
- timers: GTIMER and `SetTimer` from a fixed-step clock
- sound: the WAVE resources and MICRO1.WAV through a small mixer (WaveMix's job)
- music: the MIDI files on an emulated OPL3 FM chip with a General MIDI bank, both built in (ymfm,
  ymfmidi, DMXOPL), or through a SoundFont if the player adds one
- the menu and the dialogs: drawn in the game's window by the port, from the EXE's own resources,
  usable with a gamepad
- settings in `micro1.ini` (the original's keys) plus the port's own section; saves in `MICRO1.GSF`,
  the same format, so saves move both ways

4. Modern features (done)
-------------------------
Full screen and any window size; keys and gamepad buttons remapped in Port Settings (`input.c`);
save states, kept in files, and rewind (`state.c`, over the arena in `w16_kernel.c`); fast-forward
(the Windows layer's clock); screen effects (scanlines, CRT, LCD) and a blurred picture on the sides
of a wide screen; the original's cheat keys; saves in the user's folder when the game's is
read-only; a log file.

Not done, and why: a higher frame rate (the game moves its sprites a fixed number of pixels each
of its 18 frames a second, and its animations are drawn for that) and widescreen showing more of a
room (each room is one screen, exactly the window's size; there is nothing more to show).

5. Platforms
------------
- Windows 10/11: MSVC or MinGW, SDL2 bundled
- Linux and the Steam Deck: built in the Steam Linux Runtime, add as a non-Steam game
- Android: SDL2's Android project in `android/` (done: touch controls, the player picks their zip,
  files or folder on first start)

6. Matching decomp (optional)
-----------------------------
As with Operation Carnage: C that compiles with the original compiler, Microsoft Visual C++ 1.5x
(16-bit, `cl` 8.00c), to the same bytes as MICRO1.EXE. It needs a copy of that compiler, run in
DOSBox. The port's C in step 2 is written to make this possible later: one file per original module,
functions in the original order.
See [MATCHING.md](MATCHING.md) for the set-up and `tools/ne_compare.py`.
