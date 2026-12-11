/* I_objects.c: MICRO1.EXE 2:5644 to 2:8A04.
 *
 * System information, timers and message helpers, random numbers, the behaviour procedures of the
 * moving platforms, power-ups, teleporters, spring boards, crumbling blocks, the ending, the player
 * (2:6BC4) and its shots, and the sound effects (WaveMix or sndPlaySound, the WAVE resources
 * GAME01WAV to GAME23WAV).
 *
 * Names of fields and globals are still the offsets (docs/CONVERTING.md); see docs/fields/I.md.
 * Sprite procedures take the sprite and return 1.
 */
#include "game.h"

#include <stdio.h>
#include <string.h>

/* every animation and movement table of the game ends with this */
#ifndef TBL_END

#endif

/* 2:5644: what kind of machine and display this is, and where Windows and the game are */
int16_t sub_2_5644(void)
{
    TEXTMETRIC tm;
    DWORD flags;
    HWND desktop;
    HDC dc;
    int16_t planes;
    WORD version;

    g_2ac0 = 0;
    g_15d2 = 0;
    g_2b7e = 0;
    g_280 = 0;
    g_15d4 = 0;
    g_28c = 0;
    g_1988 = 0;
    g_29be = 0;
    g_18e0 = 0;

    flags = GetWinFlags();
    if (!(flags & WF_STANDARD) && !(flags & WF_ENHANCED))
        g_18e0 = 1;                         /* real mode */

    desktop = GetDesktopWindow();
    dc = GetDC(desktop);
    if (!dc)
        return 0;
    if (!GetTextMetrics(dc, &tm)) {
        ReleaseDC(desktop, dc);
        return 0;
    }
    g_2b9c = GetDeviceCaps(dc, BITSPIXEL);
    g_18de = GetDeviceCaps(dc, PLANES);
    g_300 = GetDeviceCaps(dc, RASTERCAPS);
    g_302 = g_300 & RC_PALETTE;
    planes = g_18de;
    if (planes < g_2b9c)
        planes = g_2b9c;
    if (planes > 8)
        planes = 8;
    g_29b0 = 1 << planes;                   /* number of colours */
    ReleaseDC(desktop, dc);

    g_2b9a = tm.tmHeight + tm.tmDescent;
    g_2b90 = tm.tmAveCharWidth;
    g_18e2 = GetSystemMetrics(SM_CYSCREEN);
    g_2b7a = GetSystemMetrics(SM_CXSCREEN);

    version = (WORD)GetVersion();           /* low byte major, high byte minor */
    version = (WORD)((version & 0xff) << 8 | version >> 8);
    if ((int16_t)version >= 0x30a)
        g_2ac0 = 1;                         /* Windows 3.10 or later */

    if (!GetWindowsDirectory(g_16e0, 0x80))
        return 0;
    if (!GetModuleFileName(g_2b7c, g_1760, 0x80))
        return 0;
    w16_splitpath(g_16e0, g_15cc, g_1346, NULL, NULL);
    w16_splitpath(g_1760, g_18fb, g_17ea, g_18ec, g_17e4);
    return 1;
}

/* 2:5796: run the game clock every ms milliseconds: the GTIMER DLL when there is one, or a plain
 * Windows timer (always for the default 55 ms) */
int16_t sub_2_5796(int16_t ms)
{
    BOOL ok;

    if (g_2a8 && ms != 55) {
        if (g_2a2) {
            KillTimer(g_13c6, g_16dc);
            g_2a2 = 0;
        }
        if (g_2a0)
            TIMER_DONE();
        ok = TIMER_INIT(ms, 3, g_13c6);
        g_2a0 = 1;
        if (ok)
            goto done;
    }
    if (g_2a0) {
        TIMER_DONE();
        g_2a0 = 0;
    }
    if (!g_2a2) {
        g_16dc = SetTimer(g_13c6, 1, 55, NULL);
        g_2a2 = 1;
    }
done:
    g_2a6 = ms;
    return 1;
}

/* 2:5828 (not called): yes/no question */
int16_t sub_2_5828(const char *caption, const char *text)
{
    if (MessageBox(g_13c6, text, caption, MB_YESNO | MB_ICONQUESTION) == IDYES)
        return 1;
    return 0;
}

/* 2:584E (not called): wait so many seconds */
void sub_2_584e(int16_t seconds)
{
    DWORD until = GetTickCount() + (int32_t)1000 * seconds;

    while (GetTickCount() < until)
        ;
}

/* 2:587E (not called): message box with an information icon */
void sub_2_587e(const char *text)
{
    MessageBox(NULL, text, "MicroMan", MB_ICONASTERISK);
}

/* 2:5894 (not called): debug text at the top of the window */
void sub_2_5894(const char *text)
{
    RECT r;

    SetRect(&r, 10, 10, 50, 30);
    DrawText(g_29b2->f2f3e, text, (int)strlen(text), &r, 0);
}

/* 2:58E0 (not called): error message box */
void sub_2_58e0(const char *text)
{
    MessageBox(g_13c6, text, "MicroMan", MB_ICONHAND);
}

/* 2:58F8 (not called): debug message box with a number */
void sub_2_58f8(const char *text, int16_t value)
{
    char buf[128];

    sprintf(buf, "%s   %i", text, value);
    MessageBox(g_13c6, buf, "MicroMan", MB_ICONASTERISK);
}

/* 2:5926 (not called): debug message box with a long */
void sub_2_5926(const char *text, uint32_t value)
{
    char buf[128];

    sprintf(buf, "%s   %lu", text, (unsigned long)value);
    MessageBox(g_13c6, buf, "MicroMan", MB_ICONASTERISK);
}

/* 2:5956 (not called): does the file exist */
int16_t sub_2_5956(const char *path)
{
    HFILE f = _lopen(path, OF_READ);

    if (f == HFILE_ERROR)
        return 0;
    _lclose(f);
    return 1;
}

/* 2:597E (not called): replace a file name's extension (from the '.') with ext */
int16_t sub_2_597e(char *name, const char *ext)
{
    int16_t i = 0;
    char c;

    if ((int16_t)strlen(name) <= 0)
        return 0;
    c = name[0];
    /* Bug kept: the loop's end test compares the character with 0x5D00, which a char never is,
     * so a name without a '.' is searched past its end. */
    while ((int16_t)(signed char)c != 0x5d00) {
        if (c == '.') {
            name[i] = 0;
            break;
        }
        i++;
        c = name[i];
    }
    strcat(name, ext);
    return 1;
}

/* 2:59FC: random number from lo to hi */
int16_t sub_2_59fc(int16_t lo, int16_t hi)
{
    return (int16_t)(ms_rand() % (int16_t)(hi - lo + 1) + lo);
}

/* 2:5A18: true percent times in a hundred */
int16_t sub_2_5a18(int16_t percent)
{
    return ms_rand() % 100 < percent ? 1 : 0;
}

/* 2:5A34: moving platform that always moves, carrying what stands on it. f56 is the direction
 * (4 left, 6 right, 8 up, 2 down), f22 the steps each way, f2a the steps left. */
int sub_2_5a34(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x16;
        spr->f0e = 1;
        spr->f2a = spr->f22;
        spr->fc2 = 0;
        spr->fc6 = 0x2a;
        spr->fc4 = 0;
        spr->fc8 = 5;
        spr->f1c |= 0x50;
        spr->f1e |= 1;
        spr->f70 = 8;
        spr->f12 = 5;
        spr->f10 = 0x2a;
        return 1;
    }
    spr->f0e++;
    if ((uint16_t)spr->f0e > 4)
        spr->f0e = 1;

    if (spr->f56 == 4) {
        if (--spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 6;
            return 1;
        }
        spr->f04--;
        if (spr->f92) {
            if (spr->f92->f74 & 0x40)
                spr->f92->f04--;
            else
                spr->f92 = NULL;
        }
    } else if (spr->f56 == 6) {
        if (--spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 4;
            return 1;
        }
        spr->f04++;
        if (spr->f92) {
            if (spr->f92->f74 & 0x40)
                spr->f92->f04++;
            else
                spr->f92 = NULL;
        }
    } else if (spr->f56 == 8) {
        if (--spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 2;
            return 1;
        }
        spr->f06--;
        if (spr->f92) {
            if (spr->f92->f74 & 0x40)
                spr->f92->f06--;
            else
                spr->f92 = NULL;
        }
    } else if (spr->f56 == 2) {
        if (--spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 8;
            return 1;
        }
        spr->f06++;
        if (spr->f92) {
            if (spr->f92->f74 & 0x40)
                spr->f92->f06++;
            else
                spr->f92 = NULL;
        }
    }
    return 1;
}

