/* G_enemies.c: MicroMan's enemies, shots and bosses, and WinMain: 2:0000 to 2:3698 of MICRO1.EXE.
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
int WalkerProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->box_left = 5;
        spr->box_right = 0x32 - 5;
        spr->box_top = 4;
        spr->box_bottom = 0x1c;
        spr->body_left = 0;
        spr->body_right = 0x32;
        spr->body_top = 0;
        spr->body_bottom = 0x1f;
        spr->jump_count = 0;
        spr->jump_rise = 5;
        spr->jump_len = 10;
        spr->fall_count = 0;
        spr->fall_accel = 2;
        spr->fall_max = 8;
        spr->state = 3;
        spr->f72 = 0;
        spr->move_flags = 0;
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->height = 0x20;
        spr->width = 0x32;
        return 1;
    }
    if (spr->state == 3) {
        spr->frame++;
        if (spr->frame == 5 && Rand_Chance(75))
            spr->frame = 1;
        if (spr->frame > 8)
            spr->frame = 1;
        if (spr->dir == 4) {
            spr->draw_flags &= ~4;
            spr->x--;
            if ((uint16_t)spr->x < spr->f22)
                spr->dir = 6;
        } else {
            spr->draw_flags |= 4;
            spr->x++;
            if ((uint16_t)spr->x > spr->f24)
                spr->dir = 4;
        }
    }
    return 1;
}

/* 2:0122: a shot flying straight in one of eight directions */
int ShotStraightProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->image = 0x15;
        spr->frame = 4;
        spr->width = 5;
        spr->height = 5;
        spr->jump_count = 0;
        spr->jump_rise = 5;
        spr->jump_len = 10;
        spr->fall_count = 0;
        spr->fall_accel = 2;
        spr->fall_max = 8;
        spr->state = 8;
        spr->f72 = 0;
        spr->move_flags = 0;
        spr->damage = 1;
        spr->draw_flags |= 1;
        return 1;
    }
    switch (spr->dir) {
    case 6:
        spr->x += 8;
        if (spr->x > 0x20a)
            spr->flags |= 1;
        break;
    case 9:
        spr->x += 7;
        spr->y -= 7;
        if (spr->x > 0x20a)
            spr->flags |= 1;
        if (spr->y < -10)
            spr->flags |= 1;
        break;
    case 1:
        spr->x -= 7;
        spr->y += 7;
        if (spr->x < -10)
            spr->flags |= 1;
        if (spr->y > 0x14a)
            spr->flags |= 1;
        break;
    case 3:
        spr->x += 7;
        spr->y += 7;
        if (spr->x > 0x20a)
            spr->flags |= 1;
        if (spr->y > 0x14a)
            spr->flags |= 1;
        break;
    case 7:
        spr->x -= 7;
        spr->y -= 7;
        if (spr->x < -10)
            spr->flags |= 1;
        if (spr->y < -10)
            spr->flags |= 1;
        break;
    default:
        spr->x -= 8;
        if (spr->x < -10)
            spr->flags |= 1;
        break;
    }
    return 1;
}

/* 2:0230: a shot thrown up in an arc: up for a random time, over the top, then down */
int ShotArcProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->image = 0x15;
        spr->frame = 4;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->f72 = 0;
        spr->move_flags = 0;
        spr->damage = 1;
        spr->draw_flags |= 1;
        spr->f2a = Rand_Range(5, 20);
        spr->step = 0;
        return 1;
    }
    if (spr->f2a > 0 && spr->f2a != 9999) {
        spr->f2a--;
        if (spr->dir == 4)
            spr->x -= 4;
        else
            spr->x += 4;
        spr->y -= 6;
    } else if (spr->f2a == 0) {
        if (spr->dir == 4)
            spr->x -= 3;
        else
            spr->x += 3;
        spr->y += g_arcShotSteps[spr->step];
        spr->step++;
        if (g_arcShotSteps[spr->step] == TBL_END)
            spr->f2a = 9999;
    } else if (spr->f2a == 9999) {
        if (spr->dir == 4)
            spr->x -= 4;
        else
            spr->x += 4;
        spr->y += 6;
        if (spr->y > 0x14a)
            spr->flags |= 1;
    }
    return 1;
}

/* 2:0336: a shot that flies level, bobbing up and down (table at DS:017E) */
int ShotBobProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->image = 0x15;
        spr->frame = 4;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->f72 = 0;
        spr->move_flags = 0;
        spr->damage = 1;
        spr->draw_flags |= 1;
        spr->step = Rand_Range(0, 8);
        return 1;
    }
    if (spr->dir == 6) {
        spr->x += 8;
        if (spr->x > 0x20a)
            spr->flags |= 1;
    } else {
        spr->x -= 8;
        if (spr->x < -10)
            spr->flags |= 1;
    }
    spr->y += g_bobShotSteps[spr->step];
    spr->step++;
    if (g_bobShotSteps[spr->step] == TBL_END)
        spr->step = 0;
    return 1;
}

/* 2:03dc: a shot moving by (f58, f5a) each frame */
int ShotVectorProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->image = 0x15;
        spr->frame = 4;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->damage = 1;
        spr->draw_flags |= 1;
        return 1;
    }
    spr->x += spr->f58;
    spr->y += spr->f5a;
    if (spr->x > 0x20a)
        spr->flags |= 1;
    if (spr->x < -10)
        spr->flags |= 1;
    return 1;
}

/* 2:043e: touched: the first time a puff at (f52, f54) and a pause; the next time back to normal */
int EnemyHurtProc(WAPSPRITE *spr)
{
    WAPSPRITE *puff;

    if (spr->hit_state == 1) {
        spr->hit_state = 2;
        puff = WAP_AddSprite(g_wap, PuffProc, 1, 6);
        if (puff) {
            puff->x = spr->hit_x;
            puff->y = spr->hit_y;
        }
        spr->wait = 5;
    } else {
        spr->flags &= ~0x10;
        spr->hit_state = 1;
        spr->proc = spr->proc_default;
    }
    return 1;
}

/* 2:04bc: a puff at (f52, f54), then straight back to the normal procedure, which runs now */
int BossHurtProc(WAPSPRITE *spr)
{
    WAPSPRITE *puff;

    puff = WAP_AddSprite(g_wap, PuffProc, 1, 6);
    if (puff) {
        puff->x = spr->hit_x;
        puff->y = spr->hit_y;
    }
    spr->wait = 0;
    spr->flags &= ~0x10;
    spr->hit_state = 1;
    spr->proc = spr->proc_default;
    spr->proc(spr);
    return 1;
}

