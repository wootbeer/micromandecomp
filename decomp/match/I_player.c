/* I_player.c: utilities, objects, the player and sound (matching build). See src/game/I_player.c. */
#include "mm16.h"
#include <stdlib.h>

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