/* 2:5BAA: moving platform that stops while something stands on it */
int sub_2_5baa(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x16;
        spr->f0e = 1;
        spr->f2a = spr->f22;
        spr->fc2 = 0;
        spr->fc6 = 0x2a;
        spr->fc4 = 0;
        spr->fc8 = 5;
        spr->f1c |= 0x50;
        spr->f1e |= 1;
        spr->f70 = 8;
        spr->f12 = 5;
        spr->f10 = 0x2a;
        return 1;
    }
    spr->f0e++;
    if ((uint16_t)spr->f0e > 4)
        spr->f0e = 1;

    if (spr->f56 == 4) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 6;
            return 1;
        }
        if (!spr->f92) {
            spr->f04--;
            spr->f2a--;
            return 1;
        }
    } else if (spr->f56 == 6) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 4;
            return 1;
        }
        if (!spr->f92) {
            spr->f04++;
            spr->f2a--;
            return 1;
        }
    } else if (spr->f56 == 8) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 2;
            return 1;
        }
        if (!spr->f92) {
            spr->f06--;
            spr->f2a--;
            return 1;
        }
    } else if (spr->f56 == 2) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 8;
            return 1;
        }
        if (!spr->f92) {
            spr->f06++;
            spr->f2a--;
            return 1;
        }
    } else {
        return 1;
    }
    /* something is on it: wait while it can be carried */
    if (!(spr->f92->f74 & 0x40))
        spr->f92 = NULL;
    return 1;
}

/* 2:5CE0: moving platform that moves only while something stands on it */
int sub_2_5ce0(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x16;
        spr->f0e = 1;
        spr->f2a = spr->f22;
        spr->fc2 = 0;
        spr->fc6 = 0x2a;
        spr->fc4 = 0;
        spr->fc8 = 5;
        spr->f1c |= 0x50;
        spr->f1e |= 1;
        spr->f70 = 8;
        spr->f12 = 5;
        spr->f10 = 0x2a;
        return 1;
    }
    spr->f0e++;
    if ((uint16_t)spr->f0e > 4)
        spr->f0e = 1;

    if (spr->f56 == 4) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 6;
        } else if (spr->f92) {
            if (spr->f92->f74 & 0x40) {
                spr->f2a--;
                spr->f04--;
                spr->f92->f04--;
            } else {
                spr->f92 = NULL;
            }
        }
    } else if (spr->f56 == 6) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 4;
        } else if (spr->f92) {
            if (spr->f92->f74 & 0x40) {
                spr->f2a--;
                spr->f04++;
                spr->f92->f04++;
            } else {
                spr->f92 = NULL;
            }
        }
    } else if (spr->f56 == 8) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 2;
        } else if (spr->f92) {
            if (spr->f92->f74 & 0x40) {
                spr->f2a--;
                spr->f06--;
                spr->f92->f06--;
            } else {
                spr->f92 = NULL;
            }
        }
    } else if (spr->f56 == 2) {
        if (spr->f2a <= 0) {
            spr->f2a = spr->f22;
            spr->f56 = 8;
        } else if (spr->f92) {
            if (spr->f92->f74 & 0x40) {
                spr->f2a--;
                spr->f06++;
                spr->f92->f06++;
            } else {
                spr->f92 = NULL;
            }
        }
    }
    return 1;
}

/* 2:5E6A: power-up: spins, collected by 2:5EAC */
int sub_2_5e6a(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f70 = 0xb;
        spr->f1e |= 1;
        spr->f1c |= 0x18;
        spr->faa = sub_2_5eac;
    }
    spr->f0e++;
    if ((uint16_t)spr->f0e > 4)
        spr->f0e = 1;
    return 1;
}

/* 2:5EAC: the player touched a power-up: f26 is the kind (1 to 5), which lasts g_2ec frames */
int sub_2_5eac(WAPSPRITE *spr)
{
    g_2ea = spr->f26;
    g_2ec = spr->f28;
    g_2ec = 950;
    if (g_2ea == 1) {
        g_2ec = 1900;
        sub_2_852a(5);
    }
    if (g_2ea == 2) {
        g_29ba = 0x1c;                      /* higher jumps */
        sub_2_852a(6);
    }
    if (g_2ea == 3)
        sub_2_852a(7);
    if (g_2ea == 4) {
        g_2ec += 950;
        sub_2_852a(8);
    }
    if (g_2ea == 5) {
        g_29b6->f1c |= 0x10;
        g_29b6->f1e |= 0x80;
        g_29a6 = g_2ec;
        sub_2_852a(9);
    }
    spr->f1c |= 1;
    return 1;
}

/* 2:5F54: the energy bar: its frame follows the player's energy (f50) a step at a time */
int sub_2_5f54(WAPSPRITE *spr)
{
    uint16_t frame;

    if (spr->f70 == 1) {
        spr->f70 = 0xb;
        spr->f1e |= 1;
        spr->f1c |= 0x10;
        spr->f0c = 0x30;
        spr->f0e = 1;
        spr->f16 = 8;
        spr->f04 = 0x0e;
        spr->f06 = 0x0a;
    }
    if (g_294)
        spr->f1e &= ~0x20;
    else
        spr->f1e |= 0x20;
    if (g_29b6) {
        frame = (uint16_t)spr->f0e;
        if ((uint16_t)(g_29b6->f50 + 1) > frame)
            frame++;
        else if ((uint16_t)(g_29b6->f50 + 1) < frame)
            frame--;
        if (frame == 0)
            frame = 1;
        spr->f0e = (int16_t)frame;
        if (frame > 11)
            spr->f0e = 11;
        spr->f16 = 1;
    }
    return 1;
}

/* 2:5FEE: teleporter: flickers, the player using it is handled by 2:6066 */
int sub_2_5fee(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f70 = 0xb;
        spr->f1e |= 1;
        spr->f1c |= 0x18;
        spr->faa = sub_2_6066;
        spr->fc2 = 0xd;
        spr->fc6 = 0x11;
        spr->fc4 = 0;
        spr->fc8 = 0xa;
    }
    spr->f0e = sub_2_59fc(1, 4);
    spr->f16 = sub_2_59fc(0, 2);
    return 1;
}

/* 2:6066: teleporter in use: the player shrinks away (f70 0x16), goes to (f26, f28), and grows
 * back (f70 0xD). A teleporter to x 999 ends the game. */
