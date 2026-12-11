Third-party code
================

Copied unchanged from upstream, so it can be updated by copying again. Licenses are in `licenses/`.

| Here | From | Version |
|---|---|---|
| `tsf.h`, `tml.h` | [TinySoundFont](https://github.com/schellingb/TinySoundFont) | v0.9 / v0.7 |
| `ymfm/` | [aaronsgiles/ymfm](https://github.com/aaronsgiles/ymfm) `src/`, only the OPL parts | commit `7c14828549bcfc0fde5347aa32518eb25386d68b` |
| `ymfmidi/` | [devinacker/ymfmidi](https://github.com/devinacker/ymfmidi) `src/`, without the console and GUI player | commit `94b0ab10f901c2208ffe8c28f7373e56a782dde7` |
| `dmxopl_bank.h` | ymfmidi's `GENMIDI.wopl`: [DMXOPL](https://github.com/sneakernets/DMXOPL) in WOPL form | same commit |

`dmxopl_bank.h` is made with

    python decomp/tools/bin2h.py GENMIDI.wopl dmxopl_bank src/sys/vendor/dmxopl_bank.h
