/* I_player.c: machine info, timer, utilities, objects' sprite procedures, the player and sound
 * (matching build). See src/game/I_player.c. */
#include "mm16.h"
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* damage stored as unsigned: then its constant stores do not share a register with f5a / box_left
 * (SpringboardProc, PlayerFire), as in the original. Not a header type: damage unsigned in all
 * of G_enemies.c breaks PuffProc, EnemyDieProc and BossDieProc. */
#define UDAMAGE(s) (*(unsigned FAR *)&(s)->damage)

/* flags and version are locals of their own blocks (they share a stack slot: frame 0x24), and
 * the colour count is 1 << min(max(...), 8), not a named local: so desktop/dc get di/si */
/* 2:5644 */
int Sys_GetMachineInfo(void)
{
    TEXTMETRIC tm;
    HWND desktop;
    HDC dc;

    g_win310 = 0;
    g_15d2 = 0;
    g_2b7e = 0;
    g_quitting = 0;
    g_15d4 = 0;
    g_skipFrameToggle = 0;
    g_1988 = 0;
    g_29be = 0;
    g_realMode = 0;

    {
        DWORD flags = GetWinFlags();
        if (!(flags & WF_STANDARD) && !(flags & WF_ENHANCED))
            g_realMode = 1;
    }

    desktop = GetDesktopWindow();
    dc = GetDC(desktop);
    if (!dc)
        goto fail;
    if (!GetTextMetrics(dc, &tm)) {
        ReleaseDC(desktop, dc);
        goto fail;
    }
    g_bitsPixel = GetDeviceCaps(dc, BITSPIXEL);
    g_planes = GetDeviceCaps(dc, PLANES);
    g_rasterCaps = GetDeviceCaps(dc, RASTERCAPS);
    g_paletteDevice = g_rasterCaps & RC_PALETTE;
    g_numColours = 1 << min(max(g_planes, g_bitsPixel), 8);
    ReleaseDC(desktop, dc);

    g_textHeight = tm.tmHeight + tm.tmDescent;
    g_charWidth = tm.tmAveCharWidth;
    g_screenHeight = GetSystemMetrics(SM_CYSCREEN);
    g_screenWidth = GetSystemMetrics(SM_CXSCREEN);

    {
        WORD version = (WORD)GetVersion();
        if ((int)(((BYTE *)&version)[0] << 8 | ((BYTE *)&version)[1]) >= 0x30a)
            g_win310 = 1;
    }

    if (!GetWindowsDirectory(g_winDir, 0x80))
        goto fail;
    if (!GetModuleFileName(g_instance, g_modulePath, 0x80))
        goto fail;
    _splitpath(g_winDir, g_winDrive, g_winDirPath, NULL, NULL);
    _splitpath(g_modulePath, g_exeDrive, g_exeDir, g_exeName, g_exeExt);
    return 1;
fail:
    return 0;
}

/* 2:5796 */
int Timer_Set(int ms)
{
    BOOL ok;

    if (g_dllTimerOk && ms != 55) {
        if (g_winTimerOn) {
            KillTimer(g_mainWnd, g_timerId);
            g_winTimerOn = 0;
        }
        if (g_dllTimerOn)
            TIMER_DONE();
        ok = TIMER_INIT(ms, 3, g_mainWnd);
        g_dllTimerOn = 1;
        if (ok)
            goto done;
    }
    if (g_dllTimerOn) {
        TIMER_DONE();
        g_dllTimerOn = 0;
    }
    if (!g_winTimerOn) {
        g_timerId = SetTimer(g_mainWnd, 1, 55, NULL);
        g_winTimerOn = 1;
    }
done:
    g_timerMs = ms;
    return 1;
}

/* 2:5828 */
int Util_AskYesNo(const char *caption, const char *text)
{
    if (MessageBox(g_mainWnd, text, caption, MB_YESNO | MB_ICONQUESTION) != IDYES)
        return 0;
    return 1;
}

/* 2:584e */
void Util_Wait(int seconds)
{
    DWORD until = GetTickCount() + 1000L * seconds;

    while (GetTickCount() < until)
        ;
}

/* 2:587e */
void Util_InfoBox(const char *text)
{
    MessageBox(NULL, text, "MicroMan", MB_ICONASTERISK);
}

/* 2:5894 */
void Util_DebugText(const char *text)
{
    RECT r;

    SetRect(&r, 10, 10, 800, 30);
    DrawText(g_wap->hdc, text, strlen(text), &r, 0);
}

/* 2:58e0 */
void Util_ErrorBox(const char *text)
{
    MessageBox(g_mainWnd, text, "MicroMan", MB_ICONHAND);
}

/* 2:58f8 */
void Util_DebugInt(const char *text, int value)
{
    char buf[128];

    sprintf(buf, "%s   %i", text, value);
    MessageBox(g_mainWnd, buf, "MicroMan", MB_ICONASTERISK);
}

/* 2:5926 */
void Util_DebugLong(const char *text, DWORD value)
{
    char buf[128];

    sprintf(buf, "%s   %lu", text, value);
    MessageBox(g_mainWnd, buf, "MicroMan", MB_ICONASTERISK);
}

/* 2:5956 */
int Util_FileExists(const char *path)
{
    HFILE f = _lopen(path, OF_READ);

    if (f != HFILE_ERROR) {
        _lclose(f);
        return 1;
    }
    return 0;
}

/* 2:597e */
int Util_ReplaceExt(char *name, const char *ext)
{
    int i = 0;
    char c;

    if ((int)strlen(name) <= 0)
        return 0;
    c = name[0];
    while (c != 0x5d00) {
        if (c == '.') {
            name[i] = 0;
            strcat(name, ext);
            return 1;
        }
        i++;
        c = name[i];
    }
    strcat(name, ext);
    return 1;
}

/* 2:59fc */
int Rand_Range(int lo, int hi)
{
    return rand() % (hi - lo + 1) + lo;
}

/* 2:5a18 */
int Rand_Chance(int pct)
{
    return rand() % 100 < pct;
}

/* differs: the shared 'spr->f92 = NULL' block is kept in another branch than the original's
 * (cross-jumping); the init block (width/height set first, box from spr->width/height, as an
 * early part placed last) and lds bx already match. */
/* 2:5a34 */
int PlatformProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->frame++;
        if ((unsigned)spr->frame > 4)
            spr->frame = 1;

        if (spr->dir == 4) {
            if (--spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 6;
                return 1;
            }
            spr->x--;
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f92->x--;
            }
        } else if (spr->dir == 6) {
            if (--spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 4;
                return 1;
            }
            spr->x++;
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f92->x++;
            }
        } else if (spr->dir == 8) {
            if (--spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 2;
                return 1;
            }
            spr->y--;
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f92->y--;
            }
        } else if (spr->dir == 2) {
            if (--spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 8;
                return 1;
            }
            spr->y++;
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f92->y++;
            }
        }
        return 1;
drop:
        spr->f92 = NULL;
        return 1;
    }
    spr->image = 0x16;
    spr->frame = 1;
    spr->width = 0x2a;
    spr->height = 5;
    spr->f2a = spr->f22;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height;
    spr->flags |= 0x50;
    spr->draw_flags |= 1;
    spr->state = 8;
    return 1;
}

/* differs: only the layout of the dir 2 block: the original tests f92 with je, the check block
 * (which dirs 4, 6, 8 jump to) falling through and 'y++' placed after it; with the label inside,
 * this build inverts the test and puts the check block last. Everything else (the f2a-- tail
 * kept in dir 8, the returns) matches. */