int sub_2_6066(WAPSPRITE *spr)
{
    WAPSPRITE *s;
    int16_t v;

    if (spr->f70 == 0xb) {
        if (g_29b6->f6a != 1) {
            spr->fa2 = spr->fa6;
            return 1;
        }
        spr->f70 = 0x16;
        spr->f2a = 0x14;
        g_29b6->fa2 = NULL;
        v = g_29b6->f04 - 0x13;
        if (v < 0)
            v = 0;
        g_29b6->fba = v;
        g_29b6->fbe = g_29b6->f04 + 0x13;
        g_29b6->fbc = g_29b6->f06 - 0x13;
        g_29b6->fc0 = g_29b6->f06 + 0x13;
        spr->f22 = g_29b6->f1c;
        g_29b6->f1c |= 0x10;
        sub_2_852a(10);
    } else if (spr->f70 == 0x16) {
        if (--spr->f2a <= 0) {
            spr->f70 = 0xd;
            spr->f16 = 0xa;
            spr->f2a = 0x14;
            if (spr->f26 == 999) {
                g_29b6->f1c |= 1;
                g_29b6->f1e |= 0x20;
                g_29b6->fba = -1;
                g_29b6->f04 = 0;
                g_29b6->f06 = 0;
                spr->fa2 = spr->fa6;
                spr->f70 = 0xb;
                g_2e8 = 1;
                s = WAP_AddSprite(g_29b2, sub_2_690c, 1, 7);
                if (s) {
                    s->f16 = 100;
                    s->f70 = 0xb;
                    s->f2a = 500;
                    s->f2e = 0;
                    s->f0c = 0x2d;
                    s->f0e = 1;
                    s->f1e |= 0x20;
                    s->f04 = 0x100;
                    s->f06 = 0x82;
                }
                return 1;
            }
            g_29b6->f04 = spr->f26;
            g_29b6->f06 = spr->f28;
            g_29b6->fba = g_29b6->f04 + 1;
            g_29b6->fbe = g_29b6->f04;
            g_29b6->fbc = g_29b6->f06;
            g_29b6->fc0 = g_29b6->f06;
        }
        g_29b6->fba++;
        g_29b6->fbe--;
        g_29b6->fbc++;
        g_29b6->fc0--;
    } else if (spr->f70 == 0xd) {
        if (--spr->f2a <= 0) {
            spr->f70 = 0xb;
            spr->fa2 = spr->fa6;
            g_29b6->fa2 = g_29b6->fa6;
            g_29b6->fba = -1;
            g_29b6->f1c = spr->f22;
        } else {
            g_29b6->fba--;
            g_29b6->fbe++;
            g_29b6->fbc--;
            g_29b6->fc0++;
        }
    }
    return 1;
}

/* 2:62E4: energy pick-up (image 0x37 small, 0x38 big), collected by 2:633C */
int sub_2_62e4(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f70 = 0xb;
        spr->f1e |= 1;
        spr->f1c |= 0x18;
        spr->faa = sub_2_633c;
    }
    spr->f0e++;
    if (spr->f0c == 0x37) {
        if ((uint16_t)spr->f0e <= 6)
            return 1;
    } else if (spr->f0c == 0x38) {
        if ((uint16_t)spr->f0e <= 9)
            return 1;
    }
    spr->f0e = 1;
    return 1;
}

/* 2:633C: the player touched an energy pick-up */
int sub_2_633c(WAPSPRITE *spr)
{
    int16_t energy;

    if (spr->f0c == 0x37)
        g_29b6->f50 += 3;
    if (spr->f0c == 0x38)
        g_29b6->f50 += 7;
    energy = g_29b6->f50;
    if (energy > 10)
        energy = 10;
    g_29b6->f50 = energy;
    sub_2_852a(0xd);
    spr->f1c |= 1;
    return 1;
}

/* 2:6394: spring board: pressed down by what stands on it (f92), then throws it up */
int sub_2_6394(WAPSPRITE *spr)
{
    int16_t frame;

    switch (spr->f70) {
    case 1:
        spr->f0e = 3;
        spr->f64 = 0;
        spr->fc2 = 0;
        spr->fc6 = 0x13;
        spr->fc4 = 0xb;
        spr->fc8 = 0x22;
        spr->f1c |= 0x50;
        spr->f1e |= 1;
        spr->f70 = 0xb;
        spr->f12 = 0x22;
        spr->f10 = 0x13;
        return 1;

    case 0xb:
        if (spr->f92) {
            spr->f16 = 1;
            spr->f70 = 0x10;
        }
        break;

    case 0x10:
        if (spr->f0e == 3) {
            spr->f0e = 4;
            spr->fc4 = 0x12;
            spr->f16 = 2;
            if (spr->f92) {
                if (spr->f92->f74 & 0x40)
                    spr->f92->f06 += 7;
                else
                    spr->f92 = NULL;
            }
        } else {
            spr->f0e = 5;
            spr->fc4 = 0x16;
            spr->f16 = 3;
            spr->f70 = 0xf;
            if (spr->f92) {
                if (spr->f92->f74 & 0x40)
                    spr->f92->f06 += 4;
                else
                    spr->f92 = NULL;
            }
        }
        break;

    case 0xf:
        spr->f0e = 1;
        spr->fc4 = 0;
        if (spr->f92) {
            if (spr->f92->f74 & 0x40) {
                spr->f92->f06 -= 0x16;
                g_296 = 1;                 /* thrown: a long jump */
                g_2b0 = 0;
                spr->f92->f70 = 4;
                spr->f92->f7e = 0;
                spr->f92->f76 = 0;
            }
            spr->f92 = NULL;
        }
        spr->f16 = 1;
        spr->f2e = 0;
        spr->f70 = 0x13;
        sub_2_852a(0xf);
        break;

    case 0x13:
        frame = g_a0e[spr->f2e++];
        if (frame == TBL_END) {
            spr->f0e = 3;
            spr->f70 = 1;
        } else {
            spr->f0e = frame;
            if (spr->f0e == 1)
                spr->fc4 = 0;
            else if (spr->f0e == 2)
                spr->fc4 = 7;
            else if (spr->f0e == 3)
                spr->fc4 = 0xb;
        }
        break;
    }
    return 1;
}

/* 2:65B4: save-game disk, used by 2:6602 */
int sub_2_65b4(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->fc2 = 5;
        spr->fc6 = 0x14;
        spr->fc4 = 3;
        spr->fc8 = 0x16;
        spr->faa = sub_2_6602;
        spr->f1c |= 0x18;
        spr->f70 = 0xb;
        spr->f2e = 0;
    }
    return 1;
}

/* 2:6602: the player touched the save-game disk: save the game (menu command 1311) with the
 * player moved by (f26, f28), where the restored game starts */
int sub_2_6602(WAPSPRITE *spr)
{
    g_29b6->f04 += spr->f26;
    g_29b6->f06 += spr->f28;
    SendMessage(g_13c6, WM_COMMAND, 1311, 0);
    g_29b6->f04 -= spr->f26;
    g_29b6->f06 -= spr->f28;
    spr->f1c |= 1;
    return 1;
}

/* 2:6666: block that comes and goes: changes the room tile under it to f26, then back to f28.
 * f22 is the wait (random when 0). */
int sub_2_6666(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f70 = 0xd;
        spr->f2e = 0;
        spr->f16 = spr->f22;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(0x14, 0x32);
        spr->f1e |= 0x20;
        spr->f58 = (int16_t)((uint16_t)spr->f04 / g_29b2->f4bbe);
        spr->f5a = (int16_t)((uint16_t)spr->f06 / g_29b2->f4bbc);
        return 1;
    }
    if (spr->f70 == 0xd) {
        spr->f1e &= ~0x20;
        if (g_a2e[spr->f2e] == TBL_END) {
            sub_1_9dea(g_29b2, spr->f58, spr->f5a, spr->f26);
            spr->f70 = 0xe;
            spr->f2e = 0;
            spr->f16 = spr->f22;
            if (spr->f16 == 0)
                spr->f16 = sub_2_59fc(5, 0x32);
            spr->f1e |= 0x20;
        }
        spr->f0e = g_a2e[spr->f2e];
    } else {
        spr->f1e &= ~0x20;
        if (g_a50[spr->f2e] == TBL_END) {
            sub_1_9dea(g_29b2, spr->f58, spr->f5a, spr->f28);
            spr->f70 = 0xd;
            spr->f2e = 0;
            spr->f16 = spr->f22;
            if (spr->f16 == 0)
                spr->f16 = sub_2_59fc(0x14, 0x3c);
            spr->f1e |= 0x20;
        }
        spr->f0e = g_a50[spr->f2e];
    }
    spr->f2e++;
    return 1;
}

