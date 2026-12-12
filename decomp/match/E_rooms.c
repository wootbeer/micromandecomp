/* E_rooms.c: the rooms (matching build). See src/wap/E_rooms.c for what each function does. */
#include "mm16.h"

/* differs: the original counts the loop down with just dec cx / jne; this compares cx with ax
 * (holding 0) as well. The loop's source shape is still to be found. */
/* 1:82c4 */
BOOL WAP_InitRooms(WAP FAR *w, int arg)
{
    int i;

    if (w == NULL)
        return FALSE;
    w->f4bc8 = arg;
    w->room_count = 0;
    w->room = 0xffff;
    for (i = 0; i < 256; i++) {
        w->rooms[i].index = -1;
        w->rooms[i].tile_map_mem = 0;
        w->rooms[i].objects_mem = 0;
    }
    return TRUE;
}

/* 1:86d6 */
BOOL WAP_SetObjectProc(WAP FAR *w, SPRITEPROC proc, unsigned type)
{
    if (w == NULL || --type >= 0xff)
        return FALSE;
    w->object_proc[type] = proc;
    return TRUE;
}

/* 1:89e2 */
int WAP_SpawnRoomObjects(WAP FAR *w)
{
    int count;
    unsigned n;
    unsigned r;

    if (w->room == 0 || w->room > 0x100)
        return 0;
    r = w->room - 1;
    count = 0;
    for (n = 1; (unsigned)w->rooms[r].object_count >= n; n++)
        if (WAP_SpawnObject(w, n) != NULL)
            count++;
    return count;
}

/* 1:8bac */
int WAP_StoreAllObjects(WAP FAR *w)
{
    WAPSPRITE FAR *spr = w->sprites;
    int count = 0;
    unsigned i;

    for (i = 0; i < (unsigned)w->sprite_count; i++, spr++)
        count += WAP_StoreObject(w, spr);
    return count;
}

/* 1:9222 */
int WAP_GetRoomUp(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_up;
}

/* 1:9256 */
int WAP_GetRoomDown(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_down;
}

/* 1:928a */
int WAP_GetRoomRight(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_right;
}

/* 1:92be */
int WAP_GetRoomLeft(WAP FAR *w)
{
    unsigned r = w->room;

    if (r == 0)
        return 0;
    r--;
    if (w->rooms[r].index == -1)
        return 0;
    return w->rooms[r].room_left;
}
