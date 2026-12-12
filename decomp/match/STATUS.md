Matching status
===============

Written by `python decomp/tools/match.py all`. A function counts when every byte of it
matches MICRO1.EXE (only the bytes fixups fill in are left out).

118 of 166 functions written so far match (27161 bytes); the game and the engine
have 173 functions in all (the C run-time at 2:8A04-A220 comes from the compiler's
library and is not written).

| File | Matching | Bytes | Functions |
|---|---|---|---|
| A_pages.c | 8 of 14 | 2049 | WAP_InitPages (differs), WAP_ShowPage (differs), WAP_ShowFrame, WAP_LoadPage (differs), WAP_SetWipe, WAP_InitPats, WAP_AddPat, WAP_DrawPats, WAP_DrawPatNoClip (differs), WAP_MergeRects, WAP_LoadPageRLE (differs), WAP_Init (differs), WAP_Done, WAP_CopyPage |
| B_drawpat.c | 0 of 1 | 0 | WAP_ShowPats (differs) |
| C_sprites.c | 6 of 13 | 1778 | WAP_InitImages (differs), WAP_ReadImage (differs), WAP_LoadImage (differs), WAP_InitSprites (differs), WAP_AddSprite, WAP_DelSprites, WAP_DelSprite, WAP_RandomSprite (differs), WAP_MoveSprites, WAP_DrawSprites, WAP_DrawSpriteNoClip (differs), WAP_ShowSprites (differs), WAP_ForgetSprites |
| E_rooms.c | 9 of 15 | 1772 | WAP_CheckCollisions (differs), WAP_InitRooms (differs), WAP_LoadRooms, WAP_SetObjectProc, WAP_SpawnObject (differs), WAP_SpawnRoomObjects, WAP_StoreObject, WAP_StoreAllObjects, WAP_SetRoom (differs), WAP_ChangeRoom (differs), WAP_DrawRoomLayer (differs), WAP_GetRoomUp, WAP_GetRoomDown, WAP_GetRoomRight, WAP_GetRoomLeft |
| F_tiles.c | 26 of 38 | 4442 | WAP_MoveInRoom (differs), WAP_LadderAt, WAP_OnFloor (differs), WAP_GetTile, WAP_SetTile, WAP_DrawUnderTile, WAP_TileRect, WAP_HitWallRight (differs), WAP_HitWallLeft (differs), WAP_HitCeiling (differs), WAP_ClimbUp (differs), WAP_ClimbDown (differs), WAP_OnPlatform (differs), WAP_InitPal, WAP_LoadPal, WAP_RealizePal, WAP_RestorePal, WAP_Remap16, WAP_IdentityPal (differs), WAP_RemapImages (differs), WAP_RemapPage, WAP_RemapPages, Save_CreateFile, Save_ReadFile, Save_WriteFile, Save_AskSaveSlot, Save_AskRestoreSlot (differs), DlgSaveGame, DlgRestoreGame, Save_StoreSlot, Save_LoadSlot (differs), Music_Init, Music_Done, Music_Play, Music_Stop, Music_Replay, Music_Pause, Music_Resume |
| G_enemies.c | 32 of 34 | 12302 | WalkerProc, ShotStraightProc, ShotArcProc, ShotBobProc, ShotVectorProc, EnemyHurtProc, BossHurtProc, PuffProc, SmallPuffProc, EnemyDieProc, BossDieProc, FlyerDieProc, FloorGunnerProc, OpenerAimProc, PatrolShooterProc, WanderShooterProc, FlyerProc, HomingMissileProc, JumpBossProc (differs), ThrowerProc, FastWalkerProc, OpenerDiagProc, MagnetProc, FlyInShooterProc, StretcherProc, DrifterProc, PatrolBossProc, VehicleProc, MirrorXYProc, MirrorXProc, MirrorYProc, WinMain, InitApplication, InitInstance (differs) |
| H_wndproc.c | 1 of 1 | 48 | DlgAbout |
| I_player.c | 36 of 50 | 4770 | Sys_GetMachineInfo (differs), Timer_Set, Util_AskYesNo, Util_Wait, Util_InfoBox, Util_DebugText, Util_ErrorBox, Util_DebugInt, Util_DebugLong, Util_FileExists, Util_ReplaceExt, Rand_Range, Rand_Chance, PlatformProc (differs), PlatformStopProc (differs), PlatformRideProc (differs), PowerUpProc, PowerUpTouchProc, EnergyBarProc (differs), TeleporterProc, TeleporterTouchProc, EnergyItemProc, EnergyItemTouchProc, SpringboardProc (differs), SaveDiskProc, SaveDiskTouchProc, FlipTileProc, TileFlickerProc, DemoDecorProc, GameEndProc (differs), PlayerInit (differs), PlayerProc (differs), PlayerShotProc, PlayerHurtProc, PlayerDieProc (differs), DemoPlayerProc (differs), HomingShotProc (differs), PlayerFire (differs), PlayerShotHitProc, Sound_Init (differs), Sound_Done, Sound_FreeFiles, Sound_PlayFile, Sound_PlayFileSnd, Sound_Play, Sound_PlayAlways, Sound_Pump, Sound_Activate, Sound_Stop, Sound_SetWaveMix |
