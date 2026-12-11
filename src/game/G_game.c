/* G_game.c: MicroMan's game code, 2:0000 to 2:3698 of MICRO1.EXE.
 *
 * The first part is the behaviour procedures of the game's sprites: each is called once a frame with
 * its sprite (WAPSPRITE.fa2 holds the current one) and returns 1. A procedure first sees its sprite
 * with f70 == 1 (just created) and sets it up. Then come WinMain, the window class and the
 * instance set-up.
 *
 * Sprite fields used here (offset names until they are understood):
 *   f04, f06   x, y (the view is 512 x 320; a sprite off it by 10 pixels is removed)
 *   f0a        a saved y
 *   f0c, f0e   image, frame
 *   f10, f12   width, height
 *   f16        a delay
 *   f1c        flags: bit 0 remove the sprite, bit 4 hit (no more hits), bit 2 ...
 *   f1e        flags: bit 0 drawn unclipped, bit 1 flipped top to bottom, bit 2 flipped left
 *              to right (facing right), bit 5 not drawn
 *   f2a, f2c, f2e  counters; f2e is often an index into a movement table ended by 0xDCBA
 *   f56        direction as on the keypad: 4 left, 6 right, 7 9 1 3 diagonals
 *   f6a        hit state: 1 normal, 2, 3 dying
 *   f70        state: 1 new, others per procedure
 *   fa2, fa6   the current behaviour procedure and the one to go back to
 *   faa, fb2   procedures called when touched and when shot
 */
#include "game.h"

#include <string.h>


/* 2:0000: walks back and forth between f22 and f24 (frames 1 to 8), with two hit boxes */
int sub_2_0000(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->fc2 = 5;
        spr->fc6 = 0x32 - 5;
        spr->fc4 = 4;
        spr->fc8 = 0x1c;
        spr->fca = 0;
        spr->fce = 0x32;
        spr->fcc = 0;
        spr->fd0 = 0x1f;
        spr->f7e = 0;
        spr->f7c = 5;
        spr->f80 = 10;
        spr->f8a = 0;
        spr->f88 = 2;
        spr->f8c = 8;
        spr->f70 = 3;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f12 = 0x20;
        spr->f10 = 0x32;
        return 1;
    }
    if (spr->f70 == 3) {
        spr->f0e++;
        if (spr->f0e == 5 && sub_2_5a18(75))
            spr->f0e = 1;
        if (spr->f0e > 8)
            spr->f0e = 1;
        if (spr->f56 == 4) {
            spr->f1e &= ~4;
            spr->f04--;
            if ((uint16_t)spr->f04 < spr->f22)
                spr->f56 = 6;
        } else {
            spr->f1e |= 4;
            spr->f04++;
            if ((uint16_t)spr->f04 > spr->f24)
                spr->f56 = 4;
        }
    }
    return 1;
}

/* 2:0122: a shot flying straight in one of eight directions */
int sub_2_0122(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x15;
        spr->f0e = 4;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f7e = 0;
        spr->f7c = 5;
        spr->f80 = 10;
        spr->f8a = 0;
        spr->f88 = 2;
        spr->f8c = 8;
        spr->f70 = 8;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->f64 = 1;
        spr->f1e |= 1;
        return 1;
    }
    switch (spr->f56) {
    case 6:
        spr->f04 += 8;
        if (spr->f04 > 0x20a)
            spr->f1c |= 1;
        break;
    case 9:
        spr->f04 += 7;
        spr->f06 -= 7;
        if (spr->f04 > 0x20a)
            spr->f1c |= 1;
        if (spr->f06 < -10)
            spr->f1c |= 1;
        break;
    case 1:
        spr->f04 -= 7;
        spr->f06 += 7;
        if (spr->f04 < -10)
            spr->f1c |= 1;
        if (spr->f06 > 0x14a)
            spr->f1c |= 1;
        break;
    case 3:
        spr->f04 += 7;
        spr->f06 += 7;
        if (spr->f04 > 0x20a)
            spr->f1c |= 1;
        if (spr->f06 > 0x14a)
            spr->f1c |= 1;
        break;
    case 7:
        spr->f04 -= 7;
        spr->f06 -= 7;
        if (spr->f04 < -10)
            spr->f1c |= 1;
        if (spr->f06 < -10)
            spr->f1c |= 1;
        break;
    default:
        spr->f04 -= 8;
        if (spr->f04 < -10)
            spr->f1c |= 1;
        break;
    }
    return 1;
}

/* 2:0230: a shot thrown up in an arc: up for a random time, over the top, then down */
int sub_2_0230(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x15;
        spr->f0e = 4;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->f64 = 1;
        spr->f1e |= 1;
        spr->f2a = sub_2_59fc(5, 20);
        spr->f2e = 0;
        return 1;
    }
    if (spr->f2a > 0 && spr->f2a != 9999) {
        spr->f2a--;
        if (spr->f56 == 4)
            spr->f04 -= 4;
        else
            spr->f04 += 4;
        spr->f06 -= 6;
    } else if (spr->f2a == 0) {
        if (spr->f56 == 4)
            spr->f04 -= 3;
        else
            spr->f04 += 3;
        spr->f06 += g_1a2[spr->f2e];
        spr->f2e++;
        if (g_1a2[spr->f2e] == TBL_END)
            spr->f2a = 9999;
    } else if (spr->f2a == 9999) {
        if (spr->f56 == 4)
            spr->f04 -= 4;
        else
            spr->f04 += 4;
        spr->f06 += 6;
        if (spr->f06 > 0x14a)
            spr->f1c |= 1;
    }
    return 1;
}

/* 2:0336: a shot that flies level, bobbing up and down (table at DS:017E) */
int sub_2_0336(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x15;
        spr->f0e = 4;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        spr->f72 = 0;
        spr->f74 = 0;
        spr->f64 = 1;
        spr->f1e |= 1;
        spr->f2e = sub_2_59fc(0, 8);
        return 1;
    }
    if (spr->f56 == 6) {
        spr->f04 += 8;
        if (spr->f04 > 0x20a)
            spr->f1c |= 1;
    } else {
        spr->f04 -= 8;
        if (spr->f04 < -10)
            spr->f1c |= 1;
    }
    spr->f06 += g_17e[spr->f2e];
    spr->f2e++;
    if (g_17e[spr->f2e] == TBL_END)
        spr->f2e = 0;
    return 1;
}

/* 2:03dc: a shot moving by (f58, f5a) each frame */
int sub_2_03dc(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x15;
        spr->f0e = 4;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        spr->f64 = 1;
        spr->f1e |= 1;
        return 1;
    }
    spr->f04 += spr->f58;
    spr->f06 += spr->f5a;
    if (spr->f04 > 0x20a)
        spr->f1c |= 1;
    if (spr->f04 < -10)
        spr->f1c |= 1;
    return 1;
}

/* 2:043e: touched: the first time a puff at (f52, f54) and a pause; the next time back to normal */
int sub_2_043e(WAPSPRITE *spr)
{
    WAPSPRITE *puff;

    if (spr->f6a == 1) {
        spr->f6a = 2;
        puff = WAP_AddSprite(g_29b2, sub_2_0540, 1, 6);
        if (puff) {
            puff->f04 = spr->f52;
            puff->f06 = spr->f54;
        }
        spr->f16 = 5;
    } else {
        spr->f1c &= ~0x10;
        spr->f6a = 1;
        spr->fa2 = spr->fa6;
    }
    return 1;
}

