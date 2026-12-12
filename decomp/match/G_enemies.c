/* G_enemies.c: the enemies' sprite procedures, WinMain and the set-up (matching build).
 * See src/game/G_enemies.c. */
#include "mm16.h"
#include <stdlib.h>

/* width and height are unsigned here (halved with shr). */
#define UWIDTH(s) (*(unsigned FAR *)&(s)->width)
#define UHEIGHT(s) (*(unsigned FAR *)&(s)->height)
/* dir (or f58) has another type than its neighbour: dir = 6, f58 = 6 merge into one 32-bit store */
#define UDIR(s) (*(unsigned FAR *)&(s)->dir)

/* the mirror sprites' set-up: width and height are set first and read back, so the compiler
 * keeps them in registers */
#define MIRROR_INIT(spr) \
    spr->width = 8; \
    spr->height = 0x22; \
    spr->box_left = 0; \
    spr->box_right = spr->width; \
    spr->box_top = 1; \
    spr->box_bottom = spr->height - 4; \
    spr->energy = 3; \
    spr->state = 8; \
    spr->proc_killed = EnemyDieProc

/* 2:0000 */
int WalkerProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        if (spr->state == 3) {
            spr->frame++;
            if (spr->frame == 5 && Rand_Chance(75))
                spr->frame = 1;
            if (spr->frame > 8)
                spr->frame = 1;
            if (spr->dir == 4) {
                spr->draw_flags &= ~4;
                spr->x--;
                if ((unsigned)spr->x < (unsigned)spr->f22)
                    spr->dir = 6;
            } else {
                spr->draw_flags |= 4;
                spr->x++;
                if ((unsigned)spr->x > (unsigned)spr->f24)
                    spr->dir = 4;
            }
        }
        return 1;
    }
    spr->width = 0x32;
    spr->height = 0x20;
    spr->box_left = 5;
    spr->box_right = spr->width - 5;
    spr->box_top = 4;
    spr->box_bottom = spr->height - 4;
    spr->body_left = 0;
    spr->body_right = spr->width;
    spr->body_top = 0;
    spr->body_bottom = spr->height - 1;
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
    return 1;
}

/* 2:0122 */
int ShotStraightProc(WAPSPRITE FAR *spr)
{
    unsigned dir;

    if (spr->state != 1) {
        dir = spr->dir;
        if (dir == 6) {
            spr->x += 8;
            if (spr->x > 0x20a)
                spr->flags |= 1;
        } else if (dir == 9) {
            spr->x += 7;
            spr->y -= 7;
            if (spr->x > 0x20a)
                spr->flags |= 1;
            if (spr->y < -10)
                spr->flags |= 1;
        } else if (dir == 1) {
            spr->x -= 7;
            spr->y += 7;
            if (spr->x < -10)
                spr->flags |= 1;
            if (spr->y > 0x14a)
                spr->flags |= 1;
        } else if (dir == 3) {
            spr->x += 7;
            spr->y += 7;
            if (spr->x > 0x20a)
                spr->flags |= 1;
            if (spr->y > 0x14a)
                spr->flags |= 1;
        } else if (dir == 7) {
            spr->x -= 7;
            spr->y -= 7;
            if (spr->x < -10)
                spr->flags |= 1;
            if (spr->y < -10)
                spr->flags |= 1;
        } else {
            spr->x -= 8;
            if (spr->x < -10)
                spr->flags |= 1;
        }
        return 1;
    }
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

/* 2:0230 */
int ShotArcProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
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
    spr->image = 0x15;
    spr->frame = 4;
    UWIDTH(spr) = 5;
    UHEIGHT(spr) = 5;
    spr->state = 8;
    spr->f72 = 0;
    spr->move_flags = 0;
    spr->damage = 1;
    spr->draw_flags |= 1;
    spr->f2a = Rand_Range(5, 20);
    spr->step = 0;
    return 1;
}

/* 2:0336 */
int ShotBobProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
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

/* 2:03dc */
int ShotVectorProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->x += spr->f58;
        spr->y += spr->f5a;
        if (spr->x > 0x20a)
            spr->flags |= 1;
        if (spr->x < -10)
            spr->flags |= 1;
    } else {
        spr->image = 0x15;
        spr->frame = 4;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->damage = 1;
        spr->draw_flags |= 1;
    }
    return 1;
}