/* 2:67CC: invisible: now and then changes a random room tile of kind 1 to 3 to a random one of 1 to 4
 * (the flickering computer screens) */
int sub_2_67cc(WAPSPRITE *spr)
{
    int16_t x, y, tile;

    spr->f0c = 0;
    spr->f0e = 0;
    spr->f1e |= 0x20;
    spr->f16 = sub_2_59fc(0x32, 0xfa);
    if (!sub_2_5a18(99)) {
        x = sub_2_59fc(0, 0xf);
        y = sub_2_59fc(0, 0xf);
        tile = sub_1_9d7e(g_29b2, x, y);
        if (tile != 0 && (uint16_t)tile < 4)
            sub_1_9dea(g_29b2, x, y, sub_2_59fc(1, 4));
    }
    return 1;
}

/* 2:6866: decoration animated from table 0AA8 at a random pace */
int sub_2_6866(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f70 = 0xb;
        spr->f2e = 0;
        spr->f0c = 0x2c;
        spr->f0e = 1;
        spr->f16 = 0x19;
        spr->f1e |= 1;
        spr->f1c |= 0x10;
        spr->f22 = 0;
        spr->f04 = 0x100;
        spr->f06 = 0x37;
        return 1;
    }
    spr->f0e = g_aa8[spr->f2e];
    spr->f2e++;
    spr->f16 = spr->f22;
    if (g_aa8[spr->f2e] == TBL_END) {
        spr->f2e = 0;
        spr->f16 = sub_2_59fc(0xa, 0x19);
        spr->f22 = sub_2_59fc(0, 2);
    }
    return 1;
}

/* 2:690C: the end of the game (and of a life lost for good): the Monolith (image 0x2D) and the
 * MicroMan animation of table 0AC0, with music MICRO1.M03; a key or the time running out ends it */
int sub_2_690c(WAPSPRITE *spr)
{
    int16_t v;

    if (spr->f70 == 1) {
        spr->f16 = 0x19;
        spr->f70 = 0xb;
        spr->f2a = 0x2aa;
        spr->f22 = 0;
        spr->f2e = 0;
        spr->f0c = 0x2b;
        spr->f0e = 0;
        spr->f1e |= 0x21;
        spr->f04 = 0x100;
        spr->f06 = 0x82;
        g_2b92 = spr;
        sub_1_be46();
        return 1;
    }
    spr->f1e &= ~0x20;
    if (spr->f2a == 500 && spr->f0c == 0x2d) {
        spr->f2a--;
        spr->f16 = 0x23;
        spr->f0e = 0;
        PostMessage(g_13c6, WM_COMMAND, 844, 0);
        return 1;
    }
    spr->f2a--;
    if (spr->f2a == 0x276)
        sub_1_bdbe("MICRO1.M03");
    if (spr->f2a <= 0 || g_2ca || g_2cc || g_2ce) {
        spr->f1c |= 1;
        g_2e0 = 0;
        g_2e2 = 0;
        g_2e4 = 0;
        g_2e6 = 1;
        g_2e8 = 1;
        g_2e2 = 1;
        g_186a = -1;
        g_282 = 0;
        g_2de = 0;
    }
    if (spr->f0c != 0x2d) {
        v = g_ac0[spr->f2e++];
        if (v == 99) {
            spr->f16 = 0xa;
            return 1;
        }
        if ((uint16_t)v >= 0x29) {
            spr->f0c = 0x2f;
            spr->f0e = v - 0x28;
        } else if ((uint16_t)v >= 0x18) {
            spr->f0c = 0x2e;
            spr->f0e = v - 0x17;
        } else {
            spr->f0c = 0x2b;
            spr->f0e = v;
        }
        if (g_ac0[spr->f2e] == TBL_END) {
            spr->f2e = 0;
            spr->f16 = 0xa;
            spr->f22 ^= 1;
        }
        spr->f16 = 0;                       /* (overrides the 0xA just set) */
        return 1;
    }
    spr->f0e = g_a72[spr->f2e];
    spr->f2e++;
    if (g_a72[spr->f2e] == TBL_END) {
        spr->f2e = 0;
        spr->f16 = sub_2_59fc(0xa, 0x28);
    }
    return 1;
}

/* 2:6AB8: set the player sprite up (its procedures, boxes, jump tables) */
int sub_2_6ab8(WAPSPRITE *spr)
{
    spr->f0c = 1;
    spr->f0e = 0xd;
    spr->f7e = 0;
    spr->f7c = 5;
    spr->f80 = 10;
    spr->f78 = g_c2c;
    spr->f8a = 0;
    spr->f88 = 2;
    spr->f8c = 8;
    spr->f84 = g_c38;
    spr->f70 = 2;
    spr->f6c = -1;
    spr->f72 = 0;
    spr->f74 = 0;
    spr->fa2 = sub_2_6bc4;
    spr->fa6 = sub_2_6bc4;
    spr->faa = sub_2_74ba;
    spr->fb2 = sub_2_7572;
    spr->fc2 = 0;
    spr->fc6 = 10;
    spr->fc4 = 0;
    spr->fc8 = 0x1e;
    spr->fca = 0;
    spr->fce = 10;
    spr->fcc = 0;
    spr->fd0 = 0x21;
    spr->fba = -1;
    spr->f5e = 0x11;
    spr->f60 = -7;
    spr->f2a = 0;
    spr->f68 = 0;
    g_29ba = 7;
    g_2ea = 0;
    g_2d6 = 0;
    spr->f12 = 0x22;
    spr->f10 = 10;
    return 1;
}

/* 2:6BC4: the player. f70 is the state: 2 standing, 3 walking, 4 jumping, 5 falling, 6 on a ladder,
 * 7 ducking, 0x63 appearing. The keys are g_2c2 left, g_2c4 right, g_2c6 up, g_2c8 down, g_2ca
 * jump, g_2cc and g_2ce fire. */