/* 2:04bc: a puff at (f52, f54), then straight back to the normal procedure, which runs now */
int sub_2_04bc(WAPSPRITE *spr)
{
    WAPSPRITE *puff;

    puff = WAP_AddSprite(g_29b2, sub_2_0540, 1, 6);
    if (puff) {
        puff->f04 = spr->f52;
        puff->f06 = spr->f54;
    }
    spr->f16 = 0;
    spr->f1c &= ~0x10;
    spr->f6a = 1;
    spr->fa2 = spr->fa6;
    spr->fa2(spr);
    return 1;
}

/* 2:0540: a puff (image 0x1A) with a sound, frames from the table at DS:01B4 */
int sub_2_0540(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->f0c = 0x1a;
        spr->f0e = 1;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        spr->f64 = 0;
        spr->f2e = 0;
        sub_2_852a(0x16);
    }
    spr->f0e = g_1b4[spr->f2e];
    spr->f2e++;
    if (spr->f2e > 5) {
        spr->f1c |= 1;
        spr->f2e = 5;
    }
    return 1;
}

/* 2:05aa: a short puff without sound (four frames) */
int sub_2_05aa(WAPSPRITE *spr)
{
    uint16_t step = spr->f2e;

    if (spr->f70 == 1) {
        spr->f0c = 0x1a;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f70 = 8;
        step = 0;
        spr->f64 = 0;
    }
    spr->f0e = g_1b4[step];
    step++;
    if (step > 3) {
        spr->f1c |= 1;
        spr->f2e = 5;
    } else {
        spr->f2e = step;
    }
    return 1;
}

/* 2:0608: shot: puffs all over it for 50 frames, then it falls off the screen */
int sub_2_0608(WAPSPRITE *spr)
{
    int16_t x, y;
    uint16_t i;
    WAPSPRITE *puff;

    if (spr->f6a != 3) {
        spr->f70 = 0xc;
        spr->f6a = 3;
        spr->f1c |= 0x10;
        spr->f2e = 0;
        spr->f64 = 0;
        spr->f20 |= 0x4000;
        sub_2_852a(3);
        spr->f2a = 50;
    }
    if (spr->f70 == 0xc) {
        x = (spr->f10 >> 1) + spr->f04;
        y = (spr->f12 >> 1) + spr->f06;
        x -= sub_2_59fc(0, spr->f10);
        y -= sub_2_59fc(0, spr->f12);
        puff = WAP_AddSprite(g_29b2, sub_2_05aa, 1, 6);
        if (puff) {
            puff->f04 = x;
            puff->f06 = y;
        }
        if (spr->f2a-- <= 0) {
            spr->f70 = 0xa;
            spr->f2e = 0;
            spr->f16 = 5;
        }
    } else {
        if (spr->f2e == 0)
            spr->fba = 0xffff;
        spr->f1e |= 2;
        spr->f1e &= ~1;
        i = spr->f2e;
        if (g_1f0[i] == TBL_END)
            i--;
        spr->f06 += g_1f0[i];
        i++;
        spr->f2e = i;
        if ((uint16_t)((spr->f12 >> 1) + 0x14a) < (uint16_t)spr->f06)
            spr->f1c |= 1;
    }
    return 1;
}

/* 2:0740: shot (a big one): puffs for 55 frames, falls, then at the bottom flashes colour 15 and
 * keeps puffing at the right of the screen for a while */
int sub_2_0740(WAPSPRITE *spr)
{
    int16_t x, y;
    uint16_t i;
    WAPSPRITE *puff;

    if (spr->f6a != 3) {
        spr->f70 = 0xc;
        spr->f6a = 3;
        spr->f1c |= 0x10;
        spr->f2e = 0;
        spr->f64 = 0;
        sub_2_852a(3);
        spr->f2a = 55;
    }
    if (spr->f70 == 0xc) {
        x = (spr->f10 >> 1) + spr->f04;
        y = (spr->f12 >> 1) + spr->f06;
        x -= sub_2_59fc(10, spr->f10 - 10);
        y -= sub_2_59fc(20, spr->f12 - 10);
        puff = WAP_AddSprite(g_29b2, sub_2_05aa, 1, 6);
        if (puff) {
            puff->f04 = x;
            puff->f06 = y;
        }
        if (spr->f2a-- <= 0) {
            spr->f70 = 0xa;
            spr->f2e = 0;
            spr->f16 = 5;
        }
    } else if (spr->f70 == 0xa) {
        if (spr->f2e == 0)
            spr->fba = 0xffff;
        spr->f1e |= 2;
        spr->f1e &= ~1;
        i = spr->f2e;
        if (g_1f0[i] == TBL_END)
            i--;
        spr->f06 += g_1f0[i];
        i++;
        spr->f2e = i;
        if ((uint16_t)((spr->f12 >> 1) + 0x14a) < (uint16_t)spr->f06) {
            spr->f1e |= 0x20;
            spr->f70 = 0x63;
            spr->f16 = 20;
            spr->f2a = 0;
        }
    } else if (spr->f70 == 0x63) {
        switch (spr->f2a) {
        case 50:
            sub_1_9dea(g_29b2, 15, 3, 1);
            break;
        case 52:
            sub_1_9dea(g_29b2, 15, 2, 1);
            sub_1_9dea(g_29b2, 15, 4, 1);
            break;
        case 54:
            sub_1_9dea(g_29b2, 15, 5, 1);
            sub_1_9dea(g_29b2, 15, 1, 1);
            break;
        case 56:
            sub_1_9dea(g_29b2, 15, 0, 0x12);
            sub_1_9dea(g_29b2, 15, 6, 0x33);
            break;
        }
        spr->f2a++;
        if (spr->f2a > 75)
            spr->f1c |= 1;
        x = sub_2_59fc(0x1e1, 0x1fe);
        y = sub_2_59fc(5, 0x87);
        puff = WAP_AddSprite(g_29b2, sub_2_05aa, 1, 6);
        if (puff) {
            puff->f04 = x;
            puff->f06 = y;
        }
    }
    return 1;
}

/* 2:0990: shot: two puffs, falls off the screen, then comes back from the left at the height it
 * was hit */
int sub_2_0990(WAPSPRITE *spr)
{
    int16_t x, y, n;
    uint16_t i, state;
    WAPSPRITE *puff;

    state = spr->f70;
    if (state != 0xc && state != 0xa) {
        state = 0xc;
        spr->f6a = 3;
        spr->f1c |= 0x10;
        spr->f2e = 0;
        spr->f0a = spr->f06;
    }
    spr->f70 = state;
    if (state == 0xc) {
        for (n = 0; n < 2; n++) {
            x = (spr->f10 >> 1) + spr->f04;
            y = (spr->f12 >> 1) + spr->f06;
            x -= sub_2_59fc(0, spr->f10);
            y -= sub_2_59fc(0, spr->f12);
            puff = WAP_AddSprite(g_29b2, sub_2_0540, 1, 6);
            if (puff) {
                puff->f04 = x;
                puff->f06 = y;
                puff->f16 = sub_2_59fc(0, 5) + n;
            }
        }
        spr->f16 = 0xa;
        spr->f70 = 0xa;
        spr->f2e = 0;
    } else {
        if (spr->f2e == 0)
            spr->fba = 0xffff;
        spr->f1e |= 2;
        spr->f1e &= ~1;
        i = spr->f2e;
        if (g_1f0[i] == TBL_END)
            i--;
        spr->f06 += g_1f0[i];
        i++;
        spr->f2e = i;
        if ((uint16_t)((spr->f12 >> 1) + 0x14a) < (uint16_t)spr->f06) {
            spr->f1e &= ~2;
            spr->f1c &= ~0x10;
            spr->f70 = 1;
            spr->f6a = 1;
            spr->fa2 = spr->fa6;
            spr->f06 = spr->f0a;
            spr->f04 = -spr->f10;
        }
    }
    return 1;
}