/* 2:0540: a puff (image 0x1A) with a sound, frames from the table at DS:01B4 */
int PuffProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->image = 0x1a;
        spr->frame = 1;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->damage = 0;
        spr->step = 0;
        Sound_Play(0x16);
    }
    spr->frame = g_puffFrames[spr->step];
    spr->step++;
    if (spr->step > 5) {
        spr->flags |= 1;
        spr->step = 5;
    }
    return 1;
}

/* 2:05aa: a short puff without sound (four frames) */
int SmallPuffProc(WAPSPRITE *spr)
{
    uint16_t step = spr->step;

    if (spr->state == 1) {
        spr->image = 0x1a;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        step = 0;
        spr->damage = 0;
    }
    spr->frame = g_puffFrames[step];
    step++;
    if (step > 3) {
        spr->flags |= 1;
        spr->step = 5;
    } else {
        spr->step = step;
    }
    return 1;
}

/* 2:0608: shot: puffs all over it for 50 frames, then it falls off the screen */
int EnemyDieProc(WAPSPRITE *spr)
{
    int16_t x, y;
    uint16_t i;
    WAPSPRITE *puff;

    if (spr->hit_state != 3) {
        spr->state = 0xc;
        spr->hit_state = 3;
        spr->flags |= 0x10;
        spr->step = 0;
        spr->damage = 0;
        spr->obj_flags |= 0x4000;
        Sound_Play(3);
        spr->f2a = 50;
    }
    if (spr->state == 0xc) {
        x = (spr->width >> 1) + spr->x;
        y = (spr->height >> 1) + spr->y;
        x -= Rand_Range(0, spr->width);
        y -= Rand_Range(0, spr->height);
        puff = WAP_AddSprite(g_wap, SmallPuffProc, 1, 6);
        if (puff) {
            puff->x = x;
            puff->y = y;
        }
        if (spr->f2a-- <= 0) {
            spr->state = 0xa;
            spr->step = 0;
            spr->wait = 5;
        }
    } else {
        if (spr->step == 0)
            spr->clip_left = 0xffff;
        spr->draw_flags |= 2;
        spr->draw_flags &= ~1;
        i = spr->step;
        if (g_shotFallSteps[i] == TBL_END)
            i--;
        spr->y += g_shotFallSteps[i];
        i++;
        spr->step = i;
        if ((uint16_t)((spr->height >> 1) + 0x14a) < (uint16_t)spr->y)
            spr->flags |= 1;
    }
    return 1;
}

/* 2:0740: shot (a big one): puffs for 55 frames, falls, then at the bottom flashes colour 15 and
 * keeps puffing at the right of the screen for a while */
int BossDieProc(WAPSPRITE *spr)
{
    int16_t x, y;
    uint16_t i;
    WAPSPRITE *puff;

    if (spr->hit_state != 3) {
        spr->state = 0xc;
        spr->hit_state = 3;
        spr->flags |= 0x10;
        spr->step = 0;
        spr->damage = 0;
        Sound_Play(3);
        spr->f2a = 55;
    }
    if (spr->state == 0xc) {
        x = (spr->width >> 1) + spr->x;
        y = (spr->height >> 1) + spr->y;
        x -= Rand_Range(10, spr->width - 10);
        y -= Rand_Range(20, spr->height - 10);
        puff = WAP_AddSprite(g_wap, SmallPuffProc, 1, 6);
        if (puff) {
            puff->x = x;
            puff->y = y;
        }
        if (spr->f2a-- <= 0) {
            spr->state = 0xa;
            spr->step = 0;
            spr->wait = 5;
        }
    } else if (spr->state == 0xa) {
        if (spr->step == 0)
            spr->clip_left = 0xffff;
        spr->draw_flags |= 2;
        spr->draw_flags &= ~1;
        i = spr->step;
        if (g_shotFallSteps[i] == TBL_END)
            i--;
        spr->y += g_shotFallSteps[i];
        i++;
        spr->step = i;
        if ((uint16_t)((spr->height >> 1) + 0x14a) < (uint16_t)spr->y) {
            spr->draw_flags |= 0x20;
            spr->state = 0x63;
            spr->wait = 20;
            spr->f2a = 0;
        }
    } else if (spr->state == 0x63) {
        switch (spr->f2a) {
        case 50:
            WAP_SetTile(g_wap, 15, 3, 1);
            break;
        case 52:
            WAP_SetTile(g_wap, 15, 2, 1);
            WAP_SetTile(g_wap, 15, 4, 1);
            break;
        case 54:
            WAP_SetTile(g_wap, 15, 5, 1);
            WAP_SetTile(g_wap, 15, 1, 1);
            break;
        case 56:
            WAP_SetTile(g_wap, 15, 0, 0x12);
            WAP_SetTile(g_wap, 15, 6, 0x33);
            break;
        }
        spr->f2a++;
        if (spr->f2a > 75)
            spr->flags |= 1;
        x = Rand_Range(0x1e1, 0x1fe);
        y = Rand_Range(5, 0x87);
        puff = WAP_AddSprite(g_wap, SmallPuffProc, 1, 6);
        if (puff) {
            puff->x = x;
            puff->y = y;
        }
    }
    return 1;
}

/* 2:0990: shot: two puffs, falls off the screen, then comes back from the left at the height it
 * was hit */
