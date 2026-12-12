Matching status
===============

Written by `python decomp/tools/match.py all`. A function counts when every byte of it
matches MICRO1.EXE (only the bytes fixups fill in are left out).

11 of 12 functions written so far match (598 bytes); the game and the engine
have 164 functions in all (the C run-time at 2:8A04-A220 comes from the compiler's
library and is not written).

| File | Matching | Bytes | Functions |
|---|---|---|---|
| A_pages.c | 1 of 1 | 34 | WAP_SetWipe |
| E_rooms.c | 7 of 8 | 460 | WAP_InitRooms (differs), WAP_SetObjectProc, WAP_SpawnRoomObjects, WAP_StoreAllObjects, WAP_GetRoomUp, WAP_GetRoomDown, WAP_GetRoomRight, WAP_GetRoomLeft |
| H_wndproc.c | 1 of 1 | 48 | DlgAbout |
| I_player.c | 2 of 2 | 56 | Rand_Range, Rand_Chance |