/* |a - b| as the original computed it: 16-bit, compared unsigned */
static uint16_t dist16(int16_t a, int16_t b)
{
    int16_t d = (int16_t)(a - b);
    return (uint16_t)(d < 0 ? -d : d);
}

/* 2:0b0c: rises out of the floor for f2a frames, fires f2c shots (2 to 4) towards the player,
 * then sinks back */
int sub_2_0b0c(WAPSPRITE *spr)
{
    uint16_t n;
    WAPSPRITE *shot;

    if (spr->f70 == 1) {
        spr->f70 = 0xf;
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->fba = 0;
        spr->fbe = 0x1ff;
        spr->fbc = 0;
        spr->fc0 = spr->f24;
        spr->f2e = 0;
        spr->f16 = spr->f22;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(40, 100);
        if (spr->f2c == 0)
            spr->f2c = sub_2_59fc(2, 4);
        spr->f1c |= 0x14;
        spr->f1e |= 0x20;
    } else if (spr->f70 == 0xf) {
        spr->f06--;
        spr->f1e &= ~0x20;
        spr->f1c &= ~0x14;
        n = spr->f2e++;
        if ((uint16_t)spr->f2a < n) {
            spr->f70 = 0x11;
        } else if (spr->f04 > g_29b6->f04) {
            spr->f5c = 4;
            spr->f1e &= ~4;
        } else {
            spr->f5c = 6;
            spr->f1e |= 4;
        }
    } else if (spr->f70 == 0x11) {
        n = spr->f34++;
        if ((uint16_t)spr->f2c < n) {
            spr->f70 = 0x10;
            spr->f2e = 0;
        } else {
            if (spr->f5c == 4) {
                shot = WAP_AddSprite(g_29b2, sub_2_0122, 1, 5);
                if (shot) {
                    shot->f04 = spr->f04 - spr->f5e;
                    shot->f06 = spr->f06 - spr->f60;
                    shot->f56 = 4;
                }
            } else {
                shot = WAP_AddSprite(g_29b2, sub_2_0122, 1, 5);
                if (shot) {
                    shot->f04 = spr->f04 + spr->f5e;
                    shot->f06 = spr->f06 - spr->f60;
                    shot->f56 = 6;
                }
            }
            spr->f16 = sub_2_59fc(8, 16);
        }
    } else if (spr->f70 == 0x10) {
        spr->f06++;
        spr->f1c &= ~0x14;
        n = spr->f2e++;
        if ((uint16_t)spr->f2a < n) {
            spr->f70 = 1;
            spr->f34 = 0;
        }
    }
    return 1;
}

/* 2:0d26: opens (frames 1 to 5), fires up to three shots aimed at the player's height, closes */
int sub_2_0d26(WAPSPRITE *spr)
{
    uint16_t n;
    int16_t y;
    WAPSPRITE *shot;

    if (spr->f70 == 1) {
        spr->f70 = 0x12;
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f16 = spr->f22;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(35, 100);
        spr->f1c |= 0x80;
        if (spr->f5c == 6)
            spr->f1e |= 4;
        spr->f32 = 0;
        spr->f2e = 0;
        spr->f0e = 1;
    } else if (spr->f70 == 0x12) {
        if (spr->f0e >= 5) {
            spr->f70 = 0x11;
        } else {
            spr->f0e++;
            spr->f16 = 2;
        }
    } else if (spr->f70 == 0x13) {
        spr->f1c |= 0x80;
        if (spr->f0e <= 1) {
            spr->f70 = 1;
        } else {
            spr->f0e--;
            spr->f16 = 1;
        }
    } else if (spr->f70 == 0x11) {
        spr->f1c &= ~0x80;
        n = spr->f32++;
        if (n > 2) {
            spr->f70 = 0x13;
            spr->f16 = sub_2_59fc(1, 10);
        } else if (spr->f5c == 4) {
            if (spr->f04 < g_29b6->f04 - 10) {
                spr->f70 = 0x13;
                return 1;
            }
            shot = WAP_AddSprite(g_29b2, sub_2_03dc, 1, 5);
            if (shot) {
                shot->f04 = spr->f04 - spr->f5e;
                y = spr->f06;
                shot->f06 = y - spr->f60;
                shot->f56 = 4;
                shot->f58 = -8;
                shot->f5a = 0;
                if (g_29b6->f06 > y + 25)
                    shot->f5a = 1;
                if (spr->f06 + 50 < g_29b6->f06)
                    shot->f5a = 2;
                if (spr->f06 + 75 < g_29b6->f06)
                    shot->f5a = 3;
                if (spr->f06 + 80 < g_29b6->f06)
                    shot->f5a = 4;
                if (spr->f06 - 25 > g_29b6->f06)
                    shot->f5a = -1;
                if (spr->f06 - 50 > g_29b6->f06)
                    shot->f5a = -2;
                if (spr->f06 - 75 > g_29b6->f06)
                    shot->f5a = -3;
                if (spr->f06 - 80 > g_29b6->f06)
                    shot->f5a = -4;
                shot->f5a += sub_2_59fc(-1, 1);
            }
            spr->f16 = sub_2_59fc(3, 8);
        } else {
            if (spr->f04 > g_29b6->f04 + 10) {
                spr->f70 = 0x13;
                return 1;
            }
            shot = WAP_AddSprite(g_29b2, sub_2_03dc, 1, 5);
            if (shot) {
                shot->f04 = spr->f04 + spr->f5e;
                y = spr->f06;
                shot->f06 = y - spr->f60;
                shot->f56 = 6;
                shot->f58 = 8;
                shot->f5a = 0;
                if (g_29b6->f06 > y + 20)
                    shot->f5a = 1;
                if (spr->f06 + 40 < g_29b6->f06)
                    shot->f5a = 2;
                if (spr->f06 + 60 < g_29b6->f06)
                    shot->f5a = 3;
                if (spr->f06 + 80 < g_29b6->f06)
                    shot->f5a = 4;
                if (spr->f06 - 20 > g_29b6->f06)
                    shot->f5a = -1;
                if (spr->f06 - 40 > g_29b6->f06)
                    shot->f5a = -2;
                if (spr->f06 - 60 > g_29b6->f06)
                    shot->f5a = -3;
                if (spr->f06 - 80 > g_29b6->f06)
                    shot->f5a = -4;
                shot->f5a += sub_2_59fc(-1, 1);
            }
            spr->f16 = sub_2_59fc(3, 8);
        }
    }
    return 1;
}

/* 2:10d8: walks between f26 and f28; when level with the player turns to face them, walks closer and
 * fires bobbing shots (2:0336) */