int sub_2_6bc4(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        g_29b6 = spr;
        spr->f0c = 1;
        spr->f0e = 0xd;
        spr->f04 = 0x33;
        spr->f06 = 0xf2;
        spr->f10 = 10;
        spr->f12 = 0x22;
        spr->f7e = 0;
        spr->f7c = 5;
        spr->f80 = 0xa;
        spr->f78 = g_c2c;
        spr->f8a = 0;
        spr->f88 = 2;
        spr->f8c = 8;
        spr->f84 = g_c38;
        spr->f70 = 0x63;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->f5c = 6;
        spr->faa = sub_2_74ba;
        spr->fb2 = sub_2_7572;
        spr->f50 = 0xa;
        spr->fc2 = 0;
        spr->fc6 = spr->f10;
        spr->fc4 = 0;
        spr->fc8 = spr->f12 - 4;
        spr->fca = 0;
        spr->fce = spr->f10;
        spr->fcc = 0;
        spr->fd0 = spr->f12 - 1;
        spr->fba = spr->f04;
        spr->fbe = spr->f04 - 1;
        spr->fbc = spr->f06;
        spr->fc0 = spr->f06;
        spr->f5e = 0x11;
        spr->f60 = -7;
        spr->f2a = 0;
        spr->f16 = 4;
        spr->f68 = 0;
        g_29ba = 7;
        g_2ea = 0;
        g_2d6 = 0;
        return 1;
    }

    /* the power-up running out */
    if (g_2ec > 0) {
        if (--g_2ec == 0) {
            g_29ba = 7;
            if (g_2ea == 5) {
                spr->f6a &= 0xffef;
                spr->f1e &= 0xff7f;
            }
            g_2ea = 0;
        }
    }
    if ((uint16_t)spr->f8a > 500)           /* fallen too far */
        spr->fa2 = spr->fb2;
    if (g_2d6 > 10000)                     /* stood still too long */
        spr->fa2 = spr->fb2;

    spr->f6c = spr->f70;
    spr->f36--;
    spr->f38--;
    if (spr->f36 == 0 && (spr->f74 & 0x80)) {
        spr->f6c = 0;
        spr->f74 &= 0x7f;
    }
    if (g_29a6 > 0) {
        g_29a6--;
    } else if (g_29a6 == 0) {
        spr->f1c &= 0xffef;
        spr->f1e &= 0xff7f;
        g_29a6 = -1;
    }

    if (spr->f70 == 0x63) {                 /* appearing: the box grows */
        if (++spr->f2a > 0x11) {
            spr->f70 = 2;
            spr->fba = -1;
            return 1;
        }
        if (spr->f2a & 1) {
            spr->fba--;
            spr->fbe++;
        }
        spr->fbc--;
        spr->fc0++;
        return 1;
    }

    if (g_2c2) {
        spr->f5c = 4;
        spr->f1e |= 4;
    } else if (g_2c4) {
        spr->f5c = 6;
        spr->f1e &= ~4;
    }

    /* out of the room: into the next one, if there is one */
    if (spr->f04 >= 0x201) {
        if (WAP_ChangeRoom(g_29b2, WAP_GetRoomRight(g_29b2))) {
            WAP_StoreAllObjects(g_29b2);
            WAP_DelSprites(g_29b2, 0x62);
            WAP_SpawnRoomObjects(g_29b2);
            spr->f04 = 0;
        }
    }
    if (spr->f04 <= -1) {
        if (WAP_ChangeRoom(g_29b2, WAP_GetRoomLeft(g_29b2))) {
            WAP_StoreAllObjects(g_29b2);
            WAP_DelSprites(g_29b2, 0x62);
            WAP_SpawnRoomObjects(g_29b2);
            spr->f04 = 0x200;
        }
    }
    if (spr->f06 >= 0x146) {
        if (WAP_ChangeRoom(g_29b2, WAP_GetRoomDown(g_29b2))) {
            WAP_StoreAllObjects(g_29b2);
            WAP_DelSprites(g_29b2, 0x62);
            WAP_SpawnRoomObjects(g_29b2);
            spr->f06 = 0;
        }
    }
    if (spr->f06 <= -6) {
        if (WAP_ChangeRoom(g_29b2, WAP_GetRoomUp(g_29b2))) {
            WAP_StoreAllObjects(g_29b2);
            WAP_DelSprites(g_29b2, 0x62);
            WAP_SpawnRoomObjects(g_29b2);
            spr->f06 = 0x140;
        }
    }

    if (g_2cc) {
        g_2d2 = 1;
        sub_2_7bf0(spr);
    } else if (g_2ce) {
        g_2d4 = 1;
        sub_2_7bf0(spr);
    }

    if (g_2c6)
        spr->f74 |= 1;
    else
        spr->f74 &= ~1;
    if (g_2c8) {
        spr->f74 |= 0x18;
    } else {
        spr->f74 &= 0xe7;
        if (spr->f70 == 7)
            spr->f70 = 2;
    }

    if (g_2ca && (spr->f70 == 3 || spr->f70 == 2)) {
        spr->f70 = 4;
        spr->f7e = 0;
        spr->f76 = 0;
        sub_2_852a(0x12);
    } else if (g_2ca && spr->f70 == 4 && (uint16_t)spr->f7e < (uint16_t)g_29ba) {
        spr->f76 = 0;                       /* jump held: higher */
    } else if (g_296) {                    /* thrown by a spring board */
        spr->f76 = 0;
        if (g_2b0++ > 0x14)
            g_296 = 0;
    } else if (spr->f70 == 4) {
        g_2d0 = 1;
    }

    if (g_2ca && spr->f70 == 6 && !g_2c6 && !g_2c8) {
        spr->f70 = 5;                       /* jump off the ladder */
        spr->f8a = 0;
        spr->f82 = 0;
        g_2d0 = 1;
    }

    if (spr->f70 == 4 || spr->f70 == 5) {
        g_2b98 = spr->f04;
        g_2b96 = spr->f06;
        if (g_2c2)
            g_2b98 -= g_c24;
        else if (g_2c4)
            g_2b98 += g_c24;
        sub_1_92f2(g_29b2, spr, g_2b98, g_2b96);
        spr->f0e = 0xf;
    } else if (spr->f70 == 6) {
        g_2b98 = spr->f04;
        g_2b96 = spr->f06;
        if (g_2c6) {
            g_2b96 -= g_c26;
            spr->f0e = g_c88[spr->f68];
            spr->f68++;
            if ((int16_t)spr->f0e == TBL_END) {
                spr->f68 = 1;
                spr->f0e = g_c88[0];
            }
        } else if (g_2c8) {
            g_2b96 += g_c26;
            spr->f0e = g_ca8[spr->f68];
            spr->f68++;
            if ((int16_t)spr->f0e == TBL_END) {
                spr->f68 = 1;
                spr->f0e = g_ca8[0];
            }
        }
        sub_1_92f2(g_29b2, spr, g_2b98, g_2b96);
    } else if (g_2c2 && spr->f04 > -10) {
        if (spr->f70 == 2)
            spr->f70 = 3;
        sub_1_92f2(g_29b2, spr, spr->f04 - g_c24, spr->f06);
        if (spr->f70 != 2) {
            spr->f0e = g_c48[spr->f68];
            spr->f68++;
            if ((int16_t)spr->f0e == TBL_END) {
                spr->f68 = 1;
                spr->f0e = g_c48[0];
            }
        }
    } else if (g_2c4 && spr->f04 < 0x20a) {
        if (spr->f70 == 2)
            spr->f70 = 3;
        sub_1_92f2(g_29b2, spr, spr->f04 + g_c24, spr->f06);
        if (spr->f70 != 2) {
            spr->f0e = g_c48[spr->f68];
            spr->f68++;
            if ((int16_t)spr->f0e == TBL_END) {
                spr->f68 = 1;
                spr->f0e = g_c48[0];
            }
        }
    } else {
        if (spr->f70 == 3)
            spr->f70 = 2;
        sub_1_92f2(g_29b2, spr, spr->f04, spr->f06);
    }

    /* the picture and the boxes for the new state */
    switch (spr->f70) {
    case 3:
        g_2d6 = 0;
        if (spr->f6c == 3)
            return 1;
        spr->f0c = 1;
        if (spr->f74 & 0x80)
            spr->f0c = 2;
        break;
    case 4:
        g_2d6 = 0;
        if (spr->f6c == 4)
            return 1;
        spr->f0c = 1;
        spr->f0e = 0xf;
        if (spr->f74 & 0x80)
            spr->f0c++;
        break;
    case 5:
        g_2d6 = 0;
        if (spr->f6c == 5)
            return 1;
        spr->f0c = 1;
        spr->f0e = 0xf;
        if (spr->f74 & 0x80)
            spr->f0c++;
        break;
    case 6:
        g_2d6 = 0;
        if (spr->f6c == 6)
            return 1;
        spr->f0c = 3;
        spr->f0e = 1;
        if (spr->f74 & 0x80)
            spr->f0c++;
        spr->fc2 = 0;
        spr->fc6 = spr->f10;
        spr->fc4 = 0;
        spr->fc8 = spr->f12 - 4;
        spr->fca = 0;
        spr->fce = spr->f10;
        spr->fcc = 0;
        spr->fd0 = spr->f12 - 1;
        spr->f5e = 0x16;
        spr->f60 = -8;
        return 1;
    case 7:
        g_2d6 = 0;
        if (spr->f6c == 7)
            return 1;
        spr->f0c = 1;
        spr->f0e = 0xe;
        if (spr->f74 & 0x80)
            spr->f0c++;
        spr->fc2 = 0;
        spr->fc6 = spr->f10;
        spr->fc4 = 7;
        spr->fc8 = spr->f12 - 4;
        spr->fca = 0;
        spr->fce = spr->f10;
        spr->fcc = 7;
        spr->fd0 = spr->f12 - 1;
        spr->f5e = 0x11;
        spr->f60 = 1;
        return 1;
    default:                                /* standing: counts how long */
        g_2d6++;
        if (spr->f6c == 2)
            return 1;
        spr->f0c = 1;
        spr->f0e = 0xd;
        if (spr->f74 & 0x80)
            spr->f0c++;
        break;
    }
    spr->fc2 = 0;
    spr->fc6 = spr->f10;
    spr->fc4 = 0;
    spr->fc8 = spr->f12 - 4;
    spr->fca = 0;
    spr->fce = spr->f10;
    spr->fcc = 0;
    spr->fd0 = spr->f12 - 1;
    spr->f5e = 0x11;
    spr->f60 = -7;
    return 1;
}