/* 2:5baa */
int PlatformStopProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->frame++;
        if ((unsigned)spr->frame > 4)
            spr->frame = 1;

        if (spr->dir == 4) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 6;
                return 1;
            }
            if (spr->f92)
                goto carried;
            spr->x--;
            goto moved;
        } else if (spr->dir == 6) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 4;
                return 1;
            }
            if (spr->f92)
                goto carried;
            spr->x++;
            goto moved;
        } else if (spr->dir == 8) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 2;
                return 1;
            }
            if (spr->f92)
                goto carried;
            spr->y--;
moved:
            spr->f2a--;
            return 1;
        } else if (spr->dir == 2) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 8;
                return 1;
            }
            if (spr->f92) {
carried:
                /* something is on it: wait while it can be carried */
                if (!(spr->f92->move_flags & 0x40))
                    spr->f92 = NULL;
                return 1;
            }
            spr->y++;
            spr->f2a--;
            return 1;
        }
        return 1;
    }
    spr->image = 0x16;
    spr->frame = 1;
    spr->width = 0x2a;
    spr->height = 5;
    spr->f2a = spr->f22;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height;
    spr->flags |= 0x50;
    spr->draw_flags |= 1;
    spr->state = 8;
    return 1;
}

/* 2:5ce0 */
int PlatformRideProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->frame++;
        if ((unsigned)spr->frame > 4)
            spr->frame = 1;

        if (spr->dir == 4) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 6;
                return 1;
            }
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f2a--;
                spr->x--;
                spr->f92->x--;
            }
        } else if (spr->dir == 6) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 4;
                return 1;
            }
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f2a--;
                spr->x++;
                spr->f92->x++;
            }
        } else if (spr->dir == 8) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 2;
                return 1;
            }
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f2a--;
                spr->y--;
                spr->f92->y--;
            }
        } else if (spr->dir == 2) {
            if (spr->f2a <= 0) {
                spr->f2a = spr->f22;
                spr->dir = 8;
                return 1;
            }
            if (spr->f92) {
                if (!(spr->f92->move_flags & 0x40))
                    goto drop;
                spr->f2a--;
                spr->y++;
                spr->f92->y++;
            }
        }
        return 1;
drop:
        spr->f92 = NULL;
        return 1;
    }
    spr->image = 0x16;
    spr->frame = 1;
    spr->width = 0x2a;
    spr->height = 5;
    spr->f2a = spr->f22;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height;
    spr->flags |= 0x50;
    spr->draw_flags |= 1;
    spr->state = 8;
    return 1;
}

/* 2:5e6a */
/* power-up: spins, collected by 2:5EAC */
int PowerUpProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->state = 0xb;
        spr->draw_flags |= 1;
        spr->flags |= 0x18;
        spr->proc_hit = PowerUpTouchProc;
    }
    spr->frame++;
    if ((unsigned)spr->frame > 4)
        spr->frame = 1;
    return 1;
}

/* 2:5eac */
/* the player touched a power-up: f26 is the kind (1 to 5), which lasts g_powerUpFrames frames */
int PowerUpTouchProc(WAPSPRITE FAR *spr)
{
    g_powerUp = spr->f26;
    g_powerUpFrames = spr->f28;
    g_powerUpFrames = 950;
    if (g_powerUp == 1) {
        g_powerUpFrames = 1900;
        Sound_Play(5);
    }
    if (g_powerUp == 2) {
        g_jumpLength = 0x1c;                      /* higher jumps */
        Sound_Play(6);
    }
    if (g_powerUp == 3)
        Sound_Play(7);
    if (g_powerUp == 4) {
        g_powerUpFrames += 950;
        Sound_Play(8);
    }
    if (g_powerUp == 5) {
        g_player->flags |= 0x10;
        g_player->draw_flags |= 0x80;
        g_invulnFrames = g_powerUpFrames;
        Sound_Play(9);
    }
    spr->flags |= 1;
    return 1;
}

/* differs: register choice: the original has spr in es:bx, g_player in ds:si (reloading ds from
 * g_player's segment before the second test) and the frame in cx; this build puts spr in ds:bx,
 * g_player in es:si and the frame in di and cx. The frame in a local (read once, stored once
 * after the zero test, energy + 1 compared unsigned with inc) is the original's shape. */
/* 2:5f54 */
int EnergyBarProc(WAPSPRITE FAR *spr)
{
    unsigned frame;

    if (spr->state == 1) {
        spr->state = 0xb;
        spr->draw_flags |= 1;
        spr->flags |= 0x10;
        spr->image = 0x30;
        spr->frame = 1;
        spr->wait = 8;
        spr->x = 0x0e;
        spr->y = 0x0a;
    }
    if (g_energyBar)
        spr->draw_flags &= ~0x20;
    else
        spr->draw_flags |= 0x20;
    if (g_player) {
        frame = spr->frame;
        if ((unsigned)(g_player->energy + 1) > frame)
            frame++;
        else if ((unsigned)(g_player->energy + 1) < frame)
            frame--;
        if (frame == 0)
            frame = 1;
        spr->frame = frame;
        if (frame > 11)
            spr->frame = 11;
        spr->wait = 1;
    }
    return 1;
}

/* 2:5fee */
/* teleporter: flickers, the player using it is handled by 2:6066 */
int TeleporterProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->state = 0xb;
        spr->draw_flags |= 1;
        spr->flags |= 0x18;
        spr->proc_hit = TeleporterTouchProc;
        spr->box_left = 0xd;
        spr->box_right = 0x11;
        spr->box_top = 0;
        spr->box_bottom = 0xa;
    }
    spr->frame = Rand_Range(1, 4);
    spr->wait = Rand_Range(0, 2);
    return 1;
}

/* 2:6066 */
/* teleporter in use: the player shrinks away (f70 0x16), goes to (f26, f28), and grows
 * back (f70 0xD). A teleporter to x 999 ends the game. */
int TeleporterTouchProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *s;
    int v;

    if (spr->state == 0xb) {
        if (g_player->hit_state != 1) {
            spr->proc = spr->proc_default;
            return 1;
        }
        spr->state = 0x16;
        spr->f2a = 0x14;
        g_player->proc = NULL;
        v = g_player->x - 0x13;
        g_player->clip_left = v < 0 ? 0 : v;
        g_player->clip_right = g_player->x + 0x13;
        g_player->clip_top = g_player->y - 0x13;
        g_player->clip_bottom = g_player->y + 0x13;
        spr->f22 = g_player->flags;
        g_player->flags |= 0x10;
        Sound_Play(10);
    } else if (spr->state == 0x16) {
        if (--spr->f2a <= 0) {
            spr->state = 0xd;
            spr->wait = 0xa;
            spr->f2a = 0x14;
            if (spr->f26 == 999) {
                g_player->flags |= 1;
                g_player->draw_flags |= 0x20;
                g_player->clip_left = -1;
                g_player->x = 0;
                g_player->y = 0;
                spr->proc = spr->proc_default;
                spr->state = 0xb;
                g_noGame = 1;
                s = WAP_AddSprite(g_wap, GameEndProc, 1, 7);
                if (s) {
                    s->wait = 100;
                    s->state = 0xb;
                    s->f2a = 500;
                    s->step = 0;
                    s->image = 0x2d;
                    s->frame = 1;
                    s->draw_flags |= 0x20;
                    s->x = 0x100;
                    s->y = 0x82;
                }
                return 1;
            }
            g_player->x = spr->f26;
            g_player->y = spr->f28;
            g_player->clip_left = g_player->x + 1;
            g_player->clip_right = g_player->x;
            g_player->clip_top = g_player->y;
            g_player->clip_bottom = g_player->y;
        }
        g_player->clip_left++;
        g_player->clip_right--;
        g_player->clip_top++;
        g_player->clip_bottom--;
    } else if (spr->state == 0xd) {
        if (--spr->f2a <= 0) {
            spr->state = 0xb;
            spr->proc = spr->proc_default;
            g_player->proc = g_player->proc_default;
            g_player->clip_left = -1;
            g_player->flags = spr->f22;
        } else {
            g_player->clip_left--;
            g_player->clip_right++;
            g_player->clip_top--;
            g_player->clip_bottom++;
        }
    }
    return 1;
}