int sub_2_10d8(WAPSPRITE *spr)
{
    WAPSPRITE *shot;

    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        if (spr->f5c == 6)
            spr->f1e |= 4;
        else
            spr->f1e &= ~4;
        spr->f70 = 0xb;
        spr->f16 = spr->f22;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(5, 20);
    } else if (spr->f70 == 0xb) {
        if (dist16(spr->f06, g_29b6->f06) < spr->f12) {
            spr->f70 = 0x14;
            sub_2_852a(4);
        } else if (spr->f5c == 6) {
            if ((uint16_t)spr->f04 > spr->f28) {
                spr->f5c = 4;
                spr->f70 = 1;
            } else {
                spr->f04++;
                spr->f0e++;
                if (spr->f0e > 4)
                    spr->f0e = 1;
            }
        } else {
            if ((uint16_t)spr->f04 < spr->f26) {
                spr->f5c = 6;
                spr->f70 = 1;
            } else {
                spr->f04--;
                spr->f0e++;
                if (spr->f0e > 4)
                    spr->f0e = 1;
            }
        }
    } else if (spr->f70 == 0x14) {
        if (dist16(spr->f06, g_29b6->f06) > spr->f12) {
            spr->f70 = 0xb;
            return 1;
        }
        if (spr->f04 < g_29b6->f04) {
            spr->f5c = 6;
            spr->f1e |= 4;
            if ((uint16_t)spr->f04 < spr->f28 && sub_2_5a18(90)) {
                spr->f04++;
                spr->f0e++;
                if (spr->f0e > 4)
                    spr->f0e = 1;
            }
            if (sub_2_5a18(10)) {
                shot = WAP_AddSprite(g_29b2, sub_2_0336, 1, 5);
                if (shot) {
                    shot->f04 = spr->f04 + spr->f5e;
                    shot->f06 = spr->f06 - spr->f60;
                    shot->f56 = 6;
                }
            }
        } else {
            spr->f5c = 4;
            spr->f1e &= ~4;
            if ((uint16_t)spr->f04 > spr->f26 && sub_2_5a18(90)) {
                spr->f04--;
                spr->f0e++;
                if (spr->f0e > 4)
                    spr->f0e = 1;
            }
            if (sub_2_5a18(10)) {
                shot = WAP_AddSprite(g_29b2, sub_2_0336, 1, 5);
                if (shot) {
                    shot->f04 = spr->f04 - spr->f5e;
                    shot->f06 = spr->f06 - spr->f60;
                    shot->f56 = 4;
                }
            }
        }
        if (sub_2_5a18(5))
            spr->f16 = sub_2_59fc(5, 15);
    }
    return 1;
}

/* 2:1352: like 2:10d8 but with speed f08 (2), wanders back and forth near the player at random */
int sub_2_1352(WAPSPRITE *spr)
{
    WAPSPRITE *shot;

    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        if (spr->f5c == 6) {
            spr->f1e |= 4;
            spr->f08 = 2;
        } else {
            spr->f1e &= ~4;
            spr->f08 = -2;
            spr->f5e = -spr->f5e;
        }
        spr->f56 = spr->f5c;
        spr->f70 = 0xb;
        spr->f16 = spr->f22;
        spr->f34 = 0;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(5, 20);
    } else if (spr->f70 == 0xb) {
        if (dist16(spr->f06, g_29b6->f06) < spr->f12)
            spr->f70 = 0x14;
    } else if (spr->f70 == 0x14) {
        if (dist16(spr->f06, g_29b6->f06) > spr->f12) {
            spr->f70 = 0xb;
            return 1;
        }
        if (spr->f04 < g_29b6->f04)
            spr->f56 = 6;
        else
            spr->f56 = 4;
        if (sub_2_5a18(20))
            spr->f56 = 4;
        else if (sub_2_5a18(20))
            spr->f56 = 6;
        if ((uint16_t)spr->f34 < 0xfffc)
            spr->f34 = sub_2_59fc(16, 48);
        if (dist16(spr->f04, g_29b6->f04) <= (uint16_t)(spr->f10 >> 2))
            return 1;
        if (sub_2_5a18(40) || spr->f34-- != 0) {
            if ((uint16_t)spr->f04 < spr->f26 || (uint16_t)spr->f04 > spr->f28)
                return 1;
            if (spr->f56 == spr->f5c) {
                spr->f04 += spr->f08;
                spr->f0e++;
                if (spr->f0e > 4)
                    spr->f0e = 1;
            } else {
                spr->f04 -= spr->f08;
                spr->f0e--;
                if (spr->f0e < 1)
                    spr->f0e = 4;
            }
        }
        if (sub_2_5a18(10)) {
            shot = WAP_AddSprite(g_29b2, sub_2_0336, 1, 5);
            if (shot) {
                shot->f04 = spr->f04 + spr->f5e;
                shot->f06 = spr->f06 - spr->f60;
                shot->f56 = spr->f5c;
            }
        }
        if (sub_2_5a18(5))
            spr->f16 = sub_2_59fc(5, 15);
    }
    return 1;
}

/* 2:15d4: flies across the screen from a random side, at 6 pixels a frame */
int sub_2_15d4(WAPSPRITE *spr)
{
    uint16_t dir;

    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0990;
        dir = sub_2_5a18(50) ? 6 : 4;
        spr->f5c = dir;
        if (dir == 4) {
            spr->f04 = spr->f10 + 0x200;
            spr->f1e &= ~4;
        } else {
            spr->f5c = dir;
            spr->f1e |= 4;
            spr->f04 = -spr->f10;
        }
        spr->f70 = 8;
        spr->f16 = spr->f22;
        if (spr->f16 == 0)
            spr->f16 = sub_2_59fc(50, 150);
    } else if (spr->f70 == 8) {
        spr->f0e++;
        if (spr->f0e > 3)
            spr->f0e = 1;
        if (spr->f5c == 6) {
            spr->f04 += 6;
            if ((int16_t)(spr->f10 + 0x200) < spr->f04)
                spr->f70 = 1;
        } else {
            spr->f04 -= 6;
            if ((int16_t)-spr->f10 > spr->f04)
                spr->f70 = 1;
        }
    }
    return 1;
}

/* 2:16d0: a homing missile: steers towards the sprite at f9a (the player) for f36 frames, then
 * flies on straight; turns into a puff when it stops right on its target */
int sub_2_16d0(WAPSPRITE *spr)
{
    int16_t vx, vy, dx, dy;

    if (spr->f70 == 1) {
        spr->f0c = 0x21;
        spr->f0e = spr->f56;
        spr->f10 = 5;
        spr->f12 = 5;
        spr->f64 = 1;
        spr->f1e |= 1;
        spr->f70 = 8;
        if (spr->f38 < 0 || spr->f38 > 0x200)
            spr->f38 = 0;
        if (spr->f9a == NULL) {
            spr->f36 = 0x34a;
            spr->f38 = 0x34a;
        }
    }
    if (spr->f36 == 0) {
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
        dx = spr->f9a->f04 - spr->f04;
        dy = spr->f9a->f06 - spr->f06;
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
        if (dy > 8) {
            if (++vy > 6)
                vy = 6;
        } else if (dy < 0) {
            if (--vy < -6)
                vy = -6;
        } else if (vy > 0) {
            vy--;
        } else if (vy < 0) {
            vy++;
        }
        if (vx == 0 && vy == 0 && dy < 10 && dx < 10) {
            spr->f70 = 1;
            spr->fa2 = sub_2_05aa;
            return 1;
        }
        spr->f58 = vx;
        spr->f5a = vy;
        /* the frame shows the direction, keypad style */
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
        spr->f38 = sub_2_59fc(0, 2);
    } else {
        spr->f38--;
    }
    spr->f04 += spr->f58;
    spr->f06 += spr->f5a;
    if (spr->f04 < -25 || spr->f04 > 0x219)
        spr->f1c |= 1;
    if (spr->f06 < -25 || spr->f06 > 0x159)
        spr->f1c |= 1;
    return 1;
}

/* 2:1954: a boss that jumps between the heights f22 and f24, walks between f26 and f28 and fires
 * homing missiles (2:16d0) at the player */