/* 2:043e */
int EnemyHurtProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *puff;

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

/* 2:04bc */
int BossHurtProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *puff;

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

/* 2:0540 */
int PuffProc(WAPSPRITE FAR *spr)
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
    if ((unsigned)spr->step > 5) {
        spr->flags |= 1;
        spr->step = 5;
    }
    return 1;
}

/* 2:05aa */
int SmallPuffProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->image = 0x1a;
        spr->width = 5;
        spr->height = 5;
        spr->state = 8;
        spr->step = 0;
        spr->damage = 0;
    }
    spr->frame = g_puffFrames[spr->step];
    spr->step++;
    if ((unsigned)spr->step > 3) {
        spr->flags |= 1;
        spr->step = 5;
    }
    return 1;
}

/* 2:0608 */
int EnemyDieProc(WAPSPRITE FAR *spr)
{
    int x, y;
    WAPSPRITE FAR *puff;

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
        x = ((unsigned)spr->width >> 1) + spr->x;
        y = ((unsigned)spr->height >> 1) + spr->y;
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
        if (g_shotFallSteps[spr->step] == TBL_END)
            spr->step--;
        spr->y += g_shotFallSteps[spr->step];
        spr->step++;
        if ((unsigned)(((unsigned)spr->height >> 1) + 0x14a) < (unsigned)spr->y)
            spr->flags |= 1;
    }
    return 1;
}