/* 2:62e4 */
/* energy pick-up (image 0x37 small, 0x38 big), collected by 2:633C */
int EnergyItemProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->state = 0xb;
        spr->draw_flags |= 1;
        spr->flags |= 0x18;
        spr->proc_hit = EnergyItemTouchProc;
    }
    spr->frame++;
    if (spr->image == 0x37) {
        if ((unsigned)spr->frame <= 6)
            return 1;
    } else if (spr->image == 0x38) {
        if ((unsigned)spr->frame <= 9)
            return 1;
    }
    spr->frame = 1;
    return 1;
}

/* 2:633c */
/* the player touched an energy pick-up */
int EnergyItemTouchProc(WAPSPRITE FAR *spr)
{
    if (spr->image == 0x37)
        g_player->energy += 3;
    if (spr->image == 0x38)
        g_player->energy += 7;
    g_player->energy = g_player->energy > 10 ? 10 : g_player->energy;
    Sound_Play(0xd);
    spr->flags |= 1;
    return 1;
}

/* differs: only the frame store of state 0x13: the original reloads spr with les si,[bp+6],
 * stores the frame through es and reads it back from ds:[si+0xe] for the three tests; this build
 * stores through ds and tests the register. Matched: the state-0x10 'f92 = NULL' as a goto
 * target in the second branch, the init block after 'return 1' (its own mov ax,1), UDAMAGE
 * (immediate zeros). */
/* 2:6394 */
int SpringboardProc(WAPSPRITE FAR *spr)
{
    int frame;

    if (spr->state != 1) {
        if (spr->state == 0xb) {
            if (spr->f92) {
                spr->wait = 1;
                spr->state = 0x10;
            }
        } else if (spr->state == 0x10) {
            if (spr->frame == 3) {
                spr->frame = 4;
                spr->box_top = 0x12;
                spr->wait = 2;
                if (spr->f92) {
                    if (spr->f92->move_flags & 0x40)
                        spr->f92->y += 7;
                    else
                        goto drop;
                }
            } else {
                spr->frame = 5;
                spr->box_top = 0x16;
                spr->wait = 3;
                spr->state = 0xf;
                if (spr->f92) {
                    if (spr->f92->move_flags & 0x40)
                        spr->f92->y += 4;
                    else
drop:
                        spr->f92 = NULL;
                }
            }
        } else if (spr->state == 0xf) {
            spr->frame = 1;
            spr->box_top = 0;
            if (spr->f92) {
                if (spr->f92->move_flags & 0x40) {
                    spr->f92->y -= 0x16;
                    g_longJump = 1;
                    g_longJumpCount = 0;
                    spr->f92->state = 4;
                    spr->f92->jump_count = 0;
                    spr->f92->jump_step = 0;
                }
                spr->f92 = NULL;
            }
            spr->wait = 1;
            spr->step = 0;
            spr->state = 0x13;
            Sound_Play(0xf);
        } else if (spr->state == 0x13) {
            frame = g_springFrames[spr->step++];
            if (frame == TBL_END) {
                spr->frame = 3;
            spr->state = 1;
        } else {
            spr->frame = frame;
            if (spr->frame == 1)
                spr->box_top = 0;
            else if (spr->frame == 2)
                spr->box_top = 7;
            else if (spr->frame == 3)
                spr->box_top = 0xb;
        }
    }
    return 1;
    }
    spr->frame = 3;
    spr->width = 0x13;
    spr->height = 0x22;
    UDAMAGE(spr) = 0;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0xb;
    spr->box_bottom = spr->height;
    spr->flags |= 0x50;
    spr->draw_flags |= 1;
    spr->state = 0xb;
    return 1;
}

/* 2:65b4 */
/* save-game disk, used by 2:6602 */
int SaveDiskProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->box_left = 5;
        spr->box_right = 0x14;
        spr->box_top = 3;
        spr->box_bottom = 0x16;
        spr->proc_hit = SaveDiskTouchProc;
        spr->flags |= 0x18;
        spr->state = 0xb;
        spr->step = 0;
    }
    return 1;
}

/* 2:6602 */
/* the player touched the save-game disk: save the game (menu command 1311) with the
 * player moved by (f26, f28), where the restored game starts */
int SaveDiskTouchProc(WAPSPRITE FAR *spr)
{
    g_player->x += spr->f26;
    g_player->y += spr->f28;
    SendMessage(g_mainWnd, WM_COMMAND, 1311, 0);
    g_player->x -= spr->f26;
    g_player->y -= spr->f28;
    spr->flags |= 1;
    return 1;
}

/* 2:6666 */
/* block that comes and goes: changes the room tile under it to f26, then back to f28.
 * f22 is the wait (random when 0). */
int FlipTileProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->state = 0xd;
        spr->step = 0;
        spr->wait = spr->f22;
        if (spr->wait == 0)
            spr->wait = Rand_Range(0x14, 0x32);
        spr->draw_flags |= 0x20;
        spr->f58 = (int)((unsigned)spr->x / g_wap->tile_width);
        spr->f5a = (int)((unsigned)spr->y / g_wap->tile_height);
        return 1;
    }
    if (spr->state == 0xd) {
        spr->draw_flags &= ~0x20;
        if (g_blockOnFrames[spr->step] == TBL_END) {
            WAP_SetTile(g_wap, spr->f58, spr->f5a, spr->f26);
            spr->state = 0xe;
            spr->step = 0;
            spr->wait = spr->f22;
            if (spr->wait == 0)
                spr->wait = Rand_Range(5, 0x32);
            spr->draw_flags |= 0x20;
        }
        spr->frame = g_blockOnFrames[spr->step];
    } else {
        spr->draw_flags &= ~0x20;
        if (g_blockOffFrames[spr->step] == TBL_END) {
            WAP_SetTile(g_wap, spr->f58, spr->f5a, spr->f28);
            spr->state = 0xd;
            spr->step = 0;
            spr->wait = spr->f22;
            if (spr->wait == 0)
                spr->wait = Rand_Range(0x14, 0x3c);
            spr->draw_flags |= 0x20;
        }
        spr->frame = g_blockOffFrames[spr->step];
    }
    spr->step++;
    return 1;
}

/* 2:67cc */
/* invisible: now and then changes a random room tile of kind 1 to 3 to a random one of 1 to 4
 * (the flickering computer screens) */
int TileFlickerProc(WAPSPRITE FAR *spr)
{
    int x, y, tile;

    spr->image = 0;
    spr->frame = 0;
    spr->draw_flags |= 0x20;
    spr->wait = Rand_Range(0x32, 0xfa);
    if (!Rand_Chance(99)) {
        x = Rand_Range(0, 0xf);
        y = Rand_Range(0, 0xf);
        tile = WAP_GetTile(g_wap, x, y);
        if (tile != 0 && (unsigned)tile < 4)
            WAP_SetTile(g_wap, x, y, Rand_Range(1, 4));
    }
    return 1;
}

/* 2:6866 */
/* decoration animated from table 0AA8 at a random pace */
int DemoDecorProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->state = 0xb;
        spr->step = 0;
        spr->image = 0x2c;
        spr->frame = 1;
        spr->wait = 0x19;
        spr->draw_flags |= 1;
        spr->flags |= 0x10;
        spr->f22 = 0;
        spr->x = 0x100;
        spr->y = 0x37;
        return 1;
    }
    spr->frame = g_decorFrames[spr->step];
    spr->step++;
    spr->wait = spr->f22;
    if (g_decorFrames[spr->step] == TBL_END) {
        spr->step = 0;
        spr->wait = Rand_Range(0xa, 0x19);
        spr->f22 = Rand_Range(0, 2);
    }
    return 1;
}