int sub_2_1954(WAPSPRITE *spr)
{
    int16_t v;
    WAPSPRITE *missile;

    if (spr->f70 == 1) {
        spr->f16 = 30;
        spr->f06 = spr->f22;
        spr->f1e |= 0x20;
        spr->faa = sub_2_04bc;
        spr->fb2 = sub_2_0740;
        spr->f70 = 0xd;
        spr->f36 = sub_2_59fc(35, 50);
        spr->f2e = 0;
        spr->f50 += 10;
    } else if (spr->f70 == 0xd) {
        if (spr->f2e == 0)
            sub_2_852a(0xb);
        spr->f1e &= ~0x20;
        v = g_154[spr->f2e];
        if (v != TBL_END) {
            spr->f0e = v;
            spr->f2e++;
            return 1;
        }
        spr->f2e = 0;
        spr->f70 = 0xb;
        spr->f38 = sub_2_59fc(5, 10);
        spr->f36 = sub_2_59fc(25, 35);
    } else if (spr->f70 == 0xe) {
        spr->f1e &= ~0x20;
        v = g_12a[spr->f2e];
        if (v != TBL_END) {
            spr->f0e = v;
            spr->f2e++;
            return 1;
        }
        spr->f2e = 0;
        spr->f70 = 0xd;
        spr->f38 = sub_2_59fc(5, 10);
        spr->f16 = sub_2_59fc(3, 8);
        spr->f1e |= 0x20;
        if (spr->f06 == (int16_t)spr->f22)
            spr->f06 = spr->f24;
        else
            spr->f06 = spr->f22;
        spr->f36 = sub_2_59fc(30, 45);
    } else if (spr->f70 == 0xb) {
        spr->f38--;
        if (spr->f38 <= 0)
            spr->f70 = 0x14;
    } else {
        if (sub_2_5a18(10)) {
            missile = WAP_AddSprite(g_29b2, sub_2_16d0, 1, 5);
            if (missile) {
                missile->f56 = spr->f5c;
                if (spr->f5c == 4)
                    missile->f04 = spr->f04 - spr->f5e;
                else
                    missile->f04 = spr->f04 + spr->f5e;
                missile->f06 = spr->f06 + spr->f60;
                missile->f58 = -6;
                missile->f5a = 0;
                missile->f36 = sub_2_59fc(50, 125);
                missile->f38 = sub_2_59fc(6, 10);
                missile->f9a = g_29b6;
                spr->f38 = sub_2_59fc(10, 15);
                spr->f70 = 0xb;
            }
        }
        if (spr->f36-- <= 0) {
            spr->f70 = 0xe;
        } else if (spr->f70 == 0x14) {
            if (spr->f56 == 4) {
                if ((uint16_t)spr->f04 < spr->f26) {
                    spr->f56 = 6;
                    spr->f38 = sub_2_59fc(10, 15);
                    spr->f70 = 0xb;
                } else {
                    spr->f04 -= 2;
                    spr->f0e++;
                    if (spr->f0e > 4)
                        spr->f0e = 1;
                }
            } else {
                if ((uint16_t)spr->f04 > spr->f28) {
                    spr->f56 = 4;
                    spr->f38 = sub_2_59fc(10, 15);
                    spr->f70 = 0xb;
                } else {
                    spr->f04 += 2;
                    spr->f0e--;
                    if (spr->f0e < 1)
                        spr->f0e = 4;
                }
            }
        }
    }
    return 1;
}

/* 2:1c50: stands, now and then steps (frame 6) or ducks (frames 3, 4), and throws arcing shots
 * (2:0230) when f70 is set to 0x14 */
int sub_2_1c50(WAPSPRITE *spr)
{
    uint16_t f;
    WAPSPRITE *shot;

    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        if (spr->f5c == 6) {
            spr->f1e |= 4;
            spr->f08 = 1;
        } else {
            spr->f1e &= ~4;
            spr->f08 = -1;
            spr->f5e = -spr->f5e;
        }
        spr->f56 = spr->f5c;
        spr->f70 = 0xb;
        spr->f16 = 5;
    } else if (spr->f70 == 0xb) {
        spr->f0e = 1;
        if (sub_2_5a18(5))
            spr->f70 = 0x13;
        else if (sub_2_5a18(10))
            spr->f70 = 3;
    } else if (spr->f70 == 3) {
        if (spr->f0e == 6) {
            spr->f04 += spr->f08;
            spr->f70 = 0xb;
        } else if (spr->f22 > (uint16_t)spr->f04 || spr->f24 < (uint16_t)spr->f04) {
            spr->f70 = 0xb;
        } else {
            spr->f0e = 6;
            spr->f16 = 16;
        }
    } else if (spr->f70 == 0x13) {
        f = spr->f0e;
        if (f <= 1)
            f = 3;
        else
            f++;
        spr->f0e = f;
        spr->f16 = 1;
        if (spr->f0e >= 4)
            spr->f70 = 0x12;
    } else if (spr->f70 == 0x12) {
        spr->f0e--;
        spr->f16 = 1;
        if (spr->f0e <= 2)
            spr->f70 = 0xb;
    } else if (spr->f70 == 0x14) {
        spr->f0e = 5;
        spr->f16 = 1;
        spr->f70 = 0x11;
    } else if (spr->f70 == 0x11) {
        shot = WAP_AddSprite(g_29b2, sub_2_0230, 1, 5);
        if (shot) {
            shot->f04 = spr->f04 - spr->f5e;
            shot->f06 = spr->f06 - spr->f60;
            shot->f56 = spr->f5c;
        }
        spr->f16 = 3;
        if (spr->f32 == 0)
            spr->f32 = sub_2_59fc(5, 20);
        spr->f70 = 0xb;
    }
    return 1;
}

/* 2:1e2c: walks back and forth between f22 and f24 at 3 pixels a frame */
int sub_2_1e2c(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        if (spr->f5c == 6) {
            spr->f1e |= 4;
            spr->f08 = 3;
        } else {
            spr->f1e &= ~4;
            spr->f08 = -3;
        }
        spr->f56 = spr->f5c;
        spr->f70 = 3;
    }
    spr->f0e++;
    if (spr->f0e > 4)
        spr->f0e = 1;
    if (spr->f5c == 6) {
        if ((uint16_t)spr->f04 > spr->f24) {
            spr->f5c = 4;
            spr->f1e &= ~4;
            spr->f16 = sub_2_59fc(1, 5);
        }
        spr->f04 += 3;
    } else {
        if ((uint16_t)spr->f04 < spr->f22) {
            spr->f5c = 6;
            spr->f1e |= 4;
            spr->f16 = sub_2_59fc(1, 5);
        }
        spr->f04 -= 3;
    }
    return 1;
}

/* fires a sub_2_0122 shot from (x, y) in direction dir: used by 2:1f0e and 2:24e2 */
static void fire_shot(int16_t x, int16_t y, uint16_t dir)
{
    WAPSPRITE *shot = WAP_AddSprite(g_29b2, sub_2_0122, 1, 5);

    if (shot) {
        shot->f04 = x;
        shot->f06 = y;
        shot->f56 = dir;
    }
}

/* 2:1f0e: opens (frames 1 to 8), fires four diagonal shots, closes again */
int sub_2_1f0e(WAPSPRITE *spr)
{
    switch (spr->f70) {
    case 1:
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f70 = 0x12;
        spr->f16 = sub_2_59fc(50, 150);
        spr->f1e |= 0x20;
        spr->f1c |= 0x10;
        break;
    case 0x12:
        spr->f1e &= ~0x20;
        spr->f0e++;
        if (spr->f0e == 8) {
            spr->f16 = sub_2_59fc(15, 35);
            spr->f70 = 0x11;
        } else {
            spr->f16 = 1;
        }
        break;
    case 0x11:
        fire_shot(spr->f04 - 12, spr->f06 - 12, 7);
        fire_shot(spr->f04 + 12, spr->f06 - 12, 9);
        fire_shot(spr->f04 - 12, spr->f06 + 12, 1);
        fire_shot(spr->f04 + 12, spr->f06 + 12, 3);
        spr->f16 = sub_2_59fc(15, 35);
        spr->f70 = 0x13;
        break;
    case 0x13:
        spr->f0e--;
        if (spr->f0e == 1) {
            spr->f16 = sub_2_59fc(50, 150);
            spr->f70 = 0x12;
            spr->f1e |= 0x20;
        } else {
            spr->f16 = 1;
        }
        break;
    }
    return 1;
}