/* 2:0740 */
int BossDieProc(WAPSPRITE FAR *spr)
{
    int x, y;
    WAPSPRITE FAR *puff;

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
        x = (UWIDTH(spr) >> 1) + spr->x;
        y = (UHEIGHT(spr) >> 1) + spr->y;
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
        if (g_shotFallSteps[spr->step] == TBL_END)
            spr->step--;
        spr->y += g_shotFallSteps[spr->step];
        spr->step++;
        if ((UHEIGHT(spr) >> 1) + 0x14a < (unsigned)spr->y) {
            spr->draw_flags |= 0x20;
            spr->state = 0x63;
            spr->wait = 20;
            spr->f2a = 0;
        }
    } else if (spr->state == 0x63) {
        if (spr->f2a == 50) {
            WAP_SetTile(g_wap, 15, 3, 1);
        } else if (spr->f2a == 52) {
            WAP_SetTile(g_wap, 15, 2, 1);
            WAP_SetTile(g_wap, 15, 4, 1);
        } else if (spr->f2a == 54) {
            WAP_SetTile(g_wap, 15, 5, 1);
            WAP_SetTile(g_wap, 15, 1, 1);
        } else if (spr->f2a == 56) {
            WAP_SetTile(g_wap, 15, 0, 0x12);
            WAP_SetTile(g_wap, 15, 6, 0x33);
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

/* 2:0990 */
int FlyerDieProc(WAPSPRITE FAR *spr)
{
    int x, y, n;
    WAPSPRITE FAR *puff;

    if (spr->state != 0xc && spr->state != 0xa) {
        spr->state = 0xc;
        spr->hit_state = 3;
        spr->flags |= 0x10;
        spr->step = 0;
        spr->f0a = spr->y;
    }
    if (spr->state == 0xc) {
        for (n = 0; n < 2; n++) {
            x = (UWIDTH(spr) >> 1) + spr->x;
            y = (UHEIGHT(spr) >> 1) + spr->y;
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
        if (g_shotFallSteps[spr->step] == TBL_END)
            spr->step--;
        spr->y += g_shotFallSteps[spr->step];
        spr->step++;
        if ((UHEIGHT(spr) >> 1) + 0x14a < (unsigned)spr->y) {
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

/* 2:0b0c */
int FloorGunnerProc(WAPSPRITE FAR *spr)
{
    unsigned n;
    WAPSPRITE FAR *shot;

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
        if ((unsigned)spr->f2a < n) {
            spr->state = 0x11;
            spr->counter2 = 0;
        } else if (spr->x > g_player->x) {
            spr->facing = 4;
            spr->draw_flags &= ~4;
        } else {
            spr->facing = 6;
            spr->draw_flags |= 4;
        }
    } else if (spr->state == 0x11) {
        n = spr->counter2++;
        if ((unsigned)spr->f2c < n) {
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
        if ((unsigned)spr->f2a < n) {
            spr->state = 1;
            spr->counter2 = 0;
        }
    }
    return 1;
}

/* 2:0d26 */
int OpenerAimProc(WAPSPRITE FAR *spr)
{
    unsigned n;
    WAPSPRITE FAR *shot;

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
        *(unsigned FAR *)&spr->step = 0;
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
                shot->y = spr->y - spr->gun_y;
                shot->dir = 4;
                shot->f58 = -8;
                shot->f5a = 0;
                if (g_player->y > spr->y + 25)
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
                shot->y = spr->y - spr->gun_y;
                shot->dir = 6;
                shot->f58 = 8;
                shot->f5a = 0;
                if (g_player->y > spr->y + 20)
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

/* 2:10d8 */
int PatrolShooterProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *shot;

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
        if ((unsigned)abs(spr->y - g_player->y) < (unsigned)spr->height) {
            spr->state = 0x14;
            Sound_Play(4);
        } else if (spr->facing == 6) {
            if ((unsigned)spr->x > (unsigned)spr->f28) {
                spr->facing = 4;
                goto restart;
            } else {
                spr->x++;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
        } else {
            if ((unsigned)spr->x < (unsigned)spr->f26) {
                spr->facing = 6;
restart:
                spr->state = 1;
            } else {
                spr->x--;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            }
        }
    } else if (spr->state == 0x14) {
        if ((unsigned)abs(spr->y - g_player->y) > (unsigned)spr->height) {
            spr->state = 0xb;
        } else {
            if (spr->x < g_player->x) {
                spr->facing = 6;
                spr->draw_flags |= 4;
                if ((unsigned)spr->x < (unsigned)spr->f28 && Rand_Chance(90)) {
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
                if ((unsigned)spr->x > (unsigned)spr->f26 && Rand_Chance(90)) {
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
    }
    return 1;
}

/* 2:1352 */
int WanderShooterProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *shot;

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
        if ((unsigned)abs(spr->y - g_player->y) < (unsigned)spr->height)
            spr->state = 0x14;
    } else if (spr->state == 0x14) {
        if ((unsigned)abs(spr->y - g_player->y) > (unsigned)spr->height) {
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
        if ((unsigned)spr->counter2 < 0xfffc)
            spr->counter2 = Rand_Range(16, 48);
        if ((unsigned)abs(spr->x - g_player->x) <= (UWIDTH(spr) >> 2))
            return 1;
        if (Rand_Chance(40) || spr->counter2-- != 0) {
            if (spr->dir == spr->facing) {
                if ((unsigned)spr->x < (unsigned)spr->f26 || (unsigned)spr->x > (unsigned)spr->f28)
                    return 1;
                spr->x += spr->f08;
                spr->frame++;
                if (spr->frame > 4)
                    spr->frame = 1;
            } else {
                if ((unsigned)spr->x < (unsigned)spr->f26 || (unsigned)spr->x > (unsigned)spr->f28)
                    return 1;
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

/* 2:15d4 */
int FlyerProc(WAPSPRITE FAR *spr)
{
    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = FlyerDieProc;
        if (Rand_Chance(50))
            spr->facing = 6;
        else
            spr->facing = 4;
        if (spr->facing == 4) {
            spr->x = spr->width + 0x200;
            spr->draw_flags &= ~4;
        } else {
            spr->facing = spr->facing;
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
            if (spr->width + 0x200 < spr->x)
                spr->state = 1;
        } else {
            spr->x -= 6;
            if (-spr->width > spr->x)
                spr->state = 1;
        }
    }
    return 1;
}

/* 2:16d0 */
int HomingMissileProc(WAPSPRITE FAR *spr)
{
    int vx, vy, dx, dy;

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

/* differs: (the frame and the shared "frame = tbl[step]; step++" tail match now; the comment of
 * round 1 was stale) three things are left: 1. the original cross-jumps 'spr->timer =
 * Rand_Range(25, 35)' of state 0xd into the same call of state 0xe (push; jmp), this build the
 * other way round; 2. missile->f58 = -6 and f5a = 0 are two word stores with es reloaded between
 * them in the original, one dword store here (casting either field to unsigned does not change
 * it); 3. the original reloads es from [bp+8] at the start of some blocks (after the missile, in
 * 'dir = 6'). */
/* 2:1954 */
int JumpBossProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *missile;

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
        if (g_bossJumpSteps[spr->step] == TBL_END) {
            spr->step = 0;
            spr->state = 0xb;
            spr->timer2 = Rand_Range(5, 10);
            spr->timer = Rand_Range(25, 35);
        } else {
            spr->frame = g_bossJumpSteps[spr->step];
            spr->step++;
            return 1;
        }
    } else if (spr->state == 0xe) {
        spr->draw_flags &= ~0x20;
        if (g_bossFallSteps[spr->step] == TBL_END) {
            spr->step = 0;
            spr->state = 0xd;
            spr->timer2 = Rand_Range(5, 10);
            spr->wait = Rand_Range(3, 8);
            spr->draw_flags |= 0x20;
            if (spr->y == spr->f22)
                spr->y = spr->f24;
            else
                spr->y = spr->f22;
            spr->timer = Rand_Range(30, 45);
        } else {
            spr->frame = g_bossFallSteps[spr->step];
            spr->step++;
            return 1;
        }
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
                if ((unsigned)spr->x < (unsigned)spr->f26) {
                    spr->dir = 6;
                    goto turn;
                } else {
                    spr->x -= 2;
                    spr->frame++;
                    if (spr->frame > 4)
                        spr->frame = 1;
                }
            } else {
                if ((unsigned)spr->x > (unsigned)spr->f28) {
                    spr->dir = 4;
turn:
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

/* 2:1c50 */
int ThrowerProc(WAPSPRITE FAR *spr)
{
    unsigned f;
    WAPSPRITE FAR *shot;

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
        } else if ((unsigned)spr->f22 > (unsigned)spr->x || (unsigned)spr->f24 < (unsigned)spr->x) {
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

/* 2:1e2c */
int FastWalkerProc(WAPSPRITE FAR *spr)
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
        if ((unsigned)spr->x > (unsigned)spr->f24) {
            spr->facing = 4;
            spr->draw_flags &= ~4;
            spr->wait = Rand_Range(1, 5);
        }
        spr->x += 3;
    } else {
        if ((unsigned)spr->x < (unsigned)spr->f22) {
            spr->facing = 6;
            spr->draw_flags |= 4;
            spr->wait = Rand_Range(1, 5);
        }
        spr->x -= 3;
    }
    return 1;
}

/* 2:1f0e */
int OpenerDiagProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *shot;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->state = 0x12;
        spr->wait = Rand_Range(50, 150);
        spr->draw_flags |= 0x20;
        spr->flags |= 0x10;
    } else if (spr->state == 0x12) {
        spr->draw_flags &= ~0x20;
        spr->frame++;
        if (spr->frame == 8) {
            spr->wait = Rand_Range(15, 35);
            spr->state = 0x11;
        } else {
            spr->wait = 1;
        }
    } else if (spr->state == 0x11) {
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x - 12;
            shot->y = spr->y - 12;
            shot->dir = 7;
        }
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x + 12;
            shot->y = spr->y - 12;
            shot->dir = 9;
        }
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x - 12;
            shot->y = spr->y + 12;
            shot->dir = 1;
        }
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x + 12;
            shot->y = spr->y + 12;
            shot->dir = 3;
        }
        spr->wait = Rand_Range(15, 35);
        spr->state = 0x13;
    } else if (spr->state == 0x13) {
        spr->frame--;
        if (spr->frame == 1) {
            spr->wait = Rand_Range(50, 150);
            spr->state = 0x12;
            spr->draw_flags |= 0x20;
        } else {
            spr->wait = 1;
        }
    }
    return 1;
}

/* 2:2126 */
int MagnetProc(WAPSPRITE FAR *spr)
{
    int pull, dx;

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->state = 0x14;
        spr->wait = Rand_Range(50, 100);
        spr->counter1 = Rand_Range(200, 300);
    } else if (spr->state == 0xb) {
        spr->frame = 1;
        spr->state = 0x14;
        spr->wait = Rand_Range(50, 100);
        spr->counter1 = Rand_Range(200, 300);
    } else if (spr->state == 0x14) {
        if (spr->counter1-- == 0) {
            spr->state = 0xb;
            return 1;
        }
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 2;
        if (abs(spr->y - g_player->y) < 25) {
            pull = 1;
            dx = abs(spr->x - g_player->x);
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

/* 2:2240 */
int FlyInShooterProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *missile;

    if (spr->state == 1) {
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
    } else if (spr->state == 0xd) {
        if (spr->dir == 2) {
            spr->y++;
            if (spr->y > spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 8) {
            spr->y--;
            if (spr->y < spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 4) {
            spr->x--;
            if (spr->x < spr->f22)
                spr->state = 0xb;
        }
        if (spr->dir == 6) {
            spr->x++;
            if (spr->x > spr->f22)
                spr->state = 0xb;
        }
    } else if (spr->state == 0xb) {
        if (spr->f2a == 12)
            Sound_Play(0xe);
        if (spr->f2a-- == 0)
            spr->state = 0x11;
    } else if (spr->state == 0x11) {
        missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
        if (missile) {
            missile->x = spr->x + 0x1c;
            missile->y = spr->y + 6;
            UDIR(missile) = 6;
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
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        spr->state = 0x14;
        return 1;
    } else if (spr->state == 0x14) {
        if (spr->f2c-- == 0)
            spr->state = 0xe;
    } else if (spr->state == 0xe) {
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
    } else {
        return 1;
    }
    spr->frame++;
    if (spr->frame > 4)
        spr->frame = 1;
    return 1;
}

/* 2:24e2 */
int StretcherProc(WAPSPRITE FAR *spr)
{
    int dy;
    unsigned dir1, dir2;
    WAPSPRITE FAR *shot;

    if (spr->state == 1) {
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
    } else if (spr->state == 0x12) {
        if (spr->frame == 1)
            spr->f22 = g_stretchDelays[spr->step];
        if (spr->draw_flags & 2)
            spr->y += g_stretchSteps[spr->step];
        else
            spr->y -= g_stretchSteps[spr->step];
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        if (spr->frame == 1)
            spr->step++;
        if (g_stretchSteps[spr->step] == TBL_END) {
            spr->wait = Rand_Range(10, 30);
            spr->state = 0x11;
        }
        spr->wait = spr->f22;
    } else if (spr->state == 0x11) {
        if (spr->draw_flags & 2) {
            dy = 14;
            dir1 = 3;
            dir2 = 1;
        } else {
            dy = -14;
            dir1 = 7;
            dir2 = 9;
        }
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x;
            shot->y = spr->y + dy;
            shot->dir = dir1;
        }
        shot = WAP_AddSprite(g_wap, ShotStraightProc, 1, 5);
        if (shot) {
            shot->x = spr->x;
            shot->y = spr->y + dy;
            shot->dir = dir2;
        }
        spr->wait = Rand_Range(10, 30);
        spr->step--;
        spr->state = 0x13;
        return 1;
    } else if (spr->state == 0x13) {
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
            spr->wait = Rand_Range(50, 150);
            spr->state = 0x12;
        }
        spr->wait = spr->f22;
    }
    return 1;
}

/* 2:276e */
int DrifterProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *shot;
    

    if (spr->state == 1) {
        spr->proc_hit = EnemyHurtProc;
        spr->proc_killed = EnemyDieProc;
        spr->draw_flags |= 1;
        spr->f08 = Rand_Range(0x80, 0x180);
        spr->f0a = Rand_Range(0x40, 0xc8);
        spr->wait = Rand_Range(15, 40);
        spr->state = 8;
    } else if (spr->state == 8) {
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
    } else if (spr->state == 0x12) {
        spr->frame++;
        spr->wait = 1;
        if (spr->frame == 8)
            spr->state = 0x11;
    } else if (spr->state == 0x11) {
        spr->frame = 9;
        shot = WAP_AddSprite(g_wap, ShotVectorProc, 1, 5);
        if (shot) {
            shot->x = spr->x;
            shot->y = spr->y;
            shot->f58 = -8;
            *(unsigned FAR *)&shot->f5a = 0;
            if (g_player->x > spr->x + 25)
                shot->f58 = 4;
            if (spr->x + 50 < g_player->x)
                shot->f58 = 5;
            if (spr->x + 75 < g_player->x)
                shot->f58 = 6;
            if (spr->x + 80 < g_player->x)
                shot->f58 = 7;
            if (spr->x - 25 > g_player->x)
                shot->f58 = -4;
            if (spr->x - 50 > g_player->x)
                shot->f58 = -5;
            if (spr->x - 75 > g_player->x)
                shot->f58 = -6;
            if (spr->x - 80 > g_player->x)
                shot->f58 = -7;
            if (g_player->y > spr->y + 25)
                shot->f5a = 4;
            if (spr->y + 50 < g_player->y)
                shot->f5a = 5;
            if (spr->y + 75 < g_player->y)
                shot->f5a = 6;
            if (spr->y + 80 < g_player->y)
                shot->f5a = 7;
            if (spr->y - 25 > g_player->y)
                shot->f5a = -4;
            if (spr->y - 50 > g_player->y)
                shot->f5a = -5;
            if (spr->y - 75 > g_player->y)
                shot->f5a = -6;
            if (spr->y - 80 > g_player->y)
                shot->f5a = -7;
        }
        spr->wait = Rand_Range(10, 30);
        spr->state = 0x13;
    } else if (spr->state == 0x13) {
        if (spr->frame > 6)
            spr->frame = 6;
        spr->frame--;
        spr->wait = 1;
        if (spr->frame == 1) {
            spr->state = 8;
            spr->f08 = Rand_Range(0x80, 0x180);
            spr->f0a = Rand_Range(0x40, 0xc8);
            spr->wait = Rand_Range(35, 75);
        }
    }
    return 1;
}

/* 2:2b2e */
int PatrolBossProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *missile;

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
    } else {
    spr->frame++;
    if (spr->frame > 4)
        spr->frame = 1;
    if (spr->timer2 > 0) {
        spr->timer2--;
    } else if (spr->state == 8) {
    if (spr->facing == 4) {
        if ((unsigned)spr->x < (unsigned)spr->f26) {
            spr->facing = 6;
            spr->draw_flags |= 4;
            spr->timer = Rand_Range(50, 80);
            spr->timer2 = 10;
            spr->f08 = Rand_Range(1, 2);
        }
        spr->x -= spr->f08;
    } else {
        if ((unsigned)spr->x > (unsigned)spr->f28) {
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
        missile = WAP_AddSprite(g_wap, HomingMissileProc, 1, 5);
        if (missile) {
            missile->x = spr->x + 0x1c;
            missile->y = spr->y + 6;
            UDIR(missile) = 6;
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
    }
    }
    return 1;
}

/* 2:2d7a */
int VehicleProc(WAPSPRITE FAR *spr)
{
    WAPSPRITE FAR *missile;

    if (spr->state == 1) {
        if (Rand_Chance(50)) {
            spr->facing = spr->dir = 4;
            spr->x = 0x237;
        } else {
            spr->facing = spr->dir = 6;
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
        if (spr->x > 0x23a) {
            spr->state = 1;
            g_vehiclePasses++;
        }
    } else {
        spr->draw_flags &= ~4;
        spr->frame++;
        if (spr->frame > 4)
            spr->frame = 1;
        spr->x -= spr->f22;
        if (spr->x < -0x37) {
            spr->state = 1;
            g_vehiclePasses++;
        }
    }
    return 1;
}

/* 2:2fb0 */
int MirrorXYProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->image = g_player->image;
        spr->frame = g_player->frame;
        spr->x = 0x1fe - g_player->x;
        spr->y = 0x13e - g_player->y;
        spr->draw_flags = 0;
        if (!(g_player->draw_flags & 4))
            spr->draw_flags = 4;
        spr->draw_flags |= 2;
        return 1;
    }
    MIRROR_INIT(spr);
    return 1;
}

/* 2:3052 */
int MirrorXProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->image = g_player->image;
        spr->frame = g_player->frame;
        spr->x = 0x1fe - g_player->x;
        spr->y = g_player->y;
        spr->draw_flags = 0;
        if (!(g_player->draw_flags & 4))
            spr->draw_flags = 4;
        return 1;
    }
    MIRROR_INIT(spr);
    return 1;
}

/* 2:30f0 */
int MirrorYProc(WAPSPRITE FAR *spr)
{
    if (spr->state != 1) {
        spr->image = g_player->image;
        spr->frame = g_player->frame;
        spr->x = g_player->x;
        spr->y = 0x13e - g_player->y;
        spr->draw_flags = 0;
        if (!(g_player->draw_flags & 2))
            spr->draw_flags = 2;
        if (g_player->draw_flags & 4)
            spr->draw_flags |= 4;
        return 1;
    }
    MIRROR_INIT(spr);
    return 1;
}

/* 2:31a0 */
int PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASS wc;
    MSG msg;
    HWND hwnd;

    g_instance = hInstance;
    g_cheatMode = 0;
    if (hPrevInstance) {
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
    wc.hbrBackground = (HBRUSH)(COLOR_APPWORKSPACE + 1);
    wc.lpszMenuName = "MicroManMenu";
    wc.lpszClassName = "MicroManClass";
    if (!RegisterClass(&wc))
        return 0;
    if (!InitInstance(hInstance, nCmdShow))
        return 0;
    Music_Play("micro1.m01");
    Sound_PlayFile("micro1.wav");
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (!TranslateAccelerator(g_mainWnd, g_accel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    return msg.wParam;
}

/* 2:32ac */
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
    wc.hbrBackground = (HBRUSH)(COLOR_APPWORKSPACE + 1);
    wc.lpszMenuName = "MicroManMenu";
    wc.lpszClassName = "MicroManClass";
    return RegisterClass(&wc);
}

/* DIFFERS: the compiler places the "found '.'" block (g_iniPath[i] = 0) right after the loop; the original
 * has it after the CreateWindow check (je to +0x1d0), so the rest of the code is shifted. Tried in
 * round 2: the block inside 'if (!g_mainWnd) { return FALSE; dot: ...; goto cat; }', and a 'break'
 * out of the loop: this build still puts it before 'cat' (falling through into strcat). */
/* 2:330a */
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    int i;
    char c;

    g_instance = hInstance;
    Sys_GetMachineInfo();
    if (GetModuleFileName(g_instance, g_iniPath, 0x80) == 0)
        strcpy(g_iniPath, "micro1.ini");
    i = 0;
    if ((int)strlen(g_iniPath) > 0) {
        c = g_iniPath[0];
        while (c != 0x5d00) {
            if (c == '.')
                goto dot;
            i++;
            c = g_iniPath[i];
        }
cat:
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
    g_timerMs = max(g_timerMs, 10);
    g_timerMs = min(g_timerMs, 10000);

    g_mainWnd = CreateWindow("MicroManClass", "MicroMan - Adventure 1",
                          WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          0x220, (g_textHeight + 0xb0) * 2,
                          NULL, NULL, hInstance, NULL);
    if (!g_mainWnd)
        return FALSE;

    if (g_soundDevice) {
        if (g_soundOn)
        CheckMenuItem(GetMenu(g_mainWnd), 823, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 823, MF_UNCHECKED);
        if (g_useWaveMix)
        CheckMenuItem(GetMenu(g_mainWnd), 106, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 106, MF_UNCHECKED);
    } else {
        CheckMenuItem(GetMenu(g_mainWnd), 823, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_mainWnd), 823, MF_GRAYED);
        EnableMenuItem(GetMenu(g_mainWnd), 828, MF_GRAYED);
        EnableMenuItem(GetMenu(g_mainWnd), 106, MF_GRAYED);
    }
    if (g_midiDevice) {
        if (g_musicOn)
        CheckMenuItem(GetMenu(g_mainWnd), 942, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 942, MF_UNCHECKED);
    } else {
        g_musicOn = 0;
        CheckMenuItem(GetMenu(g_mainWnd), 942, MF_UNCHECKED);
        EnableMenuItem(GetMenu(g_mainWnd), 942, MF_GRAYED);
    }
    if (g_skipFrames)
        CheckMenuItem(GetMenu(g_mainWnd), 810, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 810, MF_UNCHECKED);
    if (g_fancyWipes)
        CheckMenuItem(GetMenu(g_mainWnd), 830, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 830, MF_UNCHECKED);
    if (g_energyBar)
        CheckMenuItem(GetMenu(g_mainWnd), 840, MF_CHECKED);
    else
        CheckMenuItem(GetMenu(g_mainWnd), 840, MF_UNCHECKED);
    ShowWindow(g_mainWnd, nCmdShow);
    return TRUE;
dot:
    g_iniPath[i] = 0;
    goto cat;
}