/* GAME_OVER_TYPES: in the game-over block (here and in PlayerDieProc) the original loads 1 into ax
 * and zero again afterwards: it does not keep the 0 in ax for g_busy and g_vehiclePasses. Storing
 * those two as unsigned gives exactly that. Not a header type (unsigned there breaks
 * MainWndProc), so the cause is not known; the casts reproduce it. */
/* 2:690c */
/* the end of the game (and of a life lost for good): the Monolith (image 0x2D) and the
 * MicroMan animation of table 0AC0, with music MICRO1.M03; a key or the time running out ends it */
int GameEndProc(WAPSPRITE FAR *spr)
{
    int v;

    if (spr->state == 1) {
        spr->wait = 0x19;
        spr->state = 0xb;
        spr->f2a = 0x2aa;
        spr->f22 = 0;
        spr->step = 0;
        spr->image = 0x2b;
        spr->frame = 0;
        spr->draw_flags |= 0x21;
        spr->x = 0x100;
        spr->y = 0x82;
        g_endingSprite = spr;
        Music_Stop();
        return 1;
    }
    spr->draw_flags &= ~0x20;
    if (spr->f2a == 500 && spr->image == 0x2d) {
        spr->f2a--;
        spr->wait = 0x23;
        spr->frame = 0;
        PostMessage(g_mainWnd, WM_COMMAND, 844, 0);
        return 1;
    }
    spr->f2a--;
    if (spr->f2a == 0x276)
        Music_Play("MICRO1.M03");
    if (spr->f2a <= 0 || g_keyJump || g_keyFire || g_keyFire2) {
        spr->flags |= 1;
        g_inGame = 0;
        g_musicPokesEnding = 0;
        g_demoRunning = 0;
        g_titleShowing = 1;
        g_noGame = 1;
        g_musicPokesEnding = 1;
        g_titleStage = -1;
        *(unsigned *)&g_busy = 0;            /* see GAME_OVER_TYPES above */
        *(unsigned *)&g_vehiclePasses = 0;
    }
    if (spr->image != 0x2d) {
        v = g_endingAnim[spr->step++];
        if (v == 99) {
            spr->wait = 0xa;
            return 1;
        }
        if ((unsigned)v >= 0x29) {
            spr->image = 0x2f;
            spr->frame = v - 0x28;
        } else if ((unsigned)v >= 0x18) {
            spr->image = 0x2e;
            spr->frame = v - 0x17;
        } else {
            spr->image = 0x2b;
            spr->frame = v;
        }
        if (g_endingAnim[spr->step] == TBL_END) {
            spr->step = 0;
            spr->wait = 0xa;
            spr->f22 ^= 1;
        }
        spr->wait = 0;                       /* (overrides the 0xA just set) */
        return 1;
    }
    spr->frame = g_monolithFrames[spr->step];
    spr->step++;
    if (g_monolithFrames[spr->step] == TBL_END) {
        spr->step = 0;
        spr->wait = Rand_Range(0xa, 0x28);
    }
    return 1;
}

/* f72 and move_flags are stored as ints here: the original keeps the 0 in ax from f72 on for the
 * box/body fields and f2a (all int), so in this function they have the same type. The header
 * has them unsigned (G_enemies.c needs f72 unsigned next to state): see the report. */
#define INT_F72(s) (*(int FAR *)&(s)->f72)
#define INT_MOVE_FLAGS(s) (*(int FAR *)&(s)->move_flags)
/* 2:6ab8 */
int PlayerInit(WAPSPRITE FAR *spr)
{
    spr->image = 1;
    spr->frame = 0xd;
    spr->width = 10;
    spr->height = 0x22;
    spr->jump_count = 0;
    spr->jump_rise = 5;
    spr->jump_len = 10;
    spr->jump_table = g_playerJumpSteps;
    spr->fall_count = 0;
    spr->fall_accel = 2;
    spr->fall_max = 8;
    spr->fall_table = g_playerFallSteps;
    spr->state = 2;
    spr->prev_state = -1;
    INT_F72(spr) = 0;
    INT_MOVE_FLAGS(spr) = 0;
    spr->proc = PlayerProc;
    spr->proc_default = PlayerProc;
    spr->proc_hit = PlayerHurtProc;
    spr->proc_killed = PlayerDieProc;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height - 4;
    spr->body_left = 0;
    spr->body_right = spr->width;
    spr->body_top = 0;
    spr->body_bottom = spr->height - 1;
    spr->clip_left = -1;
    spr->gun_x = 0x11;
    spr->gun_y = -7;
    spr->f2a = 0;
    spr->anim_step = 0;
    g_jumpLength = 7;
    g_powerUp = 0;
    g_stillFrames = 0;
    return 1;
}

/* differs: matches up to 2:7019 (the init block placed last as the else of 'state != 1',
 * move_flags &= ~0x80 / ~0x18: byte ands). From there: the original lays out the movement
 * chain as ladder (6), left, right, else (with a 'state == 7' test: ducking keeps its state),
 * then the jump/fall (4, 5) block last, falling into the state switch (a real switch: sub/dec
 * chain, the standing default first). Putting 4/5 last as the else of 'state != 4 && != 5' was
 * tried: this build then puts the switch right after the ladder block. Not done yet. */
/* 2:6bc4 */
/* the player. f70 is the state: 2 standing, 3 walking, 4 jumping, 5 falling, 6 on a ladder,
 * 7 ducking, 0x63 appearing. The keys are g_keyLeft left, g_keyRight right, g_keyUp up, g_keyDown down, g_keyJump
 * jump, g_keyFire and g_keyFire2 fire. */
int PlayerProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {

    /* the power-up running out */
    if (g_powerUpFrames > 0) {
        if (--g_powerUpFrames == 0) {
            g_jumpLength = 7;
            if (g_powerUp == 5) {
                spr->hit_state &= 0xffef;
                spr->draw_flags &= 0xff7f;
            }
            g_powerUp = 0;
        }
    }
    if ((unsigned)spr->fall_count > 500)           /* fallen too far */
        spr->proc = spr->proc_killed;
    if (g_stillFrames > 10000)                     /* stood still too long */
        spr->proc = spr->proc_killed;

    spr->prev_state = spr->state;
    spr->timer--;
    spr->timer2--;
    if (spr->timer == 0 && (spr->move_flags & 0x80)) {
        spr->prev_state = 0;
        spr->move_flags &= ~0x80;
    }
    if (g_invulnFrames > 0) {
        g_invulnFrames--;
    } else if (g_invulnFrames == 0) {
        spr->flags &= 0xffef;
        spr->draw_flags &= 0xff7f;
        g_invulnFrames = -1;
    }

    if (spr->state == 0x63) {                 /* appearing: the box grows */
        if (++spr->f2a > 0x11) {
            spr->state = 2;
            spr->clip_left = -1;
            return 1;
        }
        if (spr->f2a & 1) {
            spr->clip_left--;
            spr->clip_right++;
        }
        spr->clip_top--;
        spr->clip_bottom++;
        return 1;
    }

    if (g_keyLeft) {
        spr->facing = 4;
        spr->draw_flags |= 4;
    } else if (g_keyRight) {
        spr->facing = 6;
        spr->draw_flags &= ~4;
    }

    /* out of the room: into the next one, if there is one */
    if (spr->x >= 0x201) {
        if (WAP_ChangeRoom(g_wap, WAP_GetRoomRight(g_wap))) {
            WAP_StoreAllObjects(g_wap);
            WAP_DelSprites(g_wap, 0x62);
            WAP_SpawnRoomObjects(g_wap);
            spr->x = 0;
        }
    }
    if (spr->x <= -1) {
        if (WAP_ChangeRoom(g_wap, WAP_GetRoomLeft(g_wap))) {
            WAP_StoreAllObjects(g_wap);
            WAP_DelSprites(g_wap, 0x62);
            WAP_SpawnRoomObjects(g_wap);
            spr->x = 0x200;
        }
    }
    if (spr->y >= 0x146) {
        if (WAP_ChangeRoom(g_wap, WAP_GetRoomDown(g_wap))) {
            WAP_StoreAllObjects(g_wap);
            WAP_DelSprites(g_wap, 0x62);
            WAP_SpawnRoomObjects(g_wap);
            spr->y = 0;
        }
    }
    if (spr->y <= -6) {
        if (WAP_ChangeRoom(g_wap, WAP_GetRoomUp(g_wap))) {
            WAP_StoreAllObjects(g_wap);
            WAP_DelSprites(g_wap, 0x62);
            WAP_SpawnRoomObjects(g_wap);
            spr->y = 0x140;
        }
    }

    if (g_keyFire) {
        g_fireLatch = 1;
        PlayerFire(spr);
    } else if (g_keyFire2) {
        g_fireLatch2 = 1;
        PlayerFire(spr);
    }

    if (g_keyUp)
        spr->move_flags |= 1;
    else
        spr->move_flags &= ~1;
    if (g_keyDown) {
        spr->move_flags |= 0x18;
    } else {
        spr->move_flags &= ~0x18;
        if (spr->state == 7)
            spr->state = 2;
    }

    if (g_keyJump && (spr->state == 3 || spr->state == 2)) {
        spr->state = 4;
        spr->jump_count = 0;
        spr->jump_step = 0;
        Sound_Play(0x12);
    } else if (g_keyJump && spr->state == 4 && (unsigned)spr->jump_count < (unsigned)g_jumpLength) {
        spr->jump_step = 0;                       /* jump held: higher */
    } else if (g_longJump) {                    /* thrown by a spring board */
        spr->jump_step = 0;
        if (g_longJumpCount++ > 0x14)
            g_longJump = 0;
    } else if (spr->state == 4) {
        g_jumpLatch = 1;
    }

    if (g_keyJump && spr->state == 6 && !g_keyUp && !g_keyDown) {
        spr->state = 5;                       /* jump off the ladder */
        spr->fall_count = 0;
        spr->fall_step = 0;
        g_jumpLatch = 1;
    }

    if (spr->state == 4 || spr->state == 5) {
        g_moveX = spr->x;
        g_moveY = spr->y;
        if (g_keyLeft)
            g_moveX -= g_walkSpeed;
        else if (g_keyRight)
            g_moveX += g_walkSpeed;
        WAP_MoveInRoom(g_wap, spr, g_moveX, g_moveY);
        spr->frame = 0xf;
    } else if (spr->state == 6) {
        g_moveX = spr->x;
        g_moveY = spr->y;
        if (g_keyUp) {
            g_moveY -= g_climbSpeed;
            spr->frame = g_climbUpFrames[spr->anim_step];
            spr->anim_step++;
            if ((int)spr->frame == TBL_END) {
                spr->anim_step = 1;
                spr->frame = g_climbUpFrames[0];
            }
        } else if (g_keyDown) {
            g_moveY += g_climbSpeed;
            spr->frame = g_climbDownFrames[spr->anim_step];
            spr->anim_step++;
            if ((int)spr->frame == TBL_END) {
                spr->anim_step = 1;
                spr->frame = g_climbDownFrames[0];
            }
        }
        WAP_MoveInRoom(g_wap, spr, g_moveX, g_moveY);
    } else if (g_keyLeft && spr->x > -10) {
        if (spr->state == 2)
            spr->state = 3;
        WAP_MoveInRoom(g_wap, spr, spr->x - g_walkSpeed, spr->y);
        if (spr->state != 2) {
            spr->frame = g_walkFrames[spr->anim_step];
            spr->anim_step++;
            if ((int)spr->frame == TBL_END) {
                spr->anim_step = 1;
                spr->frame = g_walkFrames[0];
            }
        }
    } else if (g_keyRight && spr->x < 0x20a) {
        if (spr->state == 2)
            spr->state = 3;
        WAP_MoveInRoom(g_wap, spr, spr->x + g_walkSpeed, spr->y);
        if (spr->state != 2) {
            spr->frame = g_walkFrames[spr->anim_step];
            spr->anim_step++;
            if ((int)spr->frame == TBL_END) {
                spr->anim_step = 1;
                spr->frame = g_walkFrames[0];
            }
        }
    } else {
        if (spr->state == 3)
            spr->state = 2;
        WAP_MoveInRoom(g_wap, spr, spr->x, spr->y);
    }

    /* the picture and the boxes for the new state */
    switch (spr->state) {
    case 3:
        g_stillFrames = 0;
        if (spr->prev_state == 3)
            return 1;
        spr->image = 1;
        if (spr->move_flags & 0x80)
            spr->image = 2;
        break;
    case 4:
        g_stillFrames = 0;
        if (spr->prev_state == 4)
            return 1;
        spr->image = 1;
        spr->frame = 0xf;
        if (spr->move_flags & 0x80)
            spr->image++;
        break;
    case 5:
        g_stillFrames = 0;
        if (spr->prev_state == 5)
            return 1;
        spr->image = 1;
        spr->frame = 0xf;
        if (spr->move_flags & 0x80)
            spr->image++;
        break;
    case 6:
        g_stillFrames = 0;
        if (spr->prev_state == 6)
            return 1;
        spr->image = 3;
        spr->frame = 1;
        if (spr->move_flags & 0x80)
            spr->image++;
        spr->box_left = 0;
        spr->box_right = spr->width;
        spr->box_top = 0;
        spr->box_bottom = spr->height - 4;
        spr->body_left = 0;
        spr->body_right = spr->width;
        spr->body_top = 0;
        spr->body_bottom = spr->height - 1;
        spr->gun_x = 0x16;
        spr->gun_y = -8;
        return 1;
    case 7:
        g_stillFrames = 0;
        if (spr->prev_state == 7)
            return 1;
        spr->image = 1;
        spr->frame = 0xe;
        if (spr->move_flags & 0x80)
            spr->image++;
        spr->box_left = 0;
        spr->box_right = spr->width;
        spr->box_top = 7;
        spr->box_bottom = spr->height - 4;
        spr->body_left = 0;
        spr->body_right = spr->width;
        spr->body_top = 7;
        spr->body_bottom = spr->height - 1;
        spr->gun_x = 0x11;
        spr->gun_y = 1;
        return 1;
    default:                                /* standing: counts how long */
        g_stillFrames++;
        if (spr->prev_state == 2)
            return 1;
        spr->image = 1;
        spr->frame = 0xd;
        if (spr->move_flags & 0x80)
            spr->image++;
        break;
    }
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height - 4;
    spr->body_left = 0;
    spr->body_right = spr->width;
    spr->body_top = 0;
    spr->body_bottom = spr->height - 1;
    spr->gun_x = 0x11;
    spr->gun_y = -7;
    return 1;
    }
    g_player = spr;
    spr->image = 1;
    spr->frame = 0xd;
    spr->x = 0x33;
    spr->y = 0xf2;
    spr->width = 10;
    spr->height = 0x22;
    spr->jump_count = 0;
    spr->jump_rise = 5;
    spr->jump_len = 0xa;
    spr->jump_table = g_playerJumpSteps;
    spr->fall_count = 0;
    spr->fall_accel = 2;
    spr->fall_max = 8;
    spr->fall_table = g_playerFallSteps;
    spr->state = 0x63;
    INT_F72(spr) = 0;
    INT_MOVE_FLAGS(spr) = 0;
    spr->facing = 6;
    spr->proc_hit = PlayerHurtProc;
    spr->proc_killed = PlayerDieProc;
    spr->energy = 0xa;
    spr->box_left = 0;
    spr->box_right = spr->width;
    spr->box_top = 0;
    spr->box_bottom = spr->height - 4;
    spr->body_left = 0;
    spr->body_right = spr->width;
    spr->body_top = 0;
    spr->body_bottom = spr->height - 1;
    spr->clip_left = spr->x;
    spr->clip_right = spr->x - 1;
    spr->clip_top = spr->y;
    spr->clip_bottom = spr->y;
    spr->gun_x = 0x11;
    spr->gun_y = -7;
    spr->f2a = 0;
    spr->wait = 4;
    spr->anim_step = 0;
    g_jumpLength = 7;
    g_powerUp = 0;
    g_stillFrames = 0;
    return 1;
}

