Matching status
===============

Written by `python decomp/tools/match.py all`. A function counts when every byte of it
matches MICRO1.EXE (only the bytes fixups fill in are left out).

143 of 173 functions written so far match (36871 bytes); the game and the engine
have 173 functions in all (the C run-time at 2:8A04-A220 comes from the compiler's
library and is not written).

| File | Matching | Bytes | Functions |
|---|---|---|---|
| A_pages.c | 8 of 15 | 2049 | WAP_InitPages (differs), WAP_ShowPage (differs), WAP_ShowFrame, WAP_LoadPage (differs), WAP_WipePage (differs), WAP_SetWipe, WAP_InitPats, WAP_AddPat, WAP_DrawPats, WAP_DrawPatNoClip (differs), WAP_MergeRects, WAP_LoadPageRLE (differs), WAP_Init (differs), WAP_Done, WAP_CopyPage |
| B_drawpat.c | 1 of 2 | 178 | WAP_DrawPat (differs), WAP_ShowPats |
| C_sprites.c | 9 of 13 | 2928 | WAP_InitImages, WAP_ReadImage (differs), WAP_LoadImage, WAP_InitSprites (differs), WAP_AddSprite, WAP_DelSprites, WAP_DelSprite, WAP_RandomSprite (differs), WAP_MoveSprites, WAP_DrawSprites, WAP_DrawSpriteNoClip (differs), WAP_ShowSprites, WAP_ForgetSprites |
| D_drawsprite.c | 0 of 1 | 0 | WAP_DrawSprite (differs) |
| E_rooms.c | 12 of 15 | 2786 | WAP_CheckCollisions (differs), WAP_InitRooms, WAP_LoadRooms, WAP_SetObjectProc, WAP_SpawnObject (differs), WAP_SpawnRoomObjects, WAP_StoreObject, WAP_StoreAllObjects, WAP_SetRoom, WAP_ChangeRoom (differs), WAP_DrawRoomLayer, WAP_GetRoomUp, WAP_GetRoomDown, WAP_GetRoomRight, WAP_GetRoomLeft |
| F_tiles.c | 34 of 38 | 8232 | WAP_MoveInRoom (differs), WAP_LadderAt, WAP_OnFloor, WAP_GetTile, WAP_SetTile, WAP_DrawUnderTile, WAP_TileRect, WAP_HitWallRight, WAP_HitWallLeft, WAP_HitCeiling, WAP_ClimbUp (differs), WAP_ClimbDown, WAP_OnPlatform, WAP_InitPal, WAP_LoadPal, WAP_RealizePal, WAP_RestorePal, WAP_Remap16, WAP_IdentityPal (differs), WAP_RemapImages (differs), WAP_RemapPage, WAP_RemapPages, Save_CreateFile, Save_ReadFile, Save_WriteFile, Save_AskSaveSlot, Save_AskRestoreSlot, DlgSaveGame, DlgRestoreGame, Save_StoreSlot, Save_LoadSlot, Music_Init, Music_Done, Music_Play, Music_Stop, Music_Replay, Music_Pause, Music_Resume |
| G_enemies.c | 32 of 34 | 12302 | WalkerProc, ShotStraightProc, ShotArcProc, ShotBobProc, ShotVectorProc, EnemyHurtProc, BossHurtProc, PuffProc, SmallPuffProc, EnemyDieProc, BossDieProc, FlyerDieProc, FloorGunnerProc, OpenerAimProc, PatrolShooterProc, WanderShooterProc, FlyerProc, HomingMissileProc, JumpBossProc (differs), ThrowerProc, FastWalkerProc, OpenerDiagProc, MagnetProc, FlyInShooterProc, StretcherProc, DrifterProc, PatrolBossProc, VehicleProc, MirrorXYProc, MirrorXProc, MirrorYProc, WinMain, InitApplication, InitInstance (differs) |
| H_wndproc.c | 3 of 5 | 392 | MainWndProc (differs), DlgAbout, DlgAboutMonolith, DlgQuickRef, DlgSetAniSpeed (differs) |
| I_player.c | 44 of 50 | 8004 | Sys_GetMachineInfo, Timer_Set, Util_AskYesNo, Util_Wait, Util_InfoBox, Util_DebugText, Util_ErrorBox, Util_DebugInt, Util_DebugLong, Util_FileExists, Util_ReplaceExt, Rand_Range, Rand_Chance, PlatformProc, PlatformStopProc (differs), PlatformRideProc, PowerUpProc, PowerUpTouchProc, EnergyBarProc (differs), TeleporterProc, TeleporterTouchProc, EnergyItemProc, EnergyItemTouchProc, SpringboardProc (differs), SaveDiskProc, SaveDiskTouchProc, FlipTileProc, TileFlickerProc, DemoDecorProc, GameEndProc, PlayerInit, PlayerProc (differs), PlayerShotProc, PlayerHurtProc, PlayerDieProc, DemoPlayerProc, HomingShotProc (differs), PlayerFire (differs), PlayerShotHitProc, Sound_Init, Sound_Done, Sound_FreeFiles, Sound_PlayFile, Sound_PlayFileSnd, Sound_Play, Sound_PlayAlways, Sound_Pump, Sound_Activate, Sound_Stop, Sound_SetWaveMix |

Closest to matching
-------------------

The functions that differ, by how many of the original's instructions line up with the
built ones (`python decomp/tools/fdiff.py diff FILE FUNC` shows where they part).

| Function | File | Instructions lined up |
|---|---|---|
| WAP_IdentityPal | F_tiles.c | 177 of 178 |
| PlatformStopProc | I_player.c | 93 of 98 |
| WAP_ChangeRoom | E_rooms.c | 201 of 206 |
| WAP_ClimbUp | F_tiles.c | 279 of 285 |
| WAP_RemapImages | F_tiles.c | 117 of 123 |
| SpringboardProc | I_player.c | 129 of 137 |
| WAP_Init | A_pages.c | 87 of 99 |
| HomingShotProc | I_player.c | 231 of 247 |
| WAP_RandomSprite | C_sprites.c | 71 of 87 |
| WAP_ShowPage | A_pages.c | 38 of 56 |
| MainWndProc | H_wndproc.c | 2112 of 2131 |
| DlgSetAniSpeed | H_wndproc.c | 165 of 186 |
| EnergyBarProc | I_player.c | 26 of 48 |
| InitInstance | G_enemies.c | 276 of 308 |
| JumpBossProc | G_enemies.c | 170 of 205 |
| WAP_LoadPage | A_pages.c | 196 of 237 |
| WAP_InitSprites | C_sprites.c | 105 of 149 |
| WAP_MoveInRoom | F_tiles.c | 455 of 499 |
| WAP_DrawSpriteNoClip | C_sprites.c | 188 of 249 |
| WAP_InitPages | A_pages.c | 173 of 234 |
| WAP_ReadImage | C_sprites.c | 169 of 263 |
| WAP_SpawnObject | E_rooms.c | 113 of 212 |
| PlayerProc | I_player.c | 424 of 540 |
| PlayerFire | I_player.c | 174 of 298 |
| WAP_LoadPageRLE | A_pages.c | 120 of 252 |
| WAP_WipePage | A_pages.c | 499 of 683 |
| WAP_DrawPatNoClip | A_pages.c | 136 of 372 |
| WAP_CheckCollisions | E_rooms.c | 712 of 1134 |
| WAP_DrawSprite | D_drawsprite.c | 1157 of 3202 |
| WAP_DrawPat | B_drawpat.c | 679 of 3293 |