/* 2:2126: a magnet: while the player is level with it (within 25 pixels in y), drags the
 * player towards it along x, faster the closer the player is; rests when f32 runs out */
int sub_2_2126(WAPSPRITE *spr)
{
    int16_t pull, dx;

    if (spr->f70 == 1) {
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
    } else if (spr->f70 == 0xb) {
        spr->f0e = 1;
    } else {
        if (spr->f70 == 0x14) {
            if (spr->f32-- == 0) {
                spr->f70 = 0xb;
                return 1;
            }
            spr->f0e++;
            if (spr->f0e > 4)
                spr->f0e = 2;
            if ((int16_t)dist16(spr->f06, g_29b6->f06) < 25) {
                pull = 1;
                dx = (int16_t)dist16(spr->f04, g_29b6->f04);
                if (dx < 5)
                    pull = 0;
                if (dx < 250)
                    pull++;
                if (dx < 125)
                    pull++;
                if (spr->f5c == 4) {
                    if (g_29b6->f04 < spr->f04)
                        g_29b6->f04 += pull;
                } else {
                    if (g_29b6->f04 > spr->f04)
                        g_29b6->f04 -= pull;
                }
            }
        }
        return 1;
    }
    spr->f70 = 0x14;
    spr->f16 = sub_2_59fc(50, 100);
    spr->f32 = sub_2_59fc(200, 300);
    return 1;
}

/* fires two homing missiles (sub_2_16d0) at the player from either side of spr: used by
 * 2:2240 and 2:2b2e */
static void fire_missile_pair(WAPSPRITE *spr)
{
    WAPSPRITE *missile;

    missile = WAP_AddSprite(g_29b2, sub_2_16d0, 1, 5);
    if (missile) {
        missile->f04 = spr->f04 + 0x1c;
        missile->f06 = spr->f06 + 6;
        missile->f56 = 6;
        missile->f58 = 6;
        missile->f5a = 0;
        missile->f36 = 100;
        missile->f38 = 8;
        missile->f9a = g_29b6;
    }
    missile = WAP_AddSprite(g_29b2, sub_2_16d0, 1, 5);
    if (missile) {
        missile->f04 = spr->f04 - 0x1d;
        missile->f06 = spr->f06 + 5;
        missile->f56 = 4;
        missile->f58 = -6;
        missile->f5a = 0;
        missile->f36 = 100;
        missile->f38 = 8;
        missile->f9a = g_29b6;
    }
}

/* 2:2240: flies in (direction f56) to the coordinate f22, waits f2a frames, fires two homing
 * missiles, waits f2c frames, then flies off in direction f5c and is removed */
int sub_2_2240(WAPSPRITE *spr)
{
    switch (spr->f70) {
    case 1:
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        if (spr->f5c == 6)
            spr->f1e |= 4;
        else
            spr->f1e &= ~4;
        spr->f70 = 0xd;
        if (spr->f2a == 0)
            spr->f2a = 0x23;
        if (spr->f2c == 0)
            spr->f2c = 0x23;
        return 1;
    case 0xd:
        if (spr->f56 == 2) {
            spr->f06++;
            if (spr->f06 > (int16_t)spr->f22)
                spr->f70 = 0xb;
        }
        if (spr->f56 == 8) {
            spr->f06--;
            if (spr->f06 < (int16_t)spr->f22)
                spr->f70 = 0xb;
        }
        if (spr->f56 == 4) {
            spr->f04--;
            if (spr->f04 < (int16_t)spr->f22)
                spr->f70 = 0xb;
        }
        if (spr->f56 == 6) {
            spr->f04++;
            if (spr->f04 > (int16_t)spr->f22)
                spr->f70 = 0xb;
        }
        break;
    case 0xb:
        if (spr->f2a == 12)
            sub_2_852a(0xe);
        if (spr->f2a-- == 0)
            spr->f70 = 0x11;
        break;
    case 0x11:
        fire_missile_pair(spr);
        spr->f0e++;
        if (spr->f0e > 4)
            spr->f0e = 1;
        spr->f70 = 0x14;
        return 1;
    case 0x14:
        if (spr->f2c-- == 0)
            spr->f70 = 0xe;
        break;
    case 0xe:
        /* note: these set f1c to 1 (=) where other procedures or 1 into it (|=) */
        if (spr->f5c == 2) {
            spr->f06 += 2;
            if (spr->f06 > 0x160)
                spr->f1c = 1;
        }
        if (spr->f5c == 8) {
            spr->f06 -= 2;
            if (spr->f06 < -0x20)
                spr->f1c = 1;
        }
        if (spr->f5c == 4) {
            spr->f04 -= 2;
            if (spr->f04 < -0x20)
                spr->f1c = 1;
        }
        if (spr->f5c == 6) {
            spr->f04 += 2;
            if (spr->f04 > 0x220)
                spr->f1c = 1;
        }
        break;
    default:
        return 1;
    }
    spr->f0e++;
    if (spr->f0e > 4)
        spr->f0e = 1;
    return 1;
}

/* 2:24e2: hangs from the ceiling (or stands on the floor when f1e bit 1 is set), stretches out
 * along the tables g_256 (y steps) and g_22c (frame delays), fires two diagonal shots, and
 * draws back. Its clip rectangle fba..fc0 is cut at f22 */
int sub_2_24e2(WAPSPRITE *spr)
{
    int16_t dy;
    uint16_t dir1, dir2;
    uint16_t i;

    switch (spr->f70) {
    case 1:
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f70 = 0x12;
        spr->f2e = 0;
        spr->f16 = sub_2_59fc(50, 150);
        spr->f1e &= ~0x20;
        spr->fba = 0;
        spr->fbe = 0x1ff;
        spr->fbc = 0;
        spr->fc0 = 0x13f;
        if (spr->f1e & 2)
            spr->fbc = spr->f22;
        else
            spr->fc0 = spr->f22;
        return 1;
    case 0x12:
        i = spr->f2e;
        if (spr->f0e == 1)
            spr->f22 = g_22c[i];
        if (spr->f1e & 2)
            spr->f06 += g_256[i];
        else
            spr->f06 -= g_256[i];
        spr->f0e++;
        if (spr->f0e > 4)
            spr->f0e = 1;
        if (spr->f0e == 1)
            spr->f2e++;
        if (g_256[spr->f2e] == TBL_END) {
            sub_2_59fc(10, 30);    /* result unused: the compiler dropped a dead store to f16 */
            spr->f70 = 0x11;
        }
        break;
    case 0x11:
        if (spr->f1e & 2) {
            dy = 14;
            dir1 = 3;
            dir2 = 1;
        } else {
            dy = -14;
            dir1 = 7;
            dir2 = 9;
        }
        fire_shot(spr->f04, spr->f06 + dy, dir1);
        fire_shot(spr->f04, spr->f06 + dy, dir2);
        spr->f16 = sub_2_59fc(10, 30);
        spr->f2e--;
        spr->f70 = 0x13;
        return 1;
    case 0x13:
        if (spr->f0e == 1)
            spr->f22 = g_22c[spr->f2e];
        if (spr->f1e & 2)
            spr->f06 -= g_256[spr->f2e];
        else
            spr->f06 += g_256[spr->f2e];
        if (spr->f0e == 1)
            spr->f2e--;
        spr->f0e--;
        if (spr->f0e < 1)
            spr->f0e = 4;
        if (spr->f2e == 0) {
            sub_2_59fc(50, 150);   /* result unused, as above */
            spr->f70 = 0x12;
        }
        break;
    default:
        return 1;
    }
    spr->f16 = spr->f22;
    return 1;
}

/* aims a shot fired from coordinate from at coordinate to: a speed of 4 to 7 the farther
 * away to is, or none (keep is returned) within 25 pixels. Used by 2:276e on x and y */