/* 2:742e */
int PlayerShotProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        if (spr->image == 0x29) {
            spr->frame++;
            if ((unsigned)spr->frame > 4)
                spr->frame = 1;
        }
        spr->x += spr->f58;
        spr->y += spr->f5a;
        if (spr->x > 0x20a)
            spr->flags |= 1;
        if (spr->x < -10)
            spr->flags |= 1;
    } else {
        if (spr->image == 0)
            spr->image = 0x15;
        spr->frame = 1;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        if (spr->damage == 0)
            spr->damage = 1;
        spr->draw_flags |= 1;
    }
    return 1;
}

/* 2:74ba */
/* the player is hit (procedure while hurt): flashes (table 0CC8), then is safe for a while */
int PlayerHurtProc(WAPSPRITE FAR *spr)
{
    if (spr->hit_state == 1) {
        spr->hit_state = 2;
        spr->flags |= 0x10;
        spr->f22 = spr->image;
        spr->f24 = spr->frame;
        spr->image = 5;
        spr->step2 = 0;
        Sound_Play(0x14);
    }
    if (g_hurtFrames[spr->step2] == TBL_END) {
        g_invulnFrames = 0x32;
        spr->draw_flags |= 0x80;
        spr->hit_state = 1;
        spr->proc = spr->proc_default;
        spr->image = spr->f22;
        spr->frame = spr->f24;
        if (spr->state == 6 || spr->state == 4) {
            spr->state = 5;
            spr->fall_count = 0;
            spr->fall_step = 0;
            spr->image = 1;
            spr->frame = 0xf;
        }
    } else {
        spr->frame = g_hurtFrames[spr->step2];
        spr->step2++;
    }
    return 1;
}

/* the game-over block: see GAME_OVER_TYPES at GameEndProc */
/* 2:7572 */
/* the player dies: bursts into explosions (f70 0xC), falls off the screen (0xA), and the
 * game ends (menu command 839 and the end sprite 2:690C) */
int PlayerDieProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *s;
    int x, y, i;

    if (spr->hit_state != 3) {
        spr->state = 0xc;
        spr->hit_state = 3;
        spr->flags |= 0x10;
        spr->step = 0;
        spr->f2a = 0x19;
        spr->energy = 0;
        spr->image = 5;
        spr->frame = 1;
        Sound_Play(2);
        g_titleMusicCount = 2;
    }
    if (spr->state == 0xc) {
        x = (int)(((unsigned)spr->width >> 1) + spr->x);
        y = (int)(((unsigned)spr->height >> 1) + spr->y);
        x -= Rand_Range(0, spr->width);
        y -= Rand_Range(0, spr->height);
        s = WAP_AddSprite(g_wap, SmallPuffProc, 1, 6);
        if (s) {
            s->x = x;
            s->y = y;
        }
        if (spr->f2a-- <= 0) {
            spr->state = 0xa;
            spr->step = 0;
        }
    } else if (spr->state == 0xa) {
        if (spr->step == 0)
            spr->clip_left = -1;
        spr->draw_flags |= 2;
        spr->draw_flags &= ~1;
        if (g_deathFallSteps[spr->step] == TBL_END)
            spr->step--;
        spr->y += g_deathFallSteps[spr->step];
        spr->step++;
        if ((unsigned)(((unsigned)spr->height >> 1) + 0x23a) < (unsigned)spr->y) {
            spr->flags |= 1;
            g_noGame = 1;
            g_musicPokesEnding = 1;
            SendMessage(g_mainWnd, WM_COMMAND, 839, 0);
            if (!WAP_AddSprite(g_wap, GameEndProc, 1, 7)) {
                g_inGame = 0;
                g_musicPokesEnding = 0;
                g_demoRunning = 0;
                g_titleShowing = 1;
                g_noGame = 1;
                g_musicPokesEnding = 1;
                g_titleStage = -1;
                *(unsigned *)&g_busy = 0;
                *(unsigned *)&g_vehiclePasses = 0;
            }
        }
    }
    return 1;
}

/* differs: the original keeps 0 in ax from f72 on and uses cx as the temporary (see PlayerInit). */
/* 2:7722 */
/* the player of the demo (title screen): presses keys at random */
int DemoPlayerProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->image = 1;
        spr->frame = 0xd;
        spr->x = 0x100;
        spr->y = 0x7a;
        spr->width = 8;
        spr->height = 0x22;
        spr->jump_count = 0;
        spr->jump_rise = 5;
        spr->jump_len = 0xa;
        spr->jump_table = g_playerJumpSteps;
        spr->fall_count = 0;
        spr->fall_accel = 2;
        spr->fall_max = 8;
        spr->fall_table = g_playerFallSteps;
        spr->state = 0x63;
        INT_F72(spr) = 0;
        INT_MOVE_FLAGS(spr) = 0;
        spr->facing = 6;
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->energy = 1000;
        spr->box_left = 0;
        spr->box_right = spr->width;
        spr->box_top = 1;
        spr->box_bottom = spr->height - 4;
        spr->body_left = 0;
        spr->body_right = spr->width;
        spr->body_top = 0;
        spr->body_bottom = spr->height - 1;
        spr->clip_left = spr->x;
        spr->clip_right = spr->x - 1;
        spr->clip_top = spr->y;
        spr->clip_bottom = spr->y;
        spr->gun_x = 0x11;
        spr->gun_y = -7;
        spr->f2a = 0;
        spr->wait = 4;
        spr->anim_step = 0;
        g_player = spr;
        return 1;
    }
    g_stillFrames = 0;
    if (g_keyJump) {
        if (Rand_Chance(20))
            g_keyJump = 0;
    }
    g_keyFire = 0;
    if (Rand_Chance(15)) {
        g_keyLeft = 0;
        g_keyRight = 0;
        g_keyUp = 0;
        if (g_keyDown) {
            if (Rand_Chance(30))
                g_keyDown = 0;
        }
        if (Rand_Chance(20))
            g_keyLeft = 1;
        if (Rand_Chance(20))
            g_keyRight = 1;
        if (Rand_Chance(5))
            g_keyUp = 1;
        if (Rand_Chance(5))
            g_keyDown = 1;
        if (Rand_Chance(5))
            g_keyJump = 1;
    }
    return PlayerProc(spr);
}

/* differs: only the start: the original loads spr with les si and keeps es through the init
 * block; this build loads si and es apart and reloads es before the two timer2 tests (8 bytes
 * more). It comes from the target test (any spr->target->... there does it, a plain !spr->target
 * gives les si); its forms tried (&&/||, nested if with goto) change nothing. The rest matches
 * (shifted): abs() for the distances, max(unsigned, 4) for the half sizes (sbb), no local for the
 * target (lds di once). */