int FlyerDieProc(WAPSPRITE *spr)
{
    int16_t x, y, n;
    uint16_t i, state;
    WAPSPRITE *puff;

    state = spr->state;
    if (state != 0xc && state != 0xa) {
        state = 0xc;
        spr->hit_state = 3;
        spr->flags |= 0x10;
        spr->step = 0;
        spr->f0a = spr->y;
    }
    spr->state = state;
    if (state == 0xc) {
        for (n = 0; n < 2; n++) {
            x = (spr->width >> 1) + spr->x;
            y = (spr->height >> 1) + spr->y;
            x -= Rand_Range(0, spr->width);
            y -= Rand_Range(0, spr->height);
            puff = WAP_AddSprite(g_wap, PuffProc, 1, 6);
            if (puff) {
                puff->x = x;
                puff->y = y;
                puff->wait = Rand_Range(0, 5) + n;
            }
        }
        spr->wait = 0xa;
        spr->state = 0xa;
        spr->step = 0;
    } else {
        if (spr->step == 0)
            spr->clip_left = 0xffff;
        spr->draw_flags |= 2;
        spr->draw_flags &= ~1;
        i = spr->step;
        if (g_shotFallSteps[i] == TBL_END)
            i--;
        spr->y += g_shotFallSteps[i];
        i++;
        spr->step = i;
        if ((uint16_t)((spr->height >> 1) + 0x14a) < (uint16_t)spr->y) {
            spr->draw_flags &= ~2;
            spr->flags &= ~0x10;
            spr->state = 1;
            spr->hit_state = 1;
            spr->proc = spr->proc_default;
            spr->y = spr->f0a;
            spr->x = -spr->width;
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
int FloorGunnerProc(WAPSPRITE *spr)
{
    uint16_t n;
    WAPSPRITE *shot;

    if (spr->state == 1) {
        spr->state = 0xf;
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->clip_left = 0;
        spr->clip_right = 0x1ff;
        spr->clip_top = 0;
        spr->clip_bottom = spr->f24;
        spr->step = 0;
        spr->wait = spr->f22;
        if (spr->wait == 0)
            spr->wait = Rand_Range(40, 100);
        if (spr->f2c == 0)
            spr->f2c = Rand_Range(2, 4);
        spr->flags |= 0x14;
        spr->draw_flags |= 0x20;
    } else if (spr->state == 0xf) {
        spr->y--;
        spr->draw_flags &= ~0x20;
        spr->flags &= ~0x14;
        n = spr->step++;
        if ((uint16_t)spr->f2a < n) {
            spr->state = 0x11;
            spr->counter2 = 0;          /* counts the shots of the burst (found by the matching build) */
        } else if (spr->x > g_player->x) {
            spr->facing = 4;
            spr->draw_flags &= ~4;
        } else {
            spr->facing = 6;
            spr->draw_flags |= 4;
        }
    } else if (spr->state == 0x11) {
        n = spr->counter2++;
        if ((uint16_t)spr->f2c < n) {
            spr->state = 0x10;
            spr->step = 0;
        } else {
            if (spr->facing == 4) {
                shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
                if (shot) {
                    shot->x = spr->x - spr->gun_x;
                    shot->y = spr->y - spr->gun_y;
                    shot->dir = 4;
                }
            } else {
                shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
                if (shot) {
                    shot->x = spr->x + spr->gun_x;
                    shot->y = spr->y - spr->gun_y;
                    shot->dir = 6;
                }
            }
            spr->wait = Rand_Range(8, 16);
        }
    } else if (spr->state == 0x10) {
        spr->y++;
        spr->flags &= ~0x14;
        n = spr->step++;
        if ((uint16_t)spr->f2a < n) {
            spr->state = 1;
            spr->counter2 = 0;
        }
    }
    return 1;
}

/* 2:0d26: opens (frames 1 to 5), fires up to three shots aimed at the player's height, closes */
int OpenerAimProc(WAPSPRITE *spr)
{
    uint16_t n;
    int16_t y;
    WAPSPRITE *shot;

    if (spr->state == 1) {
        spr->state = 0x12;
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->wait = spr->f22;
        if (spr->wait == 0)
            spr->wait = Rand_Range(35, 100);
        spr->flags |= 0x80;
        if (spr->facing == 6)
            spr->draw_flags |= 4;
        spr->counter1 = 0;
        spr->step = 0;
        spr->frame = 1;
    } else if (spr->state == 0x12) {
        if (spr->frame >= 5) {
            spr->state = 0x11;
        } else {
            spr->frame++;
            spr->wait = 2;
        }
    } else if (spr->state == 0x13) {
        spr->flags |= 0x80;
        if (spr->frame <= 1) {
            spr->state = 1;
        } else {
            spr->frame--;
            spr->wait = 1;
        }
    } else if (spr->state == 0x11) {
        spr->flags &= ~0x80;
        n = spr->counter1++;
        if (n > 2) {
            spr->state = 0x13;
            spr->wait = Rand_Range(1, 10);
        } else if (spr->facing == 4) {
            if (spr->x < g_player->x - 10) {
                spr->state = 0x13;
                return 1;
            }
            shot = WAP_AddSprite(g_wap, ShotVectorProc, 1, 5);
            if (shot) {
                shot->x = spr->x - spr->gun_x;
                y = spr->y;
                shot->y = y - spr->gun_y;
                shot->dir = 4;
                shot->f58 = -8;
                shot->f5a = 0;
                if (g_player->y > y + 25)
                    shot->f5a = 1;
                if (spr->y + 50 < g_player->y)
                    shot->f5a = 2;
                if (spr->y + 75 < g_player->y)
                    shot->f5a = 3;
                if (spr->y + 80 < g_player->y)
                    shot->f5a = 4;
                if (spr->y - 25 > g_player->y)
                    shot->f5a = -1;
                if (spr->y - 50 > g_player->y)
                    shot->f5a = -2;
                if (spr->y - 75 > g_player->y)
                    shot->f5a = -3;
                if (spr->y - 80 > g_player->y)
                    shot->f5a = -4;
                shot->f5a += Rand_Range(-1, 1);
            }
            spr->wait = Rand_Range(3, 8);
        } else {
            if (spr->x > g_player->x + 10) {
                spr->state = 0x13;
                return 1;
            }
            shot = WAP_AddSprite(g_wap, ShotVectorProc, 1, 5);
            if (shot) {
                shot->x = spr->x + spr->gun_x;
                y = spr->y;
                shot->y = y - spr->gun_y;
                shot->dir = 6;
                shot->f58 = 8;
                shot->f5a = 0;
                if (g_player->y > y + 20)
                    shot->f5a = 1;
                if (spr->y + 40 < g_player->y)
                    shot->f5a = 2;
                if (spr->y + 60 < g_player->y)
                    shot->f5a = 3;
                if (spr->y + 80 < g_player->y)
                    shot->f5a = 4;
                if (spr->y - 20 > g_player->y)
                    shot->f5a = -1;
                if (spr->y - 40 > g_player->y)
                    shot->f5a = -2;
                if (spr->y - 60 > g_player->y)
                    shot->f5a = -3;
                if (spr->y - 80 > g_player->y)
                    shot->f5a = -4;
                shot->f5a += Rand_Range(-1, 1);
            }
            spr->wait = Rand_Range(3, 8);
        }
    }
    return 1;
}

/* 2:10d8: walks between f26 and f28; when level with the player turns to face them, walks closer and
 * fires bobbing shots (2:0336) */
int PatrolShooterProc(WAPSPRITE *spr)
{
    WAPSPRITE *shot;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        if (spr->facing == 6)
            spr->draw_flags |= 4;
        else
            spr->draw_flags &= ~4;
        spr->state = 0xb;
        spr->wait = spr->f22;
        if (spr->wait == 0)
            spr->wait = Rand_Range(5, 20);
    } else if (spr->state == 0xb) {
        if (dist16(spr->y, g_player->y) < spr->height) {
            spr->state = 0x14;
            Sound_Play(4);
        } else if (spr->facing == 6) {
            if ((uint16_t)spr->x > spr->f28) {
                spr->facing = 4;
                spr->state = 1;
            } else {
                spr->x++;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
        } else {
            if ((uint16_t)spr->x < spr->f26) {
                spr->facing = 6;
                spr->state = 1;
            } else {
                spr->x--;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
        }
    } else if (spr->state == 0x14) {
        if (dist16(spr->y, g_player->y) > spr->height) {
            spr->state = 0xb;
            return 1;
        }
        if (spr->x < g_player->x) {
            spr->facing = 6;
            spr->draw_flags |= 4;
            if ((uint16_t)spr->x < spr->f28 && Rand_Chance(90)) {
                spr->x++;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
            if (Rand_Chance(10)) {
                shot = WAP_AddSprite(g_wap, ShotBobProc, 1, 5);
                if (shot) {
                    shot->x = spr->x + spr->gun_x;
                    shot->y = spr->y - spr->gun_y;
                    shot->dir = 6;
                }
            }
        } else {
            spr->facing = 4;
            spr->draw_flags &= ~4;
            if ((uint16_t)spr->x > spr->f26 && Rand_Chance(90)) {
                spr->x--;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
            if (Rand_Chance(10)) {
                shot = WAP_AddSprite(g_wap, ShotBobProc, 1, 5);
                if (shot) {
                    shot->x = spr->x - spr->gun_x;
                    shot->y = spr->y - spr->gun_y;
                    shot->dir = 4;
                }
            }
        }
        if (Rand_Chance(5))
            spr->wait = Rand_Range(5, 15);
    }
    return 1;
}

/* 2:1352: like 2:10d8 but with speed f08 (2), wanders back and forth near the player at random */
int WanderShooterProc(WAPSPRITE *spr)
{
    WAPSPRITE *shot;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        if (spr->facing == 6) {
            spr->draw_flags |= 4;
            spr->f08 = 2;
        } else {
            spr->draw_flags &= ~4;
            spr->f08 = -2;
            spr->gun_x = -spr->gun_x;
        }
        spr->dir = spr->facing;
        spr->state = 0xb;
        spr->wait = spr->f22;
        spr->counter2 = 0;
        if (spr->wait == 0)
            spr->wait = Rand_Range(5, 20);
    } else if (spr->state == 0xb) {
        if (dist16(spr->y, g_player->y) < spr->height)
            spr->state = 0x14;
    } else if (spr->state == 0x14) {
        if (dist16(spr->y, g_player->y) > spr->height) {
            spr->state = 0xb;
            return 1;
        }
        if (spr->x < g_player->x)
            spr->dir = 6;
        else
            spr->dir = 4;
        if (Rand_Chance(20))
            spr->dir = 4;
        else if (Rand_Chance(20))
            spr->dir = 6;
        if ((uint16_t)spr->counter2 < 0xfffc)
            spr->counter2 = Rand_Range(16, 48);
        if (dist16(spr->x, g_player->x) <= (uint16_t)(spr->width >> 2))
            return 1;
        if (Rand_Chance(40) || spr->counter2-- != 0) {
            if ((uint16_t)spr->x < spr->f26 || (uint16_t)spr->x > spr->f28)
                return 1;
            if (spr->dir == spr->facing) {
                spr->x += spr->f08;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            } else {
                spr->x -= spr->f08;
                spr->frame--;
                if (spr->frame < 1)
                    spr->frame = 4;
            }
        }
        if (Rand_Chance(10)) {
            shot = WAP_AddSprite(g_wap, ShotBobProc, 1, 5);
            if (shot) {
                shot->x = spr->x + spr->gun_x;
                shot->y = spr->y - spr->gun_y;
                shot->dir = spr->facing;
            }
        }
        if (Rand_Chance(5))
            spr->wait = Rand_Range(5, 15);
    }
    return 1;
}

/* 2:15d4: flies across the screen from a random side, at 6 pixels a frame */
int FlyerProc(WAPSPRITE *spr)
{
    uint16_t dir;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = FlyerDieProc;
        dir = Rand_Chance(50) ? 6 : 4;
        spr->facing = dir;
        if (dir == 4) {
            spr->x = spr->width + 0x200;
            spr->draw_flags &= ~4;
        } else {
            spr->facing = dir;
            spr->draw_flags |= 4;
            spr->x = -spr->width;
        }
        spr->state = 8;
        spr->wait = spr->f22;
        if (spr->wait == 0)
            spr->wait = Rand_Range(50, 150);
    } else if (spr->state == 8) {
        spr->frame++;
        if (spr->frame > 3)
            spr->frame = 1;
        if (spr->facing == 6) {
            spr->x += 6;
            if ((int16_t)(spr->width + 0x200) < spr->x)
                spr->state = 1;
        } else {
            spr->x -= 6;
            if ((int16_t)-spr->width > spr->x)
                spr->state = 1;
        }
    }
    return 1;
}

/* 2:16d0: a homing missile: steers towards the sprite at f9a (the player) for f36 frames, then
 * flies on straight; turns into a puff when it stops right on its target */
int HomingMissileProc(WAPSPRITE *spr)
{
    int16_t vx, vy, dx, dy;

    if (spr->state == 1) {
        spr->image = 0x21;
        spr->frame = spr->dir;
        spr->width = 5;
        spr->height = 5;
        spr->damage = 1;
        spr->draw_flags |= 1;
        spr->state = 8;
        if (spr->timer2 < 0 || spr->timer2 > 0x200)
            spr->timer2 = 0;
        if (spr->target == NULL) {
            spr->timer = 0x34a;
            spr->timer2 = 0x34a;
        }
    }
    if (spr->timer == 0) {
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
            spr->state = 1;
            spr->proc = SmallPuffProc;
            return 1;
        }
        spr->f58 = vx;
        spr->f5a = vy;
        /* the frame shows the direction, keypad style */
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
        spr->timer2 = Rand_Range(0, 2);
    } else {
        spr->timer2--;
    }
    spr->x += spr->f58;
    spr->y += spr->f5a;
    if (spr->x < -25 || spr->x > 0x219)
        spr->flags |= 1;
    if (spr->y < -25 || spr->y > 0x159)
        spr->flags |= 1;
    return 1;
}

/* 2:1954: a boss that jumps between the heights f22 and f24, walks between f26 and f28 and fires
 * homing missiles (2:16d0) at the player */
int JumpBossProc(WAPSPRITE *spr)
{
    int16_t v;
    WAPSPRITE *missile;

    if (spr->state == 1) {
        spr->wait = 30;
        spr->y = spr->f22;
        spr->draw_flags |= 0x20;
        spr->proc_hit = BossHurtProc;
        spr->proc_killed = BossDieProc;
        spr->state = 0xd;
        spr->timer = Rand_Range(35, 50);
        spr->step = 0;
        spr->energy += 10;
    } else if (spr->state == 0xd) {
        if (spr->step == 0)
            Sound_Play(0xb);
        spr->draw_flags &= ~0x20;
        v = g_bossJumpSteps[spr->step];
        if (v != TBL_END) {
            spr->frame = v;
            spr->step++;
            return 1;
        }
        spr->step = 0;
        spr->state = 0xb;
        spr->timer2 = Rand_Range(5, 10);
        spr->timer = Rand_Range(25, 35);
    } else if (spr->state == 0xe) {
        spr->draw_flags &= ~0x20;
        v = g_bossFallSteps[spr->step];
        if (v != TBL_END) {
            spr->frame = v;
            spr->step++;
            return 1;
        }
        spr->step = 0;
        spr->state = 0xd;
        spr->timer2 = Rand_Range(5, 10);
        spr->wait = Rand_Range(3, 8);
        spr->draw_flags |= 0x20;
        if (spr->y == (int16_t)spr->f22)
            spr->y = spr->f24;
        else
            spr->y = spr->f22;
        spr->timer = Rand_Range(30, 45);
    } else if (spr->state == 0xb) {
        spr->timer2--;
        if (spr->timer2 <= 0)
            spr->state = 0x14;
    } else {
        if (Rand_Chance(10)) {
            missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
            if (missile) {
                missile->dir = spr->facing;
                if (spr->facing == 4)
                    missile->x = spr->x - spr->gun_x;
                else
                    missile->x = spr->x + spr->gun_x;
                missile->y = spr->y + spr->gun_y;
                missile->f58 = -6;
                missile->f5a = 0;
                missile->timer = Rand_Range(50, 125);
                missile->timer2 = Rand_Range(6, 10);
                missile->target = g_player;
                spr->timer2 = Rand_Range(10, 15);
                spr->state = 0xb;
            }
        }
        if (spr->timer-- <= 0) {
            spr->state = 0xe;
        } else if (spr->state == 0x14) {
            if (spr->dir == 4) {
                if ((uint16_t)spr->x < spr->f26) {
                    spr->dir = 6;
                    spr->timer2 = Rand_Range(10, 15);
                    spr->state = 0xb;
                } else {
                    spr->x -= 2;
                    spr->frame++;
                    if (spr->frame > 4)
                        spr->frame = 1;
                }
            } else {
                if ((uint16_t)spr->x > spr->f28) {
                    spr->dir = 4;
                    spr->timer2 = Rand_Range(10, 15);
                    spr->state = 0xb;
                } else {
                    spr->x += 2;
                    spr->frame--;
                    if (spr->frame < 1)
                        spr->frame = 4;
                }
            }
        }
    }
    return 1;
}

/* 2:1c50: stands, now and then steps (frame 6) or ducks (frames 3, 4), and throws arcing shots
 * (2:0230) when f70 is set to 0x14 */
int ThrowerProc(WAPSPRITE *spr)
{
    uint16_t f;
    WAPSPRITE *shot;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        if (spr->facing == 6) {
            spr->draw_flags |= 4;
            spr->f08 = 1;
        } else {
            spr->draw_flags &= ~4;
            spr->f08 = -1;
            spr->gun_x = -spr->gun_x;
        }
        spr->dir = spr->facing;
        spr->state = 0xb;
        spr->wait = 5;
    } else if (spr->state == 0xb) {
        spr->frame = 1;
        if (Rand_Chance(5))
            spr->state = 0x13;
        else if (Rand_Chance(10))
            spr->state = 3;
    } else if (spr->state == 3) {
        if (spr->frame == 6) {
            spr->x += spr->f08;
            spr->state = 0xb;
        } else if (spr->f22 > (uint16_t)spr->x || spr->f24 < (uint16_t)spr->x) {
            spr->state = 0xb;
        } else {
            spr->frame = 6;
            spr->wait = 16;
        }
    } else if (spr->state == 0x13) {
        f = spr->frame;
        if (f <= 1)
            f = 3;
        else
            f++;
        spr->frame = f;
        spr->wait = 1;
        if (spr->frame >= 4)
            spr->state = 0x12;
    } else if (spr->state == 0x12) {
        spr->frame--;
        spr->wait = 1;
        if (spr->frame <= 2)
            spr->state = 0xb;
    } else if (spr->state == 0x14) {
        spr->frame = 5;
        spr->wait = 1;
        spr->state = 0x11;
    } else if (spr->state == 0x11) {
        shot = WAP_AddSprite(g_wap, ShotArcProc, 1, 5);
        if (shot) {
            shot->x = spr->x - spr->gun_x;
            shot->y = spr->y - spr->gun_y;
            shot->dir = spr->facing;
        }
        spr->wait = 3;
        if (spr->counter1 == 0)
            spr->counter1 = Rand_Range(5, 20);
        spr->state = 0xb;
    }
    return 1;
}

/* 2:1e2c: walks back and forth between f22 and f24 at 3 pixels a frame */
int FastWalkerProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        if (spr->facing == 6) {
            spr->draw_flags |= 4;
            spr->f08 = 3;
        } else {
            spr->draw_flags &= ~4;
            spr->f08 = -3;
        }
        spr->dir = spr->facing;
        spr->state = 3;
    }
    spr->frame++;
    if (spr->frame > 4)
        spr->frame = 1;
    if (spr->facing == 6) {
        if ((uint16_t)spr->x > spr->f24) {
            spr->facing = 4;
            spr->draw_flags &= ~4;
            spr->wait = Rand_Range(1, 5);
        }
        spr->x += 3;
    } else {
        if ((uint16_t)spr->x < spr->f22) {
            spr->facing = 6;
            spr->draw_flags |= 4;
            spr->wait = Rand_Range(1, 5);
        }
        spr->x -= 3;
    }
    return 1;
}