static int16_t aim_speed(int16_t from, int16_t to, int16_t keep)
{
    int16_t v = keep;

    if (to > (int16_t)(from + 25))
        v = 4;
    if ((int16_t)(from + 50) < to)
        v = 5;
    if ((int16_t)(from + 75) < to)
        v = 6;
    if ((int16_t)(from + 80) < to)
        v = 7;
    if ((int16_t)(from - 25) > to)
        v = -4;
    if ((int16_t)(from - 50) > to)
        v = -5;
    if ((int16_t)(from - 75) > to)
        v = -6;
    if ((int16_t)(from - 80) > to)
        v = -7;
    return v;
}

/* 2:276e: drifts to a random point (f08, f0a), opens (frames 1 to 8), fires one sub_2_03dc
 * shot aimed at the player, closes and picks a new point */
int sub_2_276e(WAPSPRITE *spr)
{
    WAPSPRITE *shot;
    uint16_t f;

    switch (spr->f70) {
    case 1:
        spr->faa = sub_2_043e;
        spr->fb2 = sub_2_0608;
        spr->f1e |= 1;
        spr->f08 = sub_2_59fc(0x80, 0x180);
        spr->f0a = sub_2_59fc(0x40, 0xc8);
        spr->f16 = sub_2_59fc(15, 40);
        spr->f70 = 8;
        break;
    case 8:
        if (spr->f04 < spr->f08)
            spr->f04++;
        else if (spr->f04 > spr->f08)
            spr->f04--;
        if (spr->f06 < spr->f0a)
            spr->f06++;
        else if (spr->f06 > spr->f0a)
            spr->f06--;
        if (spr->f04 == spr->f08 && spr->f06 == spr->f0a) {
            spr->f16 = sub_2_59fc(10, 30);
            spr->f70 = 0x12;
        }
        break;
    case 0x12:
        spr->f0e++;
        spr->f16 = 1;
        if (spr->f0e == 8)
            spr->f70 = 0x11;
        break;
    case 0x11:
        spr->f0e = 9;
        shot = WAP_AddSprite(g_29b2, sub_2_03dc, 1, 5);
        if (shot) {
            shot->f04 = spr->f04;
            shot->f06 = spr->f06;
            /* x speed -8 (left) when the player is within 25 pixels in x: as in the original */
            shot->f58 = aim_speed(spr->f04, g_29b6->f04, -8);
            shot->f5a = aim_speed(spr->f06, g_29b6->f06, 0);
        }
        spr->f16 = sub_2_59fc(10, 30);
        spr->f70 = 0x13;
        break;
    case 0x13:
        f = spr->f0e;
        if (f > 6)
            f = 6;
        f--;
        spr->f16 = 1;
        spr->f0e = f;
        if (f == 1) {
            spr->f70 = 8;
            spr->f08 = sub_2_59fc(0x80, 0x180);
            spr->f0a = sub_2_59fc(0x40, 0xc8);
            spr->f16 = sub_2_59fc(35, 75);
        }
        break;
    }
    return 1;
}

/* 2:2b2e: patrols between f26 and f28 at a random speed of 1 or 2, pausing 10 frames at each
 * turn, and every 50 to 80 frames fires two homing missiles */
int sub_2_2b2e(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        spr->faa = sub_2_04bc;
        spr->fb2 = sub_2_0740;
        spr->f70 = 8;
        spr->f36 = sub_2_59fc(50, 80);
        spr->f08 = sub_2_59fc(1, 2);
        spr->f2e = 0;
        spr->f50 += 25;
        spr->f26 += 16;
        spr->f28 -= 16;
        return 1;
    }
    spr->f0e++;
    if (spr->f0e > 4)
        spr->f0e = 1;
    if (spr->f38 > 0) {
        spr->f38--;
        return 1;
    }
    if (spr->f70 != 8)
        return 1;
    if (spr->f5c == 4) {
        if ((uint16_t)spr->f04 < spr->f26) {
            spr->f5c = 6;
            spr->f1e |= 4;
            spr->f36 = sub_2_59fc(50, 80);
            spr->f38 = 10;
            spr->f08 = sub_2_59fc(1, 2);
        }
        spr->f04 -= spr->f08;
    } else {
        if ((uint16_t)spr->f04 > spr->f28) {
            spr->f5c = 4;
            spr->f1e &= ~4;
            spr->f36 = sub_2_59fc(50, 80);
            spr->f38 = 10;
            spr->f08 = sub_2_59fc(1, 2);
        }
        spr->f04 += spr->f08;
    }
    if (--spr->f36 == 0) {
        spr->f36 = sub_2_59fc(50, 80);
        if (sub_2_5a18(30))
            sub_2_852a(0x10);
        fire_missile_pair(spr);
    }
    return 1;
}

/* 2:2d7a: a vehicle that crosses the screen from one side to the other at speed f22. Its image
 * f0c cycles through 0x17, 0x18, 0x19 (g_2dc), each with its own height and gun position
 * (f5e, f60). In the middle of the screen it may fire a homing missile. When off the screen
 * it starts again (f70 = 1) and counts one more pass in g_2de */
int sub_2_2d7a(WAPSPRITE *spr)
{
    WAPSPRITE *missile;

    if (spr->f70 == 1) {
        if (sub_2_5a18(50)) {
            spr->f56 = spr->f5c = 4;
            spr->f04 = 0x237;
        } else {
            spr->f56 = spr->f5c = 6;
            spr->f04 = -50;
        }
        if (g_2dc < 0x17)
            g_2dc = 0x18;
        spr->f0c = g_2dc;
        g_2dc++;
        if (g_2dc > 0x19)
            g_2dc = 0x17;
        if (spr->f0c == 0x17) {
            spr->f06 = 0x11b;
            spr->f5e = 0x1b;
            spr->f60 = -8;
            spr->f22 = 1;
        }
        if (spr->f0c == 0x18) {
            spr->f06 = 0x110;
            spr->f5e = 0x39;
            spr->f60 = 6;
            spr->f22 = 2;
        }
        if (spr->f0c == 0x19) {
            spr->f06 = 0x10b;
            spr->f5e = 0x0e;
            spr->f60 = -2;
            spr->f22 = 1;
        }
        spr->f70 = 3;
    }
    if (spr->f04 > 0x96 && spr->f04 < 0x15e && sub_2_5a18(10) && sub_2_5a18(30)) {
        missile = WAP_AddSprite(g_29b2, sub_2_16d0, 1, 5);
        if (missile) {
            missile->f56 = spr->f5c;
            if (spr->f5c == 4) {
                missile->f04 = spr->f04 - spr->f5e;
                missile->f06 = spr->f06 + spr->f60;
                missile->f58 = -6;
            } else {
                missile->f04 = spr->f04 + spr->f5e;
                missile->f06 = spr->f06 + spr->f60;
                missile->f58 = 6;
            }
            missile->f5a = 0;
            missile->f36 = sub_2_59fc(75, 200);
            missile->f38 = 8;
            missile->f9a = g_29b6;
        }
    }
    if (spr->f56 == 6) {
        spr->f1e |= 4;
        spr->f0e++;
        if (spr->f0e > 4)
            spr->f0e = 1;
        spr->f04 += spr->f22;
        if (spr->f04 <= 0x23a)
            return 1;
    } else {
        spr->f1e &= ~4;
        spr->f0e++;
        if (spr->f0e > 4)
            spr->f0e = 1;
        spr->f04 -= spr->f22;
        if (spr->f04 >= -0x37)
            return 1;
    }
    spr->f70 = 1;
    g_2de++;
    return 1;
}