/* 2:78f8 */
/* the homing shot (power-up 4): steers at its target (f9a), picking a new one now and then */
int HomingShotProc(WAPSPRITE FAR *spr)
{
    int vx, vy, halfh, halfw, dx, dy;

    if (spr->state == 1) {
        spr->image = 0x23;
        spr->frame = spr->dir;
        spr->width = 5;
        spr->height = 5;
        spr->damage = 1;
        spr->draw_flags |= 1;
        spr->state = 8;
        if (spr->timer2 < 0 || spr->timer2 > 0x200)
            spr->timer2 = 0;
        if (!spr->target)
            spr->timer2 = 0x34a;
    }
    if (!spr->target || (spr->target->flags & 4) || spr->target->id == -1) {
        spr->target = WAP_RandomSprite(g_wap, 666);  /* 666: any enemy, at random */
        spr->timer2 = 1;
    }
    if (spr->timer == 0) {                    /* time is up: burst */
        spr->state = 1;
        spr->proc = SmallPuffProc;
        spr->timer--;
    }
    if (spr->timer < 0) {
        spr->x += spr->f58;
        spr->y += spr->f5a;
        if (spr->x < 0 || spr->x > 0x200)
            spr->flags |= 1;
        if (spr->y < 0 || spr->y > 0x140)
            spr->flags |= 1;
        return 1;
    }
    spr->timer--;

    if (spr->timer2 <= 0) {
        vx = spr->f58;
        vy = spr->f5a;
        dx = spr->target->x - spr->x;
        dy = spr->target->y - spr->y;
        halfw = max((unsigned)spr->target->width, 4);
        halfh = max((unsigned)spr->target->height, 4);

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

        if (vx == 0 && vy == 0 && abs(dy) < halfh && abs(dx) < halfw) {
            spr->state = 1;                   /* on the target: burst */
            spr->proc = SmallPuffProc;
            return 1;
        }
        spr->f58 = vx;
        spr->f5a = vy;
        /* the frame shows the direction, as on the keypad */
        if (vx <= -2) {
            if (vy <= -2)
                spr->frame = 7;
            else if (vy >= 2)
                spr->frame = 1;
            else
                spr->frame = 4;
        } else if (vx >= 2) {
            if (vy <= -2)
                spr->frame = 9;
            else if (vy >= 2)
                spr->frame = 3;
            else
                spr->frame = 6;
        } else if (vy < 0) {
            spr->frame = 8;
        } else {
            spr->frame = 2;
        }
        if (Rand_Chance(10))
            spr->timer2 = 1;
    } else {
        spr->timer2--;
    }
    spr->x += spr->f58;
    spr->y += spr->f5a;
    if (spr->x < -0x32 || spr->x > 0x232)
        spr->flags |= 1;
    if (spr->y < -0x32 || spr->y > 0x172)
        spr->flags |= 1;
    return 1;
}

/* differs: only si/di: the original keeps s in si and player in di, this build the other way
 * round (the unexplained si/di case; a register local, a second local and a local copy of player
 * do not change it). Everything else matches, with damage unsigned (UDAMAGE). */
/* 2:7bf0 */
/* the player fires, by the power-up in use (g_powerUp): 1 a big shot, 3 three shots, 4 a homing
 * shot, anything else one shot */
int PlayerFire(WAPSPRITE FAR *player)
{
    WAPSPRITE FAR *s;

    if (g_powerUp == 1) {
        s = WAP_AddSprite(g_wap, PlayerShotProc, 1, 4);
        if (!s)
            return 0;
        Sound_Play(0x13);
        s->x = player->x - player->gun_x;
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->f5a = 0;
        s->y = player->y + player->gun_y;
        UDAMAGE(s) = 4;
        s->image = 0x29;
    } else if (g_powerUp == 3) {
        s = WAP_AddSprite(g_wap, PlayerShotProc, 1, 4);
        if (!s)
            return 0;
        Sound_Play(0x13);
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->f5a = 0;
        s->y = player->y + player->gun_y;
        UDAMAGE(s) = 1;

        s = WAP_AddSprite(g_wap, PlayerShotProc, 1, 4);
        if (!s)
            return 0;
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->y = player->y + player->gun_y;
        s->f5a = -1;
        UDAMAGE(s) = 1;

        s = WAP_AddSprite(g_wap, PlayerShotProc, 1, 4);
        if (!s)
            return 0;
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->y = player->y + player->gun_y;
        s->f5a = 1;
        UDAMAGE(s) = 1;
    } else if (g_powerUp == 4) {
        s = WAP_AddSprite(g_wap, HomingShotProc, 1, 4);
        if (!s)
            return 0;
        Sound_Play(0x13);
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->f5a = 0;
        s->y = player->y + player->gun_y;
        UDAMAGE(s) = 1;
        s->timer = 200;
        s->timer2 = Rand_Range(5, 7);
        s->target = WAP_RandomSprite(g_wap, 666);
    } else {
        s = WAP_AddSprite(g_wap, PlayerShotProc, 1, 4);
        if (!s)
            return 0;
        Sound_Play(0x13);
        s->dir = player->facing;
        s->proc_killed = PlayerShotHitProc;
        if (s->dir == 4) {
            s->f58 = -8;
            s->x = player->x - player->gun_x;
        } else {
            s->f58 = 8;
            s->x = player->x + player->gun_x;
        }
        s->f5a = 0;
        s->y = player->y + player->gun_y;
        UDAMAGE(s) = 1;
    }
    /* the firing picture for a while */
    if (!(player->move_flags & 0x80))
        player->prev_state = 0;
    player->move_flags |= 0x80;
    player->timer = 9;
    return 1;
}

/* 2:8056 */
int PlayerShotHitProc(WAPSPRITE FAR *spr)
{
    if (spr->hit_state != 3) {
        spr->damage = 0;
        spr->step = 0;
        spr->hit_state = 3;
        Sound_Play(0x15);
    }
    spr->y += 6;
    if (spr->dir == 4)
        spr->x += g_shotDropSteps[spr->step];
    else
        spr->x -= g_shotDropSteps[spr->step];
    spr->step++;
    if (g_shotDropSteps[spr->step] == TBL_END)
        spr->step--;
    if (spr->y > 0x14a)
        spr->flags |= 1;
    return 1;
}



/* the MIXPLAYPARAMS stores become two 32-bit moves only with STRICT (hWndNotify a pointer) */
/* 2:80de */
void Sound_Init(HINSTANCE inst, HWND hwnd)
{
    char name[32];
    HFILE f;
    int i;

    g_soundInst = inst;
    g_soundWnd = hwnd;
    memset(g_effectWaves, 0, sizeof g_effectWaves);
    memset(g_waveData, 0, sizeof g_waveData);
    memset((void *)g_waveRes, 0, sizeof g_waveRes);

    if (waveOutGetNumDevs() == 0) {
        g_waveDevice = 0;
        g_soundOn = 0;
    } else {
        g_waveDevice = 1;
        sndPlaySound(NULL, 0);
    }
    if (!g_useWaveMix)
        goto nomix;

    GetWindowsDirectory(g_waveMixIniPath, 0xfa);
    strcat(g_waveMixIniPath, "\\WAVEMIX.INI");
    f = _lopen(g_waveMixIniPath, OF_READ);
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
    f = _lopen(g_waveMixIniPath, OF_READ);
    if (f == HFILE_ERROR)
        goto nomix;
    _lclose(f);

    g_waveMix = WaveMixInit();
    if (!g_waveMix)
        return;
    g_mixPlayParams.wSize = 0x12;
    g_mixPlayParams.hMixSession = g_waveMix;
    g_mixPlayParams.iChannel = 0;
    g_mixPlayParams.hWndNotify = NULL;
    g_mixPlayParams.dwFlags = WMIX_CLEARQUEUE | WMIX_USELRUCHANNEL | WMIX_HIGHPRIORITY;
    g_mixPlayParams.wLoops = 0;
    for (i = 1; i <= 23; i++) {
        sprintf(name, "GAME%02iWAV", i);
        g_effectWaves[i] = WaveMixOpenWave(g_waveMix, name, g_soundInst, WMIX_RESOURCE);
    }
    g_waveMixOn = 1;
    WaveMixOpenChannel(g_waveMix, 8, WMIX_OPENCOUNT);
    g_waveMixActive = 1;
    if (g_waveMixOn && g_waveMix)
        WaveMixActivate(g_waveMix, TRUE);
    return;

nomix:
    g_waveMixOn = 0;
    g_waveMix = NULL;
}