/* 2:742E: the player's shot: flies straight by (f58, f5a) */
int sub_2_742e(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        if (spr->f0c == 0)
            spr->f0c = 0x15;
        spr->f0e = 1;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        if (spr->f64 == 0)
            spr->f64 = 1;
        spr->f1e |= 1;
        return 1;
    }
    if (spr->f0c == 0x29) {
        spr->f0e++;
        if ((uint16_t)spr->f0e > 4)
            spr->f0e = 1;
    }
    spr->f04 += spr->f58;
    spr->f06 += spr->f5a;
    if (spr->f04 > 0x20a)
        spr->f1c |= 1;
    if (spr->f04 < -10)
        spr->f1c |= 1;
    return 1;
}

/* 2:74BA: the player is hit (procedure while hurt): flashes (table 0CC8), then is safe for a while */
int sub_2_74ba(WAPSPRITE *spr)
{
    int16_t frame;

    if (spr->f6a == 1) {
        spr->f6a = 2;
        spr->f1c |= 0x10;
        spr->f22 = spr->f0c;
        spr->f24 = spr->f0e;
        spr->f0c = 5;
        spr->f30 = 0;
        sub_2_852a(0x14);
    }
    frame = g_cc8[spr->f30];
    if (frame == TBL_END) {
        g_29a6 = 0x32;
        spr->f1e |= 0x80;
        spr->f6a = 1;
        spr->fa2 = spr->fa6;
        spr->f0c = spr->f22;
        spr->f0e = spr->f24;
        if (spr->f70 == 6 || spr->f70 == 4) {
            spr->f70 = 5;
            spr->f8a = 0;
            spr->f82 = 0;
            spr->f0c = 1;
            spr->f0e = 0xf;
        }
    } else {
        spr->f0e = frame;
        spr->f30++;
    }
    return 1;
}

/* 2:7572: the player dies: bursts into explosions (f70 0xC), falls off the screen (0xA), and the
 * game ends (menu command 839 and the end sprite 2:690C) */
int sub_2_7572(WAPSPRITE *spr)
{
    WAPSPRITE *s;
    int16_t x, y, i;

    if (spr->f6a != 3) {
        spr->f70 = 0xc;
        spr->f6a = 3;
        spr->f1c |= 0x10;
        spr->f2e = 0;
        spr->f2a = 0x19;
        spr->f50 = 0;
        spr->f0c = 5;
        spr->f0e = 1;
        sub_2_852a(2);
        g_29a = 2;
    }
    if (spr->f70 == 0xc) {
        x = (int16_t)(((uint16_t)spr->f10 >> 1) + spr->f04);
        y = (int16_t)(((uint16_t)spr->f12 >> 1) + spr->f06);
        x -= sub_2_59fc(0, spr->f10);
        y -= sub_2_59fc(0, spr->f12);
        s = WAP_AddSprite(g_29b2, sub_2_05aa, 1, 6);
        if (s) {
            s->f04 = x;
            s->f06 = y;
        }
        if (spr->f2a-- <= 0) {
            spr->f70 = 0xa;
            spr->f2e = 0;
        }
    } else if (spr->f70 == 0xa) {
        if (spr->f2e == 0)
            spr->fba = -1;
        spr->f1e |= 2;
        spr->f1e &= ~1;
        i = spr->f2e;
        if (g_ce0[i] == TBL_END)
            i--;
        spr->f06 += g_ce0[i];
        spr->f2e = i + 1;
        if ((uint16_t)(((uint16_t)spr->f12 >> 1) + 0x23a) < (uint16_t)spr->f06) {
            spr->f1c |= 1;
            g_2e8 = 1;
            g_2e2 = 1;
            SendMessage(g_13c6, WM_COMMAND, 839, 0);
            if (!WAP_AddSprite(g_29b2, sub_2_690c, 1, 7)) {
                g_2e0 = 0;
                g_2e2 = 0;
                g_2e4 = 0;
                g_2e6 = 1;
                g_2e8 = 1;
                g_2e2 = 1;
                g_186a = -1;
                g_282 = 0;
                g_2de = 0;
            }
        }
    }
    return 1;
}

/* 2:7722: the player of the demo (title screen): presses keys at random */
int sub_2_7722(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 1;
        spr->f0e = 0xd;
        spr->f04 = 0x100;
        spr->f06 = 0x7a;
        spr->f10 = 8;
        spr->f12 = 0x22;
        spr->f7e = 0;
        spr->f7c = 5;
        spr->f80 = 0xa;
        spr->f78 = g_c2c;
        spr->f8a = 0;
        spr->f88 = 2;
        spr->f8c = 8;
        spr->f84 = g_c38;
        spr->f70 = 0x63;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->f5c = 6;
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f50 = 1000;
        spr->fc2 = 0;
        spr->fc6 = spr->f10;
        spr->fc4 = 1;
        spr->fc8 = spr->f12 - 4;
        spr->fca = 0;
        spr->fce = spr->f10;
        spr->fcc = 0;
        spr->fd0 = spr->f12 - 1;
        spr->fba = spr->f04;
        spr->fbe = spr->f04 - 1;
        spr->fbc = spr->f06;
        spr->fc0 = spr->f06;
        spr->f5e = 0x11;
        spr->f60 = -7;
        spr->f2a = 0;
        spr->f16 = 4;
        spr->f68 = 0;
        g_29b6 = spr;
        return 1;
    }
    g_2d6 = 0;
    if (g_2ca) {
        if (sub_2_5a18(20))
            g_2ca = 0;
    }
    g_2cc = 0;
    if (sub_2_5a18(15)) {
        g_2c2 = 0;
        g_2c4 = 0;
        g_2c6 = 0;
        if (g_2c8) {
            if (sub_2_5a18(30))
                g_2c8 = 0;
        }
        if (sub_2_5a18(20))
            g_2c2 = 1;
        if (sub_2_5a18(20))
            g_2c4 = 1;
        if (sub_2_5a18(5))
            g_2c6 = 1;
        if (sub_2_5a18(5))
            g_2c8 = 1;
        if (sub_2_5a18(5))
            g_2ca = 1;
    }
    return sub_2_6bc4(spr);
}

