#!/usr/bin/env python3
"""Writes src/game/state_vars.c: the game's global variables (from src/game/data.c) that a save state
keeps, so that a state can be put back by copying them.

  gen_state_vars.py           write it
  gen_state_vars.py --check   fail if it is out of date (CI)

Left out: the settings kept in micro1.ini (a state doesn't change the player's settings), the
Windows objects made once at start (instance, windows, sounds, paths), the saved games' image (the
game's own saves are not turned back by a state), and what only says what the window is doing.
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
DATA = os.path.join(ROOT, "src", "game", "data.c")
OUT = os.path.join(ROOT, "src", "game", "state_vars.c")

LEFT_OUT = {
    # made once at start, or about the machine
    "g_musicInst", "g_musicWnd", "g_midiDevice", "g_soundDevice", "g_dllTimerOk",
    "g_waveMix", "g_soundInst", "g_soundWnd", "g_mixPlayParams", "g_effectWaves", "g_extraWaves",
    "g_waveData", "g_waveRes", "g_mainWnd", "g_instance", "g_accel", "g_planes", "g_numColours",
    "g_win310",
    # paths and buffers
    "g_iniBuf", "g_winDirPath", "g_winDrive", "g_winDir", "g_modulePath", "g_exeExt", "g_exeDir",
    "g_exeName", "g_exeDrive", "g_iniPath", "g_waveMixIniPath",
    # the game's own saved games
    "g_gsfImage",
    # the window, not the game: quitting, a menu open, the window inactive, inside a tick
    "g_quitting", "g_menuOpen", "g_inactive", "g_busy",
    # set by the port's Cheat keys setting
    "g_cheatMode",
}

DECL = re.compile(r"^(?:const\s+)?[A-Za-z_][A-Za-z_0-9]*\s+\**\s*(g_[A-Za-z_0-9]+)\s*(\[[^\]]*\])*\s*(=|;)")


def generate():
    names, settings = [], []
    with open(DATA) as f:
        for line in f:
            m = DECL.match(line)
            if not m:
                continue
            name = m.group(1)
            comment = line.split("/*", 1)[1] if "/*" in line else ""
            if comment.strip().startswith("["):
                settings.append(name)       # an ini setting: "[Section] Key"
                continue
            if name in LEFT_OUT:
                continue
            names.append(name)
    lines = [
        "/* state_vars.c: the game's global variables a save state keeps. Written by",
        " * tools/gen_state_vars.py from data.c; the ones left out are listed there. */",
        '#include "game.h"',
        '#include "state.h"',
        "",
        "const StateVar game_state_vars[] = {",
    ]
    lines += [f"    {{&{n}, sizeof {n}}}," for n in names]
    lines += ["};", "", "const int game_state_var_count = sizeof game_state_vars / sizeof game_state_vars[0];", ""]
    return "\n".join(lines), names, settings


def main():
    text, names, settings = generate()
    if "--check" in sys.argv:
        with open(OUT) as f:
            if f.read() != text:
                print("src/game/state_vars.c is out of date: run tools/gen_state_vars.py")
                sys.exit(1)
        print(f"state_vars.c up to date ({len(names)} variables)")
        return
    with open(OUT, "w") as f:
        f.write(text)
    print(f"{len(names)} variables kept; {len(settings)} ini settings left out: {', '.join(settings)}")


if __name__ == "__main__":
    main()