/* fires a ShotStraightProc shot from (x, y) in direction dir: used by 2:1f0e and 2:24e2 */
static void fire_shot(int16_t x, int16_t y, uint16_t dir)
{
    WAPSPRITE *shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);

    if (shot) {
        shot->x = x;
        shot->y = y;
        shot->dir = dir;
    }
}

/* 2:1f0e: opens (frames 1 to 8), fires four diagonal shots, closes again */
int OpenerDiagProc(WAPSPRITE *spr)
{
    switch (spr->state) {
    case 1:
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->state = 0x12;
        spr->wait = Rand_Range(50, 150);
        spr->draw_flags |= 0x20;
        spr->flags |= 0x10;
        break;
    case 0x12:
        spr->draw_flags &= ~0x20;
        spr->frame++;
        if (spr->frame == 8) {
            spr->wait = Rand_Range(15, 35);
            spr->state = 0x11;
        } else {
            spr->wait = 1;
        }
        break;
    case 0x11:
        fire_shot(spr->x - 12, spr->y - 12, 7);
        fire_shot(spr->x + 12, spr->y - 12, 9);
        fire_shot(spr->x - 12, spr->y + 12, 1);
        fire_shot(spr->x + 12, spr->y + 12, 3);
        spr->wait = Rand_Range(15, 35);
        spr->state = 0x13;
        break;
    case 0x13:
        spr->frame--;
        if (spr->frame == 1) {
            spr->wait = Rand_Range(50, 150);
            spr->state = 0x12;
            spr->draw_flags |= 0x20;
        } else {
            spr->wait = 1;
        }
        break;
    }
    return 1;
}