/* 2:78F8: the homing shot (power-up 4): steers at its target (f9a), picking a new one now and then */
int sub_2_78f8(WAPSPRITE *spr)
{
    WAPSPRITE *t;
    int16_t vx, vy, dx, dy, halfw, halfh;

    if (spr->f70 == 1) {
        spr->f0c = 0x23;
        spr->f0e = spr->f56;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f64 = 1;
        spr->f1e |= 1;
        spr->f70 = 8;
        if (spr->f38 < 0 || spr->f38 > 0x200)
            spr->f38 = 0;
        if (!spr->f9a)
            spr->f38 = 0x34a;
    }
    if (!spr->f9a || (spr->f9a->f1c & 4) || spr->f9a->f00 == -1) {
        spr->f9a = WAP_RandomSprite(g_29b2, 666);  /* 666: any enemy, at random */
        spr->f38 = 1;
    }
    if (spr->f36 == 0) {                    /* time is up: burst */
        spr->f70 = 1;
        spr->fa2 = sub_2_05aa;
        spr->f36--;
    }
    if (spr->f36 < 0) {
        spr->f04 += spr->f58;
        spr->f06 += spr->f5a;
        if (spr->f04 < 0 || spr->f04 > 0x200)
            spr->f1c |= 1;
        if (spr->f06 < 0 || spr->f06 > 0x140)
            spr->f1c |= 1;
        return 1;
    }
    spr->f36--;

    if (spr->f38 <= 0) {
        vx = spr->f58;
        vy = spr->f5a;
        t = spr->f9a;
        dx = t->f04 - spr->f04;
        dy = t->f06 - spr->f06;
        halfw = (uint16_t)t->f10 < 4 ? 4 : t->f10;
        halfh = (uint16_t)t->f12 < 4 ? 4 : t->f12;

        if (dx > 6) {
            if (++vx > 6)
                vx = 6;
        } else if (dx < -6) {
            if (--vx < -6)
                vx = -6;
        } else if (vx > 0) {
            vx--;
        } else if (vx < 0) {
            vx++;
        }
        if (dy > 6) {
            if (++vy > 6)
                vy = 6;
        } else if (dy < -6) {
            if (--vy < -6)
                vy = -6;
        } else if (vy > 0) {
            vy--;
        } else if (vy < 0) {
            vy++;
        }

        if (vx == 0 && vy == 0 && (int16_t)(dy < 0 ? -dy : dy) < halfh
            && (int16_t)(dx < 0 ? -dx : dx) < halfw) {
            spr->f70 = 1;                   /* on the target: burst */
            spr->fa2 = sub_2_05aa;
            return 1;
        }
        spr->f58 = vx;
        spr->f5a = vy;
        /* the frame shows the direction, as on the keypad */
        if (vx <= -2) {
            if (vy <= -2)
                spr->f0e = 7;
            else if (vy >= 2)
                spr->f0e = 1;
            else
                spr->f0e = 4;
        } else if (vx >= 2) {
            if (vy <= -2)
                spr->f0e = 9;
            else if (vy >= 2)
                spr->f0e = 3;
            else
                spr->f0e = 6;
        } else if (vy < 0) {
            spr->f0e = 8;
        } else {
            spr->f0e = 2;
        }
        if (sub_2_5a18(10))
            spr->f38 = 1;
    } else {
        spr->f38--;
    }
    spr->f04 += spr->f58;
    spr->f06 += spr->f5a;
    if (spr->f04 < -0x32 || spr->f04 > 0x232)
        spr->f1c |= 1;
    if (spr->f06 < -0x32 || spr->f06 > 0x172)
        spr->f1c |= 1;
    return 1;
}

/* 2:7BF0: the player fires, by the power-up in use (g_2ea): 1 a big shot, 3 three shots, 4 a homing
 * shot, anything else one shot */
int sub_2_7bf0(WAPSPRITE *player)
{
    WAPSPRITE *s;

    if (g_2ea == 1) {
        s = WAP_AddSprite(g_29b2, sub_2_742e, 1, 4);
        if (!s)
            return 0;
        sub_2_852a(0x13);
        s->f04 = player->f04 - player->f5e;
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f5a = 0;
        s->f06 = player->f06 + player->f60;
        s->f64 = 4;
        s->f0c = 0x29;
    } else if (g_2ea == 3) {
        s = WAP_AddSprite(g_29b2, sub_2_742e, 1, 4);
        if (!s)
            return 0;
        sub_2_852a(0x13);
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f5a = 0;
        s->f06 = player->f06 + player->f60;
        s->f64 = 1;

        s = WAP_AddSprite(g_29b2, sub_2_742e, 1, 4);
        if (!s)
            return 0;
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f06 = player->f06 + player->f60;
        s->f5a = -1;
        s->f64 = 1;

        s = WAP_AddSprite(g_29b2, sub_2_742e, 1, 4);
        if (!s)
            return 0;
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f06 = player->f06 + player->f60;
        s->f5a = 1;
        s->f64 = 1;
    } else if (g_2ea == 4) {
        s = WAP_AddSprite(g_29b2, sub_2_78f8, 1, 4);
        if (!s)
            return 0;
        sub_2_852a(0x13);
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f5a = 0;
        s->f06 = player->f06 + player->f60;
        s->f64 = 1;
        s->f36 = 200;
        s->f38 = sub_2_59fc(5, 7);
        s->f9a = WAP_RandomSprite(g_29b2, 666);
    } else {
        s = WAP_AddSprite(g_29b2, sub_2_742e, 1, 4);
        if (!s)
            return 0;
        sub_2_852a(0x13);
        s->f56 = player->f5c;
        s->fb2 = sub_2_8056;
        if (s->f56 == 4) {
            s->f58 = -8;
            s->f04 = player->f04 - player->f5e;
        } else {
            s->f58 = 8;
            s->f04 = player->f04 + player->f5e;
        }
        s->f5a = 0;
        s->f06 = player->f06 + player->f60;
        s->f64 = 1;
    }
    /* the firing picture for a while */
    if (!(player->f74 & 0x80))
        player->f6c = 0;
    player->f74 |= 0x80;
    player->f36 = 9;
    return 1;
}

/* 2:8056: a shot that hit: drops away in an arc (table 0D1C) */
int sub_2_8056(WAPSPRITE *spr)
{
    int16_t i;

    if (spr->f6a != 3) {
        spr->f64 = 0;
        spr->f2e = 0;
        spr->f6a = 3;
        sub_2_852a(0x15);
    }
    spr->f06 += 6;
    i = spr->f2e;
    if (spr->f56 == 4)
        spr->f04 += g_d1c[i];
    else
        spr->f04 -= g_d1c[i];
    i++;
    if (g_d1c[i] == TBL_END)
        i--;
    spr->f2e = i;
    if (spr->f06 > 0x14a)
        spr->f1c |= 1;
    return 1;
}

/* 2:80DE: start the sound: WaveMix with the 23 effects opened (writing a WAVEMIX.INI into the
 * Windows folder if there is none), or sndPlaySound */
void sub_2_80de(HINSTANCE inst, HWND hwnd)
{
    char name[32];
    HFILE f;
    int16_t i;

    g_d5a = inst;
    g_d5c = hwnd;
    memset(g_12e2, 0, sizeof g_12e2);
    memset(g_1878, 0, sizeof g_1878);
    memset(g_2ac6, 0, sizeof g_2ac6);

    if (waveOutGetNumDevs() == 0) {
        g_d52 = 0;
        g_d4c = 0;
    } else {
        g_d52 = 1;
        sndPlaySound(NULL, 0);
    }
    if (!g_d4e)
        goto nomix;

    GetWindowsDirectory(g_28a6, 0xfa);
    strcat(g_28a6, "\\WAVEMIX.INI");
    f = _lopen(g_28a6, OF_READ);
    if (f != HFILE_ERROR) {
        _lclose(f);
    } else {
        WritePrivateProfileString("General", "ShowDevices", "0", "WAVEMIX.INI");
        WritePrivateProfileString("General", "WaveOutDevice", "-1", "WAVEMIX.INI");
        WritePrivateProfileString("Default", "Remix", "1", "WAVEMIX.INI");
        WritePrivateProfileString("Default", "GoodWavePos", "0", "WAVEMIX.INI");
        WritePrivateProfileString("Default", "WaveBlocks", "3", "WAVEMIX.INI");
        WritePrivateProfileString("Default", "WaveBlockLen", "1024", "WAVEMIX.INI");
        WritePrivateProfileString("Default", "SamplesPerSec", "11", "WAVEMIX.INI");
    }
    f = _lopen(g_28a6, OF_READ);
    if (f == HFILE_ERROR)
        goto nomix;
    _lclose(f);

    g_d56 = WaveMixInit();
    if (!g_d56)
        return;
    g_12d0.wSize = 0x12;
    g_12d0.hMixSession = g_d56;
    g_12d0.iChannel = 0;
    g_12d0.hWndNotify = NULL;
    g_12d0.dwFlags = WMIX_CLEARQUEUE | WMIX_USELRUCHANNEL | WMIX_HIGHPRIORITY;
    g_12d0.wLoops = 0;
    for (i = 1; i <= 23; i++) {
        sprintf(name, "GAME%02iWAV", i);
        g_12e2[i] = WaveMixOpenWave(g_d56, name, g_d5a, WMIX_RESOURCE);
    }
    g_d50 = 1;
    WaveMixOpenChannel(g_d56, 8, WMIX_OPENCOUNT);
    g_d54 = 1;
    if (g_d50 && g_d56)
        WaveMixActivate(g_d56, TRUE);
    return;

nomix:
    g_d50 = 0;
    g_d56 = NULL;
}