/* sets up the mirror-image sprites 2:2fb0, 2:3052 and 2:30f0: an 8 x 34 body box */
static void mirror_init(WAPSPRITE *spr)
{
    spr->fc2 = 0;
    spr->fc6 = 8;
    spr->fc4 = 1;
    spr->fc8 = 0x1e;
    spr->f50 = 3;
    spr->f70 = 8;
    spr->fb2 = sub_2_0608;
    spr->f12 = 0x22;
    spr->f10 = 8;
}

/* 2:2fb0: a mirror image of the player, reflected through the centre of the screen
 * (both x and y flipped) */
int sub_2_2fb0(WAPSPRITE *spr)
{
    uint16_t flags;

    if (spr->f70 == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->f0c = g_29b6->f0c;
    spr->f0e = g_29b6->f0e;
    spr->f04 = 0x1fe - g_29b6->f04;
    spr->f06 = 0x13e - g_29b6->f06;
    flags = 0;
    if (!(g_29b6->f1e & 4))
        flags = 4;
    flags |= 2;
    spr->f1e = flags;
    return 1;
}

/* 2:3052: a mirror image of the player, reflected left to right */
int sub_2_3052(WAPSPRITE *spr)
{
    if (spr->f70 == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->f0c = g_29b6->f0c;
    spr->f0e = g_29b6->f0e;
    spr->f04 = 0x1fe - g_29b6->f04;
    spr->f06 = g_29b6->f06;
    spr->f1e = 0;
    if (!(g_29b6->f1e & 4))
        spr->f1e = 4;
    return 1;
}

/* 2:30f0: a mirror image of the player, reflected top to bottom */
int sub_2_30f0(WAPSPRITE *spr)
{
    uint16_t flags;

    if (spr->f70 == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->f0c = g_29b6->f0c;
    spr->f0e = g_29b6->f0e;
    spr->f04 = g_29b6->f04;
    spr->f06 = 0x13e - g_29b6->f06;
    flags = 0;
    if (!(g_29b6->f1e & 2))
        flags = 2;
    if (g_29b6->f1e & 4)
        flags |= 4;
    spr->f1e = flags;
    return 1;
}

/* menu commands used here (the MICROMANMENU resource); the same as H_wndproc.c's, move to game.h */


/* 2:31a0 */
int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASS wc;
    MSG msg;
    HWND hwnd;

    (void)lpCmdLine;
    g_2b7c = hInstance;
    g_290 = 0;
    if (hPrevInstance) {
        /* one MicroMan at a time: bring the running one to the front */
        hwnd = FindWindow("MicroManClass", NULL);
        if (hwnd)
            SetActiveWindow(hwnd);
        return 0;
    }
    wc.style = CS_OWNDC | CS_DBLCLKS;
    wc.lpfnWndProc = MainWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(hInstance, "MicroManIcon");
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(uintptr_t)(COLOR_APPWORKSPACE + 1);
    wc.lpszMenuName = "MicroManMenu";
    wc.lpszClassName = "MicroManClass";
    if (!RegisterClass(&wc))
        return 0;
    if (!sub_2_330a(hInstance, nCmdShow))
        return 0;
    sub_1_bdbe("micro1.m01");               /* the title music */
    sub_2_8476("micro1.wav");               /* the sound effects */
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!TranslateAccelerator(g_13c6, g_198e, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return msg.wParam;
}

/* 2:32ac: registers the window class, as WinMain does itself; never called */
BOOL sub_2_32ac(HINSTANCE hInstance)
{
    WNDCLASS wc;

    wc.style = CS_OWNDC | CS_DBLCLKS;
    wc.lpfnWndProc = MainWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(hInstance, "MicroManIcon");
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(uintptr_t)(COLOR_APPWORKSPACE + 1);
    wc.lpszMenuName = "MicroManMenu";
    wc.lpszClassName = "MicroManClass";
    return RegisterClass(&wc);
}

/* 2:330a: InitInstance: reads the settings from the .INI file named after the program
 * (MICRO1.INI beside MICRO1.EXE), creates the main window and sets the menu's check marks */
BOOL sub_2_330a(HINSTANCE hInstance, int nCmdShow)
{
    int16_t i, c;

    g_2b7c = hInstance;
    sub_2_5644();
    if (GetModuleFileName(g_2b7c, g_1900, 0x80) == 0)
        strcpy(g_1900, "micro1.ini");
    i = 0;
    if ((int16_t)strlen(g_1900) > 0) {
        /* cut the name at its first '.'. The loop's other test, c != 0x5d00, is never false
         * (c is a sign-extended char), so a name without a '.' would be searched past its end */
        c = (int8_t)g_1900[0];
        while (c != 0x5d00) {
            if (c == '.') {
                g_1900[i] = 0;
                break;
            }
            i++;
            c = (int8_t)g_1900[i];
        }
        strcat(g_1900, ".INI");
    }
    g_28a = GetPrivateProfileInt("Speed", "SkipFrames", 0, g_1900);
    g_d4c = GetPrivateProfileInt("Sound", "SoundOn", 1, g_1900);
    g_3e = GetPrivateProfileInt("Sound", "Music", 1, g_1900);
    g_d4e = GetPrivateProfileInt("Sound", "UseWaveMix", 0, g_1900);
    g_28e = GetPrivateProfileInt("Display", "FancyWipes", 0, g_1900);
    g_292 = GetPrivateProfileInt("Display", "RemapPal", 1, g_1900);
    g_294 = GetPrivateProfileInt("Display", "EnergyBar", 1, g_1900);
    g_2a6 = GetPrivateProfileInt("Speed", "Timer", 45, g_1900);
    g_2b6 = GetPrivateProfileInt("Use", "NumRuns", 0, g_1900);
    g_2b8 = GetPrivateProfileInt("Use", "NewNumRuns", 0, g_1900);
    /* the timer, in ms, kept within 10 to 10000 (unsigned compares) */
    if (g_2a6 < 10)
        g_2a6 = 10;
    if (g_2a6 > 10000)
        g_2a6 = 10000;

    g_13c6 = CreateWindow("MicroManClass", "MicroMan - Adventure 1",
                          WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          0x220, (int16_t)((g_2b9a + 0xb0) * 2),
                          NULL, NULL, hInstance, NULL);
    if (!g_13c6)
        return FALSE;

    if (g_298) {
        /* sound effects available */
        CheckMenuItem(GetMenu(g_13c6), IDM_SOUNDS, g_d4c ? MF_CHECKED : MF_UNCHECKED);
        CheckMenuItem(GetMenu(g_13c6), IDM_MIXEFFECTS, g_d4e ? MF_CHECKED : MF_UNCHECKED);
    } else {
        CheckMenuItem(GetMenu(g_13c6), IDM_SOUNDS, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_13c6), IDM_SOUNDS, MF_GRAYED);
        EnableMenuItem(GetMenu(g_13c6), IDM_828, MF_GRAYED);
        EnableMenuItem(GetMenu(g_13c6), IDM_MIXEFFECTS, MF_GRAYED);
    }
    if (g_40) {
        /* music available */
        CheckMenuItem(GetMenu(g_13c6), IDM_MUSIC, g_3e ? MF_CHECKED : MF_UNCHECKED);
    } else {
        g_3e = 0;
        CheckMenuItem(GetMenu(g_13c6), IDM_MUSIC, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_13c6), IDM_MUSIC, MF_GRAYED);
    }
    CheckMenuItem(GetMenu(g_13c6), IDM_SKIPFRAMES, g_28a ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(GetMenu(g_13c6), IDM_FANCYWIPES, g_28e ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(GetMenu(g_13c6), IDM_ENERGYBAR, g_294 ? MF_CHECKED : MF_UNCHECKED);
    ShowWindow(g_13c6, nCmdShow);
    return TRUE;
}