/* 2:2126: a magnet: while the player is level with it (within 25 pixels in y), drags the
 * player towards it along x, faster the closer the player is; rests when f32 runs out */
int MagnetProc(WAPSPRITE *spr)
{
    int16_t pull, dx;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
    } else if (spr->state == 0xb) {
        spr->frame = 1;
    } else {
        if (spr->state == 0x14) {
            if (spr->counter1-- == 0) {
                spr->state = 0xb;
                return 1;
            }
            spr->frame++;
            if (spr->frame > 4)
                spr->frame = 2;
            if ((int16_t)dist16(spr->y, g_player->y) < 25) {
                pull = 1;
                dx = (int16_t)dist16(spr->x, g_player->x);
                if (dx < 5)
                    pull = 0;
                if (dx < 250)
                    pull++;
                if (dx < 125)
                    pull++;
                if (spr->facing == 4) {
                    if (g_player->x < spr->x)
                        g_player->x += pull;
                } else {
                    if (g_player->x > spr->x)
                        g_player->x -= pull;
                }
            }
        }
        return 1;
    }
    spr->state = 0x14;
    spr->wait = Rand_Range(50, 100);
    spr->counter1 = Rand_Range(200, 300);
    return 1;
}

/* fires two homing missiles (HomingMissileProc) at the player from either side of spr: used by
 * 2:2240 and 2:2b2e */