/* 2:82F0: stop the sound and free it all */
void sub_2_82f0(void)
{
    int16_t i;

    if (g_d50 && g_d56 && g_d54)
        WaveMixFlushChannel(g_d56, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);

    if (g_d56) {
        if (g_d50 && g_d56) {
            for (i = 0; i < g_d58; i++)
                if (g_2ba8[i])
                    WaveMixFreeWave(g_d56, g_2ba8[i]);
            g_d58 = 0;
        }
        WaveMixCloseChannel(g_d56, 8, WMIX_ALL);
        for (i = 1; i <= 23; i++)
            if (g_d56 && g_12e2[i])
                WaveMixFreeWave(g_d56, g_12e2[i]);
        WaveMixCloseSession(g_d56);
        g_d56 = NULL;
    } else {
        if (g_d50 && g_d56) {             /* (never: g_d56 is 0 here) */
            for (i = 0; i < g_d58; i++)
                if (g_2ba8[i])
                    WaveMixFreeWave(g_d56, g_2ba8[i]);
            g_d58 = 0;
        }
        for (i = 1; i <= 23; i++) {
            if (g_2ac6[i]) {
                GlobalUnlock(g_2ac6[i]);
                FreeResource(g_2ac6[i]);    /* (the handle is left set) */
            }
        }
    }
}

/* 2:8426: free the WAV files played through WaveMix */
void sub_2_8426(void)
{
    int16_t i;

    if (g_d50 && g_d56) {
        for (i = 0; i < g_d58; i++)
            if (g_2ba8[i])
                WaveMixFreeWave(g_d56, g_2ba8[i]);
        g_d58 = 0;
    }
}

/* 2:8476: play a WAV file (MICRO1.WAV) */
void sub_2_8476(const char *path)
{
    LPMIXWAVE wave;

    if (!path[0] || !g_d52 || !g_d4c)
        return;
    if (g_d50 && g_d56) {
        if (g_d58 >= 0x100)
            return;
        wave = WaveMixOpenWave(g_d56, path, g_d5a, WMIX_FILE);
        if (!wave)
            return;
        g_12d0.lpMixWave = wave;
        WaveMixPlay(&g_12d0);
        g_2ba8[g_d58] = wave;
        g_d58++;
    } else if (g_d52 && g_d4c) {
        sndPlaySound(path, SND_ASYNC);
    }
}

/* 2:850C: play a WAV file through sndPlaySound */
void sub_2_850c(const char *path)
{
    if (g_d52 && g_d4c)
        sndPlaySound(path, SND_ASYNC);
}

/* 2:852A: play sound effect n (1 to 23) */
void sub_2_852a(int16_t n)
{
    char mixname[32];
    char resname[32];
    HRSRC res;
    void *wav;

    if (!g_d4c)
        return;
    if (g_d50 && g_d56) {
        if (n < 1 || n > 23)
            return;
        if (!g_12e2[n]) {
            sprintf(mixname, "GAME%02iWAV", n);
            g_12e2[n] = WaveMixOpenWave(g_d56, mixname, g_d5a, WMIX_RESOURCE);
            if (!g_12e2[n])
                return;
        }
        g_12d0.lpMixWave = g_12e2[n];
        WaveMixPlay(&g_12d0);
        return;
    }
    if (n < 1 || n > 23)
        return;
    if (!g_2ac6[n]) {
        sprintf(resname, "Game%02iWav", n);
        res = FindResource(g_d5a, resname, "WAVE");
        if (!res)
            return;
        g_2ac6[n] = LoadResource(g_d5a, res);
        if (!g_2ac6[n])
            return;
        g_1878[n] = LockResource(g_2ac6[n]);
    }
    wav = g_1878[n];
    if (!wav) {
        FreeResource(g_2ac6[n]);            /* (the handle is left set) */
        return;
    }
    sndPlaySound((LPCSTR)wav, SND_ASYNC | SND_MEMORY);
}

/* 2:8658: play sound effect n (1 to 23) through sndPlaySound, whatever the settings */
void sub_2_8658(int16_t n)
{
    char resname[32];
    HRSRC res;
    void *wav;

    if (n < 1 || n > 23)
        return;
    if (!g_2ac6[n]) {
        sprintf(resname, "Game%02iWav", n);
        res = FindResource(g_d5a, resname, "WAVE");
        if (!res)
            return;
        g_2ac6[n] = LoadResource(g_d5a, res);
        if (!g_2ac6[n])
            return;
        g_1878[n] = LockResource(g_2ac6[n]);
    }
    wav = g_1878[n];
    if (!wav) {
        FreeResource(g_2ac6[n]);
        return;
    }
    sndPlaySound((LPCSTR)wav, SND_ASYNC | SND_MEMORY);
}

/* 2:8700: let WaveMix fill its buffers */
void sub_2_8700(void)
{
    if (g_d50 && g_d56 && g_d54)
        WaveMixPump();
}

/* 2:871C: WaveMix on (the game's window active) or off */
void sub_2_871c(int16_t active)
{
    g_d54 = active;
    if (g_d50 && g_d56)
        WaveMixActivate(g_d56, active);
}

/* 2:8740: stop the sounds playing */
void sub_2_8740(void)
{
    if (g_d50 && g_d56 && g_d54)
        WaveMixFlushChannel(g_d56, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);
}

/* 2:8772: Sound > Mix Effects: change between WaveMix and sndPlaySound, restarting the sound */
void sub_2_8772(int16_t usewavemix)
{
    int16_t i;

    if (usewavemix == g_d4e)
        return;

    if (g_d50 && g_d56 && g_d54)
        WaveMixFlushChannel(g_d56, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);
    if (g_d50 && g_d56) {
        for (i = 0; i < g_d58; i++)
            if (g_2ba8[i])
                WaveMixFreeWave(g_d56, g_2ba8[i]);
        g_d58 = 0;
    }

    g_d4e = usewavemix;

    if (g_d50 && g_d56 && g_d54)
        WaveMixFlushChannel(g_d56, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);
    if (g_d56) {
        if (g_d50 && g_d56) {
            for (i = 0; i < g_d58; i++)
                if (g_2ba8[i])
                    WaveMixFreeWave(g_d56, g_2ba8[i]);
            g_d58 = 0;
        }
        WaveMixCloseChannel(g_d56, 8, WMIX_ALL);
        for (i = 1; i <= 23; i++)
            if (g_d56 && g_12e2[i])
                WaveMixFreeWave(g_d56, g_12e2[i]);
        WaveMixCloseSession(g_d56);
        g_d56 = NULL;
    } else {
        if (g_d50 && g_d56) {
            for (i = 0; i < g_d58; i++)
                if (g_2ba8[i])
                    WaveMixFreeWave(g_d56, g_2ba8[i]);
            g_d58 = 0;
        }
        for (i = 1; i <= 23; i++) {
            if (g_2ac6[i]) {
                GlobalUnlock(g_2ac6[i]);
                FreeResource(g_2ac6[i]);
            }
        }
    }
    sub_2_80de(g_d5a, g_d5c);
}