/* 2:82f0 */
void Sound_Done(void)
{
    int i;
    int j;
    LPMIXWAVE w;

    if (g_waveMixOn && g_waveMix && g_waveMixActive)
        WaveMixFlushChannel(g_waveMix, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);

    if (g_waveMix) {
        if (g_waveMixOn && g_waveMix) {
            for (i = 0; i < g_extraWaveCount; i++)
                if ((w = g_extraWaves[i]) != NULL)
                    WaveMixFreeWave(g_waveMix, w);
            g_extraWaveCount = 0;
        }
        WaveMixCloseChannel(g_waveMix, 8, WMIX_ALL);
        for (j = 1; j <= 23; j++)
            if (g_waveMix && g_effectWaves[j])
                WaveMixFreeWave(g_waveMix, g_effectWaves[j]);
        WaveMixCloseSession(g_waveMix);
        g_waveMix = NULL;
    } else {
        if (g_waveMixOn && g_waveMix) {
            for (i = 0; i < g_extraWaveCount; i++)
                if ((w = g_extraWaves[i]) != NULL)
                    WaveMixFreeWave(g_waveMix, w);
            g_extraWaveCount = 0;
        }
        for (j = 1; j <= 23; j++) {
            if (g_waveRes[j]) {
                GlobalUnlock(g_waveRes[j]);
                FreeResource(g_waveRes[j]);
            }
        }
    }
}

/* 2:8426 */
void Sound_FreeFiles(void)
{
    int i;
    LPMIXWAVE w;

    if (g_waveMixOn && g_waveMix) {
        for (i = 0; i < g_extraWaveCount; i++)
            if ((w = g_extraWaves[i]) != NULL)
                WaveMixFreeWave(g_waveMix, w);
        g_extraWaveCount = 0;
    }
}

/* 2:8476 */
void Sound_PlayFile(const char *path)
{
    LPMIXWAVE wave;

    if (!path[0] || !g_waveDevice || !g_soundOn)
        return;
    if (g_waveMixOn && g_waveMix) {
        if (g_extraWaveCount >= 0x100)
            return;
        wave = WaveMixOpenWave(g_waveMix, path, g_soundInst, WMIX_FILE);
        if (!wave)
            return;
        g_mixPlayParams.lpMixWave = wave;
        WaveMixPlay(&g_mixPlayParams);
        g_extraWaves[g_extraWaveCount] = wave;
        g_extraWaveCount++;
    } else if (g_waveDevice && g_soundOn) {
        sndPlaySound(path, SND_ASYNC);
    }
}

/* 2:850c */
void Sound_PlayFileSnd(const char *path)
{
    if (g_waveDevice && g_soundOn)
        sndPlaySound(path, SND_ASYNC);
}

/* 2:852a */
void Sound_Play(int n)
{
    char mixname[32];
    char resname[32];
    HRSRC res;

    if (!g_soundOn)
        return;
    if (g_waveMixOn && g_waveMix) {
        if (n < 1 || n > 23)
            return;
        if (!g_effectWaves[n]) {
            sprintf(mixname, "GAME%02iWAV", n);
            g_effectWaves[n] = WaveMixOpenWave(g_waveMix, mixname, g_soundInst, WMIX_RESOURCE);
            if (!g_effectWaves[n])
                return;
        }
        g_mixPlayParams.lpMixWave = g_effectWaves[n];
        WaveMixPlay(&g_mixPlayParams);
        return;
    }
    if (n < 1 || n > 23)
        return;
    if (!g_waveRes[n]) {
        sprintf(resname, "Game%02iWav", n);
        res = FindResource(g_soundInst, resname, "WAVE");
        if (!res)
            return;
        g_waveRes[n] = LoadResource(g_soundInst, res);
        if (!g_waveRes[n])
            return;
        g_waveData[n] = LockResource(g_waveRes[n]);
    }
    if (!g_waveData[n]) {
        FreeResource(g_waveRes[n]);
        return;
    }
    sndPlaySound((LPCSTR)g_waveData[n], SND_ASYNC | SND_MEMORY);
}

/* 2:8658 */
void Sound_PlayAlways(int n)
{
    char resname[32];
    HRSRC res;

    if (n < 1 || n > 23)
        return;
    if (!g_waveRes[n]) {
        sprintf(resname, "Game%02iWav", n);
        res = FindResource(g_soundInst, resname, "WAVE");
        if (!res)
            return;
        g_waveRes[n] = LoadResource(g_soundInst, res);
        if (!g_waveRes[n])
            return;
        g_waveData[n] = LockResource(g_waveRes[n]);
    }
    if (!g_waveData[n]) {
        FreeResource(g_waveRes[n]);
        return;
    }
    sndPlaySound((LPCSTR)g_waveData[n], SND_ASYNC | SND_MEMORY);
}

/* 2:8700 */
void Sound_Pump(void)
{
    if (g_waveMixOn && g_waveMix && g_waveMixActive)
        WaveMixPump();
}

/* 2:871c */
void Sound_Activate(int active)
{
    g_waveMixActive = active;
    if (g_waveMixOn && g_waveMix)
        WaveMixActivate(g_waveMix, active);
}

/* 2:8740 */
void Sound_Stop(void)
{
    if (g_waveMixOn && g_waveMix && g_waveMixActive)
        WaveMixFlushChannel(g_waveMix, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);
}

/* 2:8772 */
void Sound_SetWaveMix(int usewavemix)
{
    int i;
    int j;
    LPMIXWAVE w;

    if (usewavemix == g_useWaveMix)
        return;

    if (g_waveMixOn && g_waveMix && g_waveMixActive)
        WaveMixFlushChannel(g_waveMix, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);
    if (g_waveMixOn && g_waveMix) {
        for (i = 0; i < g_extraWaveCount; i++)
            if ((w = g_extraWaves[i]) != NULL)
                WaveMixFreeWave(g_waveMix, w);
        g_extraWaveCount = 0;
    }

    g_useWaveMix = usewavemix;


    if (g_waveMixOn && g_waveMix && g_waveMixActive)
        WaveMixFlushChannel(g_waveMix, 0, WMIX_ALL);
    else
        sndPlaySound(NULL, 0);

    if (g_waveMix) {
        if (g_waveMixOn && g_waveMix) {
            for (i = 0; i < g_extraWaveCount; i++)
                if ((w = g_extraWaves[i]) != NULL)
                    WaveMixFreeWave(g_waveMix, w);
            g_extraWaveCount = 0;
        }
        WaveMixCloseChannel(g_waveMix, 8, WMIX_ALL);
        for (j = 1; j <= 23; j++)
            if (g_waveMix && g_effectWaves[j])
                WaveMixFreeWave(g_waveMix, g_effectWaves[j]);
        WaveMixCloseSession(g_waveMix);
        g_waveMix = NULL;
    } else {
        if (g_waveMixOn && g_waveMix) {
            for (i = 0; i < g_extraWaveCount; i++)
                if ((w = g_extraWaves[i]) != NULL)
                    WaveMixFreeWave(g_waveMix, w);
            g_extraWaveCount = 0;
        }
        for (j = 1; j <= 23; j++) {
            if (g_waveRes[j]) {
                GlobalUnlock(g_waveRes[j]);
                FreeResource(g_waveRes[j]);
            }
        }
    }
    Sound_Init(g_soundInst, g_soundWnd);
}