static void fire_missile_pair(WAPSPRITE *spr)
{
    WAPSPRITE *missile;

    missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
    if (missile) {
        missile->x = spr->x + 0x1c;
        missile->y = spr->y + 6;
        missile->dir = 6;
        missile->f58 = 6;
        missile->f5a = 0;
        missile->timer = 100;
        missile->timer2 = 8;
        missile->target = g_player;
    }
    missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
    if (missile) {
        missile->x = spr->x - 0x1d;
        missile->y = spr->y + 5;
        missile->dir = 4;
        missile->f58 = -6;
        missile->f5a = 0;
        missile->timer = 100;
        missile->timer2 = 8;
        missile->target = g_player;
    }
}

/* 2:2240: flies in (direction f56) to the coordinate f22, waits f2a frames, fires two homing
 * missiles, waits f2c frames, then flies off in direction f5c and is removed */
int FlyInShooterProc(WAPSPRITE *spr)
{
    switch (spr->state) {
    case 1:
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        if (spr->facing == 6)
            spr->draw_flags |= 4;
        else
            spr->draw_flags &= ~4;
        spr->state = 0xd;
        if (spr->f2a == 0)
            spr->f2a = 0x23;
        if (spr->f2c == 0)
            spr->f2c = 0x23;
        return 1;
    case 0xd:
        if (spr->dir == 2) {
            spr->y++;
            if (spr->y > (int16_t)spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 8) {
            spr->y--;
            if (spr->y < (int16_t)spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 4) {
            spr->x--;
            if (spr->x < (int16_t)spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 6) {
            spr->x++;
            if (spr->x > (int16_t)spr->f22)
                spr->state = 0xb;
        }
        break;
    case 0xb:
        if (spr->f2a == 12)
            Sound_Play(0xe);
        if (spr->f2a-- == 0)
            spr->state = 0x11;
        break;
    case 0x11:
        fire_missile_pair(spr);
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        spr->state = 0x14;
        return 1;
    case 0x14:
        if (spr->f2c-- == 0)
            spr->state = 0xe;
        break;
    case 0xe:
        /* note: these set f1c to 1 (=) where other procedures or 1 into it (|=) */
        if (spr->facing == 2) {
            spr->y += 2;
            if (spr->y > 0x160)
                spr->flags = 1;
        }
        if (spr->facing == 8) {
            spr->y -= 2;
            if (spr->y < -0x20)
                spr->flags = 1;
        }
        if (spr->facing == 4) {
            spr->x -= 2;
            if (spr->x < -0x20)
                spr->flags = 1;
        }
        if (spr->facing == 6) {
            spr->x += 2;
            if (spr->x > 0x220)
                spr->flags = 1;
        }
        break;
    default:
        return 1;
    }
    spr->frame++;
    if (spr->frame > 4)
        spr->frame = 1;
    return 1;
}

/* 2:24e2: hangs from the ceiling (or stands on the floor when f1e bit 1 is set), stretches out
 * along the tables g_stretchSteps (y steps) and g_stretchDelays (frame delays), fires two diagonal shots, and
 * draws back. Its clip rectangle fba..fc0 is cut at f22 */
int StretcherProc(WAPSPRITE *spr)
{
    int16_t dy;
    uint16_t dir1, dir2;
    uint16_t i;

    switch (spr->state) {
    case 1:
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->state = 0x12;
        spr->step = 0;
        spr->wait = Rand_Range(50, 150);
        spr->draw_flags &= ~0x20;
        spr->clip_left = 0;
        spr->clip_right = 0x1ff;
        spr->clip_top = 0;
        spr->clip_bottom = 0x13f;
        if (spr->draw_flags & 2)
            spr->clip_top = spr->f22;
        else
            spr->clip_bottom = spr->f22;
        return 1;
    case 0x12:
        i = spr->step;
        if (spr->frame == 1)
            spr->f22 = g_stretchDelays[i];
        if (spr->draw_flags & 2)
            spr->y += g_stretchSteps[i];
        else
            spr->y -= g_stretchSteps[i];
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        if (spr->frame == 1)
            spr->step++;
        if (g_stretchSteps[spr->step] == TBL_END) {
            Rand_Range(10, 30);    /* result unused: the compiler dropped a dead store to f16 */
            spr->state = 0x11;
        }
        break;
    case 0x11:
        if (spr->draw_flags & 2) {
            dy = 14;
            dir1 = 3;
            dir2 = 1;
        } else {
            dy = -14;
            dir1 = 7;
            dir2 = 9;
        }
        fire_shot(spr->x, spr->y + dy, dir1);
        fire_shot(spr->x, spr->y + dy, dir2);
        spr->wait = Rand_Range(10, 30);
        spr->step--;
        spr->state = 0x13;
        return 1;
    case 0x13:
        if (spr->frame == 1)
            spr->f22 = g_stretchDelays[spr->step];
        if (spr->draw_flags & 2)
            spr->y -= g_stretchSteps[spr->step];
        else
            spr->y += g_stretchSteps[spr->step];
        if (spr->frame == 1)
            spr->step--;
        spr->frame--;
        if (spr->frame < 1)
            spr->frame = 4;
        if (spr->step == 0) {
            Rand_Range(50, 150);   /* result unused, as above */
            spr->state = 0x12;
        }
        break;
    default:
        return 1;
    }
    spr->wait = spr->f22;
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

/* 2:276e: drifts to a random point (f08, f0a), opens (frames 1 to 8), fires one ShotVectorProc
 * shot aimed at the player, closes and picks a new point */
int DrifterProc(WAPSPRITE *spr)
{
    WAPSPRITE *shot;
    uint16_t f;

    switch (spr->state) {
    case 1:
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->draw_flags |= 1;
        spr->f08 = Rand_Range(0x80, 0x180);
        spr->f0a = Rand_Range(0x40, 0xc8);
        spr->wait = Rand_Range(15, 40);
        spr->state = 8;
        break;
    case 8:
        if (spr->x < spr->f08)
            spr->x++;
        else if (spr->x > spr->f08)
            spr->x--;
        if (spr->y < spr->f0a)
            spr->y++;
        else if (spr->y > spr->f0a)
            spr->y--;
        if (spr->x == spr->f08 && spr->y == spr->f0a) {
            spr->wait = Rand_Range(10, 30);
            spr->state = 0x12;
        }
        break;
    case 0x12:
        spr->frame++;
        spr->wait = 1;
        if (spr->frame == 8)
            spr->state = 0x11;
        break;
    case 0x11:
        spr->frame = 9;
        shot = WAP_AddSprite(g_wap, ShotVectorProc, 1, 5);
        if (shot) {
            shot->x = spr->x;
            shot->y = spr->y;
            /* x speed -8 (left) when the player is within 25 pixels in x: as in the original */
            shot->f58 = aim_speed(spr->x, g_player->x, -8);
            shot->f5a = aim_speed(spr->y, g_player->y, 0);
        }
        spr->wait = Rand_Range(10, 30);
        spr->state = 0x13;
        break;
    case 0x13:
        f = spr->frame;
        if (f > 6)
            f = 6;
        f--;
        spr->wait = 1;
        spr->frame = f;
        if (f == 1) {
            spr->state = 8;
            spr->f08 = Rand_Range(0x80, 0x180);
            spr->f0a = Rand_Range(0x40, 0xc8);
            spr->wait = Rand_Range(35, 75);
        }
        break;
    }
    return 1;
}

/* 2:2b2e: patrols between f26 and f28 at a random speed of 1 or 2, pausing 10 frames at each
 * turn, and every 50 to 80 frames fires two homing missiles */
int PatrolBossProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        spr->proc_hit = BossHurtProc;
        spr->proc_killed = BossDieProc;
        spr->state = 8;
        spr->timer = Rand_Range(50, 80);
        spr->f08 = Rand_Range(1, 2);
        spr->step = 0;
        spr->energy += 25;
        spr->f26 += 16;
        spr->f28 -= 16;
        return 1;
    }
    spr->frame++;
    if (spr->frame > 4)
        spr->frame = 1;
    if (spr->timer2 > 0) {
        spr->timer2--;
        return 1;
    }
    if (spr->state != 8)
        return 1;
    if (spr->facing == 4) {
        if ((uint16_t)spr->x < spr->f26) {
            spr->facing = 6;
            spr->draw_flags |= 4;
            spr->timer = Rand_Range(50, 80);
            spr->timer2 = 10;
            spr->f08 = Rand_Range(1, 2);
        }
        spr->x -= spr->f08;
    } else {
        if ((uint16_t)spr->x > spr->f28) {
            spr->facing = 4;
            spr->draw_flags &= ~4;
            spr->timer = Rand_Range(50, 80);
            spr->timer2 = 10;
            spr->f08 = Rand_Range(1, 2);
        }
        spr->x += spr->f08;
    }
    if (--spr->timer == 0) {
        spr->timer = Rand_Range(50, 80);
        if (Rand_Chance(30))
            Sound_Play(0x10);
        fire_missile_pair(spr);
    }
    return 1;
}

/* 2:2d7a: a vehicle that crosses the screen from one side to the other at speed f22. Its image
 * f0c cycles through 0x17, 0x18, 0x19 (g_vehicleImage), each with its own height and gun position
 * (f5e, f60). In the middle of the screen it may fire a homing missile. When off the screen
 * it starts again (f70 = 1) and counts one more pass in g_vehiclePasses */
int VehicleProc(WAPSPRITE *spr)
{
    WAPSPRITE *missile;

    if (spr->state == 1) {
        if (Rand_Chance(50)) {
            spr->dir = spr->facing = 4;
            spr->x = 0x237;
        } else {
            spr->dir = spr->facing = 6;
            spr->x = -50;
        }
        if (g_vehicleImage < 0x17)
            g_vehicleImage = 0x18;
        spr->image = g_vehicleImage;
        g_vehicleImage++;
        if (g_vehicleImage > 0x19)
            g_vehicleImage = 0x17;
        if (spr->image == 0x17) {
            spr->y = 0x11b;
            spr->gun_x = 0x1b;
            spr->gun_y = -8;
            spr->f22 = 1;
        }
        if (spr->image == 0x18) {
            spr->y = 0x110;
            spr->gun_x = 0x39;
            spr->gun_y = 6;
            spr->f22 = 2;
        }
        if (spr->image == 0x19) {
            spr->y = 0x10b;
            spr->gun_x = 0x0e;
            spr->gun_y = -2;
            spr->f22 = 1;
        }
        spr->state = 3;
    }
    if (spr->x > 0x96 && spr->x < 0x15e && Rand_Chance(10) && Rand_Chance(30)) {
        missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
        if (missile) {
            missile->dir = spr->facing;
            if (spr->facing == 4) {
                missile->x = spr->x - spr->gun_x;
                missile->y = spr->y + spr->gun_y;
                missile->f58 = -6;
            } else {
                missile->x = spr->x + spr->gun_x;
                missile->y = spr->y + spr->gun_y;
                missile->f58 = 6;
            }
            missile->f5a = 0;
            missile->timer = Rand_Range(75, 200);
            missile->timer2 = 8;
            missile->target = g_player;
        }
    }
    if (spr->dir == 6) {
        spr->draw_flags |= 4;
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        spr->x += spr->f22;
        if (spr->x <= 0x23a)
            return 1;
    } else {
        spr->draw_flags &= ~4;
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        spr->x -= spr->f22;
        if (spr->x >= -0x37)
            return 1;
    }
    spr->state = 1;
    g_vehiclePasses++;
    return 1;
}

/* sets up the mirror-image sprites 2:2fb0, 2:3052 and 2:30f0: an 8 x 34 body box */
static void mirror_init(WAPSPRITE *spr)
{
    spr->box_left = 0;
    spr->box_right = 8;
    spr->box_top = 1;
    spr->box_bottom = 0x1e;
    spr->energy = 3;
    spr->state = 8;
    spr->proc_killed = EnemyDieProc;
    spr->height = 0x22;
    spr->width = 8;
}

/* 2:2fb0: a mirror image of the player, reflected through the centre of the screen
 * (both x and y flipped) */
int MirrorXYProc(WAPSPRITE *spr)
{
    uint16_t flags;

    if (spr->state == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->image = g_player->image;
    spr->frame = g_player->frame;
    spr->x = 0x1fe - g_player->x;
    spr->y = 0x13e - g_player->y;
    flags = 0;
    if (!(g_player->draw_flags & 4))
        flags = 4;
    flags |= 2;
    spr->draw_flags = flags;
    return 1;
}

/* 2:3052: a mirror image of the player, reflected left to right */
int MirrorXProc(WAPSPRITE *spr)
{
    if (spr->state == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->image = g_player->image;
    spr->frame = g_player->frame;
    spr->x = 0x1fe - g_player->x;
    spr->y = g_player->y;
    spr->draw_flags = 0;
    if (!(g_player->draw_flags & 4))
        spr->draw_flags = 4;
    return 1;
}

/* 2:30f0: a mirror image of the player, reflected top to bottom */
int MirrorYProc(WAPSPRITE *spr)
{
    uint16_t flags;

    if (spr->state == 1) {
        mirror_init(spr);
        return 1;
    }
    spr->image = g_player->image;
    spr->frame = g_player->frame;
    spr->x = g_player->x;
    spr->y = 0x13e - g_player->y;
    flags = 0;
    if (!(g_player->draw_flags & 2))
        flags = 2;
    if (g_player->draw_flags & 4)
        flags |= 4;
    spr->draw_flags = flags;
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
    g_instance = hInstance;
    g_cheatMode = 0;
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
    if (!InitInstance(hInstance, nCmdShow))
        return 0;
    Music_Play("micro1.m01");               /* the title music */
    Sound_PlayFile("micro1.wav");               /* the sound effects */
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!TranslateAccelerator(g_mainWnd, g_accel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return msg.wParam;
}

/* 2:32ac: registers the window class, as WinMain does itself; never called */
BOOL InitApplication(HINSTANCE hInstance)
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
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    int16_t i, c;

    g_instance = hInstance;
    Sys_GetMachineInfo();
    if (GetModuleFileName(g_instance, g_iniPath, 0x80) == 0)
        strcpy(g_iniPath, "micro1.ini");
    i = 0;
    if ((int16_t)strlen(g_iniPath) > 0) {
        /* cut the name at its first '.'. The loop's other test, c != 0x5d00, is never false
         * (c is a sign-extended char), so a name without a '.' would be searched past its end */
        c = (int8_t)g_iniPath[0];
        while (c != 0x5d00) {
            if (c == '.') {
                g_iniPath[i] = 0;
                break;
            }
            i++;
            c = (int8_t)g_iniPath[i];
        }
        strcat(g_iniPath, ".INI");
    }
    g_skipFrames = GetPrivateProfileInt("Speed", "SkipFrames", 0, g_iniPath);
    g_soundOn = GetPrivateProfileInt("Sound", "SoundOn", 1, g_iniPath);
    g_musicOn = GetPrivateProfileInt("Sound", "Music", 1, g_iniPath);
    g_useWaveMix = GetPrivateProfileInt("Sound", "UseWaveMix", 0, g_iniPath);
    g_fancyWipes = GetPrivateProfileInt("Display", "FancyWipes", 0, g_iniPath);
    g_remapPal = GetPrivateProfileInt("Display", "RemapPal", 1, g_iniPath);
    g_energyBar = GetPrivateProfileInt("Display", "EnergyBar", 1, g_iniPath);
    g_timerMs = GetPrivateProfileInt("Speed", "Timer", 45, g_iniPath);
    g_numRuns = GetPrivateProfileInt("Use", "NumRuns", 0, g_iniPath);
    g_newNumRuns = GetPrivateProfileInt("Use", "NewNumRuns", 0, g_iniPath);
    /* the timer, in ms, kept within 10 to 10000 (unsigned compares) */
    if (g_timerMs < 10)
        g_timerMs = 10;
    if (g_timerMs > 10000)
        g_timerMs = 10000;

    g_mainWnd = CreateWindow("MicroManClass", "MicroMan - Adventure 1",
                          WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          0x220, (int16_t)((g_textHeight + 0xb0) * 2),
                          NULL, NULL, hInstance, NULL);
    if (!g_mainWnd)
        return FALSE;

    if (g_soundDevice) {
        /* sound effects available */
        CheckMenuItem(GetMenu(g_mainWnd), IDM_SOUNDS, g_soundOn ? MF_CHECKED : MF_UNCHECKED);
        CheckMenuItem(GetMenu(g_mainWnd), IDM_MIXEFFECTS, g_useWaveMix ? MF_CHECKED : MF_UNCHECKED);
    } else {
        CheckMenuItem(GetMenu(g_mainWnd), IDM_SOUNDS, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_mainWnd), IDM_SOUNDS, MF_GRAYED);
        EnableMenuItem(GetMenu(g_mainWnd), IDM_828, MF_GRAYED);
        EnableMenuItem(GetMenu(g_mainWnd), IDM_MIXEFFECTS, MF_GRAYED);
    }
    if (g_midiDevice) {
        /* music available */
        CheckMenuItem(GetMenu(g_mainWnd), IDM_MUSIC, g_musicOn ? MF_CHECKED : MF_UNCHECKED);
    } else {
        g_musicOn = 0;
        CheckMenuItem(GetMenu(g_mainWnd), IDM_MUSIC, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_mainWnd), IDM_MUSIC, MF_GRAYED);
    }
    CheckMenuItem(GetMenu(g_mainWnd), IDM_SKIPFRAMES, g_skipFrames ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(GetMenu(g_mainWnd), IDM_FANCYWIPES, g_fancyWipes ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(GetMenu(g_mainWnd), IDM_ENERGYBAR, g_energyBar ? MF_CHECKED : MF_UNCHECKED);
    ShowWindow(g_mainWnd, nCmdShow);
    return TRUE;
}
