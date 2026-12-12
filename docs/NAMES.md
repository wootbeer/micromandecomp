Names
=====

The C was first written with names taken from the original's addresses: struct fields
after their offset (`spr->f1e`), globals after their place in the data segment (`g_2a6`), functions
after their address (`sub_1_0346`). The reports in `docs/fields/` and the disassembly listing
still use those, so here is the map from the old names to the new. Names kept as they were are ones
whose meaning is unknown, or which change meaning from one kind of sprite to another.


Functions
---------

| Address | Old | New | What it does |
|---|---|---|---|
| 1:0346 | `sub_1_0346` | `WAP_ShowPage` | copies page 1 or 2 to the window (through the pending wipe, once, if one is set) |
| 1:03F0 | `sub_1_03f0` | `WAP_CopyPage` | copies page from to page to (pixels and colour table); to 0 shows from |
| 1:0602 | `sub_1_0602` | `WAP_ShowFrame` | puts the frame on screen: full redraw (show page 1, restore from page 2) or only the changed pat and sprite rects |
| 1:0A48 | `sub_1_0a48` | `WAP_WipePage` | shows page 1 or 2 with wipe effect 1..6 (99 random, 0 straight) |
| 1:11A6 | `sub_1_11a6` | `WAP_SetWipe` | sets the wipe effect used by the next WAP_ShowPage |
| 1:1226 | `sub_1_1226` | `WAP_AddPat` | appends a pat (image frame at x,y) to the pat list; NULL when full (0x400) |
| 1:12B4 | `sub_1_12b4` | `WAP_DrawPats` | draws every pat on page 1 (flag 1: WAP_DrawPatNoClip, else WAP_DrawPat); returns count |
| 1:1336 | `sub_1_1336` | `WAP_DrawPatNoClip` | draws an unclipped pat (not drawn unless wholly inside the view) on page 1 and unless f0a&1 on page 2; records rect |
| 1:179A | `sub_1_179a` | `WAP_DrawPat` | draws a pat clipped to its clip rect with H/V flip onto page 1 (and page 2 unless f0a&1); records rect |
| 1:3C74 | `sub_1_3c74` | `WAP_ShowPats` | SetDIBitsToDevice of every drawn pat's rect from page 1 to the window; empties the pat list |
| 1:4CD8 | `sub_1_4cd8` | `WAP_DrawSprite` | draws a sprite's RLE8 frame on page 1 clipped to its clip rect, with flips and blinking; records the drawn rect |
| 1:92F2 | `sub_1_92f2` | `WAP_MoveInRoom` | moves a sprite towards (x,y) by its movement state f70: walls, floors, ceilings, ladders, platforms; writes f04/f06 |
| 1:9886 | `sub_1_9886` | `WAP_LadderAt` | is there a ladder tile at view pixel (x,y); *outx its centre line |
| 1:9990 | `sub_1_9990` | `WAP_OnFloor` | does the sprite at (x,y) stand on a platform, a solid tile or a ladder top; *outy the standing y |
| 1:9D7E | `sub_1_9d7e` | `WAP_GetTile` | current room's map entry at tile (tx,ty), clamped |
| 1:9DEA | `sub_1_9dea` | `WAP_SetTile` | changes the current room's map entry at (tx,ty) and adds a pat drawing it |
| 1:9EDE | `sub_1_9ede` | `WAP_DrawUnderTile` | adds a pat for tile (tx,ty) of the linked (under) room |
| 1:9FC6 | `sub_1_9fc6` | `WAP_TileRect` | tile-relative rectangle moved to the tile holding (x,y), in view pixels |
| 1:A056 | `sub_1_a056` | `WAP_HitWallRight` | is the sprite's right side in a wall when moving right; 0 and *outx against it |
| 1:A1DC | `sub_1_a1dc` | `WAP_HitWallLeft` | is the sprite's left side in a wall when moving left; 0 and *outx against it |
| 1:A35E | `sub_1_a35e` | `WAP_HitCeiling` | does the sprite's head hit a ceiling; 0 and *outy under it |
| 1:A580 | `sub_1_a580` | `WAP_ClimbUp` | climbing up a ladder: stays on it, stands on top (f70 2) or falls off (f70 5) |
| 1:A8B0 | `sub_1_a8b0` | `WAP_ClimbDown` | climbing down a ladder: stays on it, stands on a solid top (f70 2) or falls (f70 5) |
| 1:AB3E | `sub_1_ab3e` | `WAP_OnPlatform` | does the sprite stand on a platform sprite (class 0/2, f1c bit 6); links rider and platform |
| 1:ADBC | `sub_1_adbc` | `WAP_LoadPal` | loads the palette from the first 0x400 bytes of a file (MICRO1.IMG), selects and realizes it |
| 1:AEB0 | `sub_1_aeb0` | `WAP_RealizePal` | selects and realizes the current palette again |
| 1:AF24 | `sub_1_af24` | `WAP_RestorePal` | selects the original palette back and deletes the game's |
| 1:AF8E | `sub_1_af8e` | `WAP_Remap16` | remap table for 16-colour displays (nearest standard VGA colour) |
| 1:B1D4 | `sub_1_b1d4` | `WAP_IdentityPal` | identity palette for 256-colour displays (static colours kept); remap to nearest index |
| 1:B3CC | `sub_1_b3cc` | `WAP_RemapImages` | runs every RLE8 image frame through the remap table |
| 1:B52E | `sub_1_b52e` | `WAP_RemapPage` | runs page 1 or 2 through the remap table (RLE8 or raw bytes) |
| 1:B6A4 | `sub_1_b6a4` | `WAP_RemapPages` | runs both pages through the remap table |
| 1:B91E | `sub_1_b91e` | `Save_CreateFile` | sets all 10 save slots to "(empty)" and writes the saved-games file |
| 1:B980 | `sub_1_b980` | `Save_ReadFile` | reads the saved-games file into g_1990; 0 if missing or short |
| 1:B9D2 | `sub_1_b9d2` | `Save_WriteFile` | writes g_1990 to the saved-games file |
| 1:BA16 | `sub_1_ba16` | `Save_AskSaveSlot` | runs the SAVEGAME dialog; returns the slot 1..10 or 0 |
| 1:BA58 | `sub_1_ba58` | `Save_AskRestoreSlot` | runs the RESTOREGAME dialog; returns the slot 1..10, 0 for none or an empty slot |
| 1:BAC0 | `sub_1_bac0` | `DlgSaveGame` | dialog procedure of SAVEGAME: slot name edits 0x44C.., slot buttons 0x4B0..; keeps the typed name |
| 1:BBA0 | `sub_1_bba0` | `DlgRestoreGame` | dialog procedure of RESTOREGAME: as DlgSaveGame, nothing read back |
| 1:BC38 | `sub_1_bc38` | `Save_StoreSlot` | stores the game (room, jump, power-up and time, player sprite) in save slot 1..10 in memory |
| 1:BC9E | `sub_1_bc9e` | `Save_LoadSlot` | restores the game from save slot 1..10 (player re-init, room entered afresh); 0 for an empty slot |
| 1:BD72 | `sub_1_bd72` | `Music_Init` | stores instance and window; music off when there is no MIDI device |
| 1:BDA0 | `sub_1_bda0` | `Music_Done` | MCI "close all" (on WM_DESTROY); same code as Music_Stop |
| 1:BDBE | `sub_1_bdbe` | `Music_Play` | opens a MIDI file as CurMusic and plays it from the start with notify |
| 1:BE46 | `sub_1_be46` | `Music_Stop` | MCI "close all"; same code as Music_Done, the one the game uses to stop music |
| 1:BE64 | `sub_1_be64` | `Music_Replay` | plays CurMusic again from the start (MM_MCINOTIFY), reopening it if that fails |
| 1:BEE0 | `sub_1_bee0` | `Music_Pause` | nested pause (count g_42); the first one stops the music |
| 1:BF0A | `sub_1_bf0a` | `Music_Resume` | ends a pause; the last one plays the music on |
| 2:0000 | `sub_2_0000` | `WalkerProc` | enemy walking between f22 and f24 (frames 1-8), two hit boxes |
| 2:0122 | `sub_2_0122` | `ShotStraightProc` | enemy shot flying straight in one of eight directions (f56) |
| 2:0230 | `sub_2_0230` | `ShotArcProc` | enemy shot thrown up in an arc, over the top, then falling |
| 2:0336 | `sub_2_0336` | `ShotBobProc` | enemy shot flying level, bobbing up and down (table 017E) |
| 2:03DC | `sub_2_03dc` | `ShotVectorProc` | enemy shot moving by (f58,f5a) each frame |
| 2:043E | `sub_2_043e` | `EnemyHurtProc` | default touched procedure (faa) of enemies: puff and pause, then back to fa6 |
| 2:04BC | `sub_2_04bc` | `BossHurtProc` | touched procedure of the bosses: puff, then back to fa6 at once |
| 2:0540 | `sub_2_0540` | `PuffProc` | puff (image 0x1A) with sound 0x16, frames from table 01B4 |
| 2:05AA | `sub_2_05aa` | `SmallPuffProc` | short puff without sound (four frames) |
| 2:0608 | `sub_2_0608` | `EnemyDieProc` | default shot procedure (fb2) of enemies: puffs for 50 frames, then falls off the screen |
| 2:0740 | `sub_2_0740` | `BossDieProc` | shot procedure of the bosses: puffs 55 frames, falls, then changes the tiles of column 15 and puffs at the right |
| 2:0990 | `sub_2_0990` | `FlyerDieProc` | shot procedure of FlyerProc: two puffs, falls off, then comes back from the left at the height it was hit |
| 2:0B0C | `sub_2_0b0c` | `FloorGunnerProc` | rises out of the floor, fires 2-4 straight shots at the player, sinks back |
| 2:0D26 | `sub_2_0d26` | `OpenerAimProc` | opens (frames 1-5), fires up to three vector shots at the player's height, closes |
| 2:10D8 | `sub_2_10d8` | `PatrolShooterProc` | walks f26..f28; when level with the player faces them, closes in, fires bobbing shots |
| 2:1352 | `sub_2_1352` | `WanderShooterProc` | like PatrolShooterProc at speed 2, wandering near the player at random |
| 2:15D4 | `sub_2_15d4` | `FlyerProc` | flies across the screen from a random side at 6 px/frame |
| 2:16D0 | `sub_2_16d0` | `HomingMissileProc` | enemy homing missile (image 0x21): steers to f9a for f36 frames, then straight |
| 2:1954 | `sub_2_1954` | `JumpBossProc` | boss jumping between heights f22/f24, walking f26..f28, firing homing missiles |
| 2:1C50 | `sub_2_1c50` | `ThrowerProc` | stands, steps or ducks, throws arcing shots |
| 2:1E2C | `sub_2_1e2c` | `FastWalkerProc` | enemy walking between f22 and f24 at 3 px/frame (frames 1-4) |
| 2:1F0E | `sub_2_1f0e` | `OpenerDiagProc` | hidden for a while, opens (frames 1-8), fires four diagonal straight shots, closes |
| 2:2126 | `sub_2_2126` | `MagnetProc` | drags the player towards it along x while level with it; rests when its time runs out |
| 2:2240 | `sub_2_2240` | `FlyInShooterProc` | flies in along f56 to f22, waits, fires two homing missiles, waits, flies off along f5c |
| 2:24E2 | `sub_2_24e2` | `StretcherProc` | ceiling (or floor) thing that stretches out, fires two diagonal shots, draws back |
| 2:276E | `sub_2_276e` | `DrifterProc` | drifts to a random point, opens, fires one vector shot at the player, closes |
| 2:2B2E | `sub_2_2b2e` | `PatrolBossProc` | boss patrolling f26..f28 at speed 1-2, firing two homing missiles every 50-80 frames |
| 2:2D7A | `sub_2_2d7a` | `VehicleProc` | vehicle crossing the screen, image cycling 0x17/0x18/0x19, may fire a homing missile; counts passes in g_2de |
| 2:2FB0 | `sub_2_2fb0` | `MirrorXYProc` | copy of the player reflected through the screen centre (flipped both ways) |
| 2:3052 | `sub_2_3052` | `MirrorXProc` | copy of the player reflected left to right |
| 2:30F0 | `sub_2_30f0` | `MirrorYProc` | copy of the player reflected top to bottom |
| 2:32AC | `sub_2_32ac` | `InitApplication` | registers the main window class (never called; WinMain does it inline) |
| 2:330A | `sub_2_330a` | `InitInstance` | reads the INI settings, creates and shows the main window, sets the menu checks |
| 2:5644 | `sub_2_5644` | `Sys_GetMachineInfo` | reads Windows mode, display depth/colours/palette caps, screen size, Windows version, paths |
| 2:5796 | `sub_2_5796` | `Timer_Set` | runs the game clock every ms milliseconds (GTIMER DLL, or SetTimer 55 ms) |
| 2:5828 | `sub_2_5828` | `Util_AskYesNo` | yes/no MessageBox; 1 for yes (not called) |
| 2:584E | `sub_2_584e` | `Util_Wait` | busy-waits so many seconds on GetTickCount (not called) |
| 2:587E | `sub_2_587e` | `Util_InfoBox` | MessageBox with an information icon (not called) |
| 2:5894 | `sub_2_5894` | `Util_DebugText` | DrawText at (10,10)-(50,30) on the WAP DC (not called) |
| 2:58E0 | `sub_2_58e0` | `Util_ErrorBox` | MessageBox with a stop icon (not called) |
| 2:58F8 | `sub_2_58f8` | `Util_DebugInt` | MessageBox "%s   %i" (not called) |
| 2:5926 | `sub_2_5926` | `Util_DebugLong` | MessageBox "%s   %lu" (not called) |
| 2:5956 | `sub_2_5956` | `Util_FileExists` | does the file open (not called) |
| 2:597E | `sub_2_597e` | `Util_ReplaceExt` | replaces a file name's extension (not called; buggy loop end) |
| 2:59FC | `sub_2_59fc` | `Rand_Range` | random number from lo to hi |
| 2:5A18 | `sub_2_5a18` | `Rand_Chance` | true percent times in a hundred |
| 2:5A34 | `sub_2_5a34` | `PlatformProc` | moving platform that always moves, carrying its rider |
| 2:5BAA | `sub_2_5baa` | `PlatformStopProc` | moving platform that stops while something stands on it |
| 2:5CE0 | `sub_2_5ce0` | `PlatformRideProc` | moving platform that moves only while something stands on it |
| 2:5E6A | `sub_2_5e6a` | `PowerUpProc` | power-up item spinning through frames 1-4 |
| 2:5EAC | `sub_2_5eac` | `PowerUpTouchProc` | touched procedure of a power-up: gives power-up f26 (1-5) for a time, removes the item |
| 2:5F54 | `sub_2_5f54` | `EnergyBarProc` | energy bar; its frame follows the player's energy a step at a time |
| 2:5FEE | `sub_2_5fee` | `TeleporterProc` | teleporter flickering at random |
| 2:6066 | `sub_2_6066` | `TeleporterTouchProc` | touched procedure of a teleporter: shrinks the player, moves it to (f26,f28), grows it; x 999 ends the game |
| 2:62E4 | `sub_2_62e4` | `EnergyItemProc` | energy pick-up (image 0x37 small, 0x38 big) |
| 2:633C | `sub_2_633c` | `EnergyItemTouchProc` | touched procedure of an energy pick-up: energy +3 or +7 (max 10), sound 13 |
| 2:6394 | `sub_2_6394` | `SpringboardProc` | springboard pressed down by its rider, then throws it up |
| 2:65B4 | `sub_2_65b4` | `SaveDiskProc` | save-game disk item: sets its hit box |
| 2:6602 | `sub_2_6602` | `SaveDiskTouchProc` | touched procedure of the save disk: saves the game (WM_COMMAND 1311) with the player moved by (f26,f28) |
| 2:6666 | `sub_2_6666` | `FlipTileProc` | block that comes and goes: sets the room tile under it to f26, then back to f28 |
| 2:67CC | `sub_2_67cc` | `TileFlickerProc` | invisible; now and then sets a random tile of kind 1-3 to a random 1-4 (flickering screens) |
| 2:6866 | `sub_2_6866` | `DemoDecorProc` | animation (image 0x2C at 256,55, table 0AA8) at a random pace, added in the title demo |
| 2:690C | `sub_2_690c` | `GameEndProc` | end of the game: Monolith and closing animation with MICRO1.M03; key or timeout resets the game |
| 2:6AB8 | `sub_2_6ab8` | `PlayerInit` | sets the player sprite up (procedures, boxes, jump tables); not a per-frame procedure |
| 2:6BC4 | `sub_2_6bc4` | `PlayerProc` | the player: keys, movement states, room edges, firing, power-up time, death by falling |
| 2:742E | `sub_2_742e` | `PlayerShotProc` | the player's straight shot (image 0x15, or 0x29 big) |
| 2:74BA | `sub_2_74ba` | `PlayerHurtProc` | touched procedure of the player: flashes (table 0CC8, sound 20), then 50 frames invulnerable |
| 2:7572 | `sub_2_7572` | `PlayerDieProc` | shot procedure of the player: explodes, falls off the screen, WM_COMMAND 839 and GameEndProc |
| 2:7722 | `sub_2_7722` | `DemoPlayerProc` | the title-screen demo player: presses random keys, then runs PlayerProc |
| 2:78F8 | `sub_2_78f8` | `HomingShotProc` | power-up 4's homing shot (image 0x23): steers at a random target, bursts at it or when time runs out |
| 2:7BF0 | `sub_2_7bf0` | `PlayerFire` | the player fires by the power-up in use (big, three-way, homing or single shot); 0 if no sprite free |
| 2:8056 | `sub_2_8056` | `PlayerShotHitProc` | shot procedure of the player's shots: drops away in an arc (table 0D1C), sound 21 |
| 2:80DE | `sub_2_80de` | `Sound_Init` | writes a default WAVEMIX.INI if missing, opens the WaveMix session and channels (else sndPlaySound) |
| 2:82F0 | `sub_2_82f0` | `Sound_Done` | stops and frees all sound |
| 2:8426 | `sub_2_8426` | `Sound_FreeFiles` | frees the WAV files opened by Sound_PlayFile |
| 2:8476 | `sub_2_8476` | `Sound_PlayFile` | plays a WAV file through WaveMix (WMIX_FILE) or sndPlaySound |
| 2:850C | `sub_2_850c` | `Sound_PlayFileSnd` | sndPlaySound(path, SND_ASYNC) if sound is on |
| 2:852A | `sub_2_852a` | `Sound_Play` | plays sound effect n (1-23) from resource GameNNWav, through WaveMix or sndPlaySound |
| 2:8658 | `sub_2_8658` | `Sound_PlayAlways` | plays sound effect n through sndPlaySound, ignoring the sound-on setting |
| 2:8700 | `sub_2_8700` | `Sound_Pump` | WaveMixPump |
| 2:871C | `sub_2_871c` | `Sound_Activate` | WaveMixActivate on window activation/deactivation |
| 2:8740 | `sub_2_8740` | `Sound_Stop` | stops the sounds playing (flush channel 0 or sndPlaySound(NULL)) |
| 2:8772 | `sub_2_8772` | `Sound_SetWaveMix` | Sound > Mix Effects: switches between WaveMix and sndPlaySound, restarting the sound |
| 2:A220 | `sub_2_a220` | `WAP_MergeRects` | if two rects are within dx/dy on each edge, outputs their union, size and min key; TRUE |
| 2:A30C | `sub_2_a30c` | `WAP_LoadPageRLE` | reads a BMP's RLE8 bits from the file and unpacks them into page 1 or 2 |
| 2:A77A | `sub_2_a77a` | `WAP_Done` | frees images, palettes, pages, rooms, sprites and the WAP context |

Globals
-------

| Old (DS offset) | New | What it is |
|---|---|---|
| `g_3e` | `g_musicOn` | [Sound] Music: music wanted (cleared when there is no MIDI device) |
| `g_40` | `g_midiDevice` | a MIDI device exists |
| `g_42` | `g_musicPauseCount` | music pause nesting count |
| `g_44` | `g_musicInst` | MusicInit's instance argument; stored, never read |
| `g_46` | `g_musicWnd` | the window that gets MM_MCINOTIFY |
| `g_12a` | `g_bossFallSteps` | y steps down for the jumping boss 2:1954 |
| `g_154` | `g_bossJumpSteps` | y steps up for the jumping boss 2:1954 |
| `g_17e` | `g_bobShotSteps` | y steps of the level bobbing shot 2:0336 |
| `g_1a2` | `g_arcShotSteps` | y steps over the top of the arc shot 2:0230 |
| `g_1b4` | `g_puffFrames` | frames of the puff (2:0540, 2:05aa) |
| `g_1f0` | `g_shotFallSteps` | y steps of an enemy falling off the screen when shot |
| `g_22c` | `g_stretchDelays` | frame delays of the stretcher 2:24e2 |
| `g_256` | `g_stretchSteps` | y steps of the stretcher 2:24e2 |
| `g_280` | `g_quitting` | quitting (WM_CLOSE, WM_DESTROY, Exit) |
| `g_282` | `g_busy` | inside a tick or a paint; the timer does nothing while set |
| `g_284` | `g_paused` | paused |
| `g_286` | `g_menuOpen` | a menu is open (WM_MENUSELECT) |
| `g_288` | `g_suspended` | a dialog is open or the window is minimised: ticks do nothing |
| `g_28a` | `g_skipFrames` | [Speed] SkipFrames |
| `g_28c` | `g_skipFrameToggle` | flips every tick when skipping frames |
| `g_28e` | `g_fancyWipes` | [Display] FancyWipes |
| `g_290` | `g_cheatMode` | cheat mode (keys 1 to 6); nothing sets it |
| `g_292` | `g_remapPal` | [Display] RemapPal |
| `g_294` | `g_energyBar` | [Display] EnergyBar |
| `g_296` | `g_longJump` | long jump in progress (thrown by a spring board) |
| `g_298` | `g_soundDevice` | a sound device exists |
| `g_29a` | `g_titleMusicCount` | title music plays when 2 (every third title); set to 2 on death and restart |
| `g_29e` | `g_inactive` | the window is inactive (WM_ACTIVATE) |
| `g_2a0` | `g_dllTimerOn` | the MICRO1.DLL timer is running |
| `g_2a2` | `g_winTimerOn` | the SetTimer timer is running |
| `g_2a6` | `g_timerMs` | [Speed] Timer: ms per tick |
| `g_2a8` | `g_dllTimerOk` | MICRO1.DLL timer usable (else Set Speed is greyed) |
| `g_2ae` | `g_aboutEggCount` | About Music / About Programmer count; past 6 shows the Monolith egg |
| `g_2b0` | `g_longJumpCount` | frames of the long jump (ends past 0x14) |
| `g_2b2` | `g_2b2` | set from g_2b4 by IDM_DBG_FASTEST, never read |
| `g_2b4` | `g_2b4` | initial 250; only copied into g_2b2 |
| `g_2b6` | `g_numRuns` | [Use] NumRuns |
| `g_2b8` | `g_newNumRuns` | [Use] NewNumRuns |
| `g_2c2` | `g_keyLeft` | Left key state |
| `g_2c4` | `g_keyRight` | Right key state |
| `g_2c6` | `g_keyUp` | Up key state |
| `g_2c8` | `g_keyDown` | Down key state |
| `g_2ca` | `g_keyJump` | jump key (Space), 0 while latched |
| `g_2cc` | `g_keyFire` | fire key (Insert), 0 while latched |
| `g_2ce` | `g_keyFire2` | fire key (Z), 0 while latched |
| `g_2d0` | `g_jumpLatch` | jump key latch (set by the player, cleared when Space is up) |
| `g_2d2` | `g_fireLatch` | fire key (Insert) latch |
| `g_2d4` | `g_fireLatch2` | fire key (Z) latch |
| `g_2d6` | `g_stillFrames` | frames the player has stood still (past 10000 he dies) |
| `g_2d8` | `g_debugDelay` | debug frame delay (menu 802 to 805), 0 to 500 |
| `g_2da` | `g_2da` | set to 1 by IDM_DBG_FASTEST, never read |
| `g_2dc` | `g_vehicleImage` | next vehicle image (0x17 to 0x19) |
| `g_2de` | `g_vehiclePasses` | vehicle passes; the demo ends at 1 or more |
| `g_2e0` | `g_inGame` | a game is being played |
| `g_2e2` | `g_musicPokesEnding` | the music ending pokes the ending sprite g_2b92 |
| `g_2e4` | `g_demoRunning` | the demo is running |
| `g_2e6` | `g_titleShowing` | the title pages are showing |
| `g_2e8` | `g_noGame` | no game (title or demo): game commands do nothing |
| `g_2ea` | `g_powerUp` | power-up in use (0 to 5) |
| `g_2ec` | `g_powerUpFrames` | power-up frames left |
| `g_300` | `g_rasterCaps` | GetDeviceCaps RASTERCAPS |
| `g_302` | `g_paletteDevice` | palette device (RASTERCAPS & RC_PALETTE) |
| `g_304` | `g_aboutProgCount` | About Programmer count |
| `g_306` | `g_aboutMusicCount` | About Music count |
| `g_a0e` | `g_springFrames` | spring-board frames after it throws (2:6394) |
| `g_a2e` | `g_blockOnFrames` | frames 1 to 7 of the come-and-go block before the tile becomes f26 (2:6666) |
| `g_a50` | `g_blockOffFrames` | frames 7 to 1 of the come-and-go block before the tile becomes f28 (2:6666) |
| `g_a72` | `g_monolithFrames` | the Monolith frames (2:690C) |
| `g_aa8` | `g_decorFrames` | frames of the animated decoration 2:6866 |
| `g_ac0` | `g_endingAnim` | the closing MicroMan animation (2:690C; 99 is a pause) |
| `g_c24` | `g_walkSpeed` | walking speed (x step) |
| `g_c26` | `g_climbSpeed` | climbing speed (y step) |
| `g_c2c` | `g_playerJumpSteps` | player's jump-up y steps (sprite f78) |
| `g_c38` | `g_playerFallSteps` | player's fall y steps (sprite f84) |
| `g_c48` | `g_walkFrames` | player's walking frames |
| `g_c88` | `g_climbUpFrames` | player's frames climbing up a ladder |
| `g_ca8` | `g_climbDownFrames` | player's frames climbing down a ladder |
| `g_cc8` | `g_hurtFrames` | player's flashing frames when hit (2:74BA) |
| `g_ce0` | `g_deathFallSteps` | y steps of the dead player falling off the screen (2:7572) |
| `g_d1c` | `g_shotDropSteps` | x steps of a shot that hit dropping away (2:8056) |
| `g_d4c` | `g_soundOn` | [Sound] SoundOn |
| `g_d4e` | `g_useWaveMix` | [Sound] UseWaveMix |
| `g_d50` | `g_waveMixOn` | WaveMix in use |
| `g_d52` | `g_waveDevice` | a wave output device exists |
| `g_d54` | `g_waveMixActive` | WaveMix activated (WaveMixActivate state) |
| `g_d56` | `g_waveMix` | the WaveMix session |
| `g_d58` | `g_extraWaveCount` | count of g_2ba8 |
| `g_d5a` | `g_soundInst` | instance given to the sound init (WAVE resources) |
| `g_d5c` | `g_soundWnd` | window given to the sound init |
| `g_12d0` | `g_mixPlayParams` | WaveMix play parameters |
| `g_12e2` | `g_effectWaves` | WaveMix waves of effects 1 to 23 |
| `g_1346` | `g_winDirPath` | folder of the Windows folder; written by splitpath, never read |
| `g_13c6` | `g_mainWnd` | the main window |
| `g_13c8` | `g_titleCountdown` | title countdown in ticks |
| `g_13cc` | `g_iniBuf` | sprintf buffer for the INI writes |
| `g_15cc` | `g_winDrive` | drive of the Windows folder; written by splitpath, never read |
| `g_15d2` | `g_15d2` | only cleared at startup |
| `g_15d4` | `g_15d4` | only cleared at startup |
| `g_165a` | `g_wndDC` | the window DC |
| `g_16dc` | `g_timerId` | SetTimer id |
| `g_16e0` | `g_winDir` | Windows folder |
| `g_1760` | `g_modulePath` | module path |
| `g_17e4` | `g_exeExt` | extension of g_1760; written by splitpath, never read |
| `g_17ea` | `g_exeDir` | folder of g_1760; written by splitpath, never read |
| `g_186a` | `g_titleStage` | title stage (-1 restart, 1 to 3 pages, past 3 the demo) |
| `g_186c` | `g_viewRect` | the view in the window |
| `g_1878` | `g_waveData` | locked WAVE resources (non-WaveMix sounds) |
| `g_18de` | `g_planes` | GetDeviceCaps PLANES |
| `g_18e0` | `g_realMode` | real mode; set, never read |
| `g_18e2` | `g_screenHeight` | screen height; set, never read |
| `g_18ec` | `g_exeName` | name of g_1760; written by splitpath, never read |
| `g_18fb` | `g_exeDrive` | drive of g_1760; written by splitpath, never read |
| `g_1900` | `g_iniPath` | the INI file path |
| `g_1988` | `g_1988` | only cleared at startup |
| `g_198e` | `g_accel` | the accelerators (MainAcc) |
| `g_1990` | `g_gsfImage` | the MICRO1.GSF image (saved games) |
| `g_28a6` | `g_waveMixIniPath` | path of WAVEMIX.INI |
| `g_29a6` | `g_invulnFrames` | frames left of invulnerability (-1 none); set by power-up 5 and after a hit |
| `g_29a8` | `g_demoCountdown` | demo countdown (624 at start, 10 when the music ends); only decremented |
| `g_29b0` | `g_numColours` | display colours (1 << max(planes, bitspixel)) |
| `g_29b2` | `g_wap` | the WAP context |
| `g_29b6` | `g_player` | the player sprite |
| `g_29ba` | `g_jumpLength` | jump length (7, 0x1C with power-up 2, 0x26 by cheat 2) |
| `g_29bc` | `g_saveSlot` | slot picked in the save/restore dialogs (1 to 10, 0 none) |
| `g_29be` | `g_29be` | only cleared at startup |
| `g_29c0` | `g_musicFile` | the current music file |
| `g_2ac0` | `g_win310` | Windows 3.10 or later; set, never read |
| `g_2ac6` | `g_waveRes` | WAVE resource handles (non-WaveMix sounds) |
| `g_2b7a` | `g_screenWidth` | screen width; set, never read |
| `g_2b7c` | `g_instance` | the instance |
| `g_2b7e` | `g_2b7e` | only cleared at startup |
| `g_2b8c` | `g_titlePage` | title page showing, 1 or 2 |
| `g_2b90` | `g_charWidth` | average character width; set, never read |
| `g_2b92` | `g_endingSprite` | the ending sprite (2:690C) |
| `g_2b96` | `g_moveY` | scratch y for moving the player |
| `g_2b98` | `g_moveX` | scratch x for moving the player |
| `g_2b9a` | `g_textHeight` | system font height + descent (sizes the window) |
| `g_2b9c` | `g_bitsPixel` | GetDeviceCaps BITSPIXEL |
| `g_2ba8` | `g_extraWaves` | WAV files opened by 2:8476 |

`WAP` fields
------------

| Old (offset) | New | What it is |
|---|---|---|
| `f0000` | `image_count` | images loaded (WAP_ReadImage ++; never read) |
| `f0002` | `f0002` | WAP_InitImages' argument, stored, never read |
| `f0004` | `f0004` | unused bytes |
| `images` | `images` | already named |
| `f1d04` | `f1d04` | unused |
| `f1d06` | `f1d06` | an HPALETTE deleted by WAP_Done, never created |
| `f1d08` | `f1d08` | unused bytes (in the original 1D0E/1D10 would be a LOGPALETTE header before f1d12) |
| `f1d12` | `identity_pal` | the identity palette's entries, copied by 1:B1D4; never read |
| `f2112` | `f2112` | unused bytes |
| `f2616` | `view` | the view's rectangle in the window (inclusive) |
| `f261e` | `width` | view (and page) width; multiple of 4, at most 0x500 |
| `f2620` | `height` | view (and page) height, at most 0x500 |
| `f2622` | `f2622` | WAP_InitPages' last argument, stored, never read |
| `f2624` | `full_redraw` | 1: next 1:0602 shows the whole page 1 (set after a room is drawn) |
| `f2626` | `wipe` | wipe effect for the next page show (1:11A6 sets, 1:0346 uses once) |
| `f262a` | `f262a` | an HPALETTE zeroed by InitPages, deleted by WAP_Done, never created |
| `f262c` | `f262c` | zeroed by InitPages, never read |
| `f2632` | `f2632` | LOGPALETTE whose header InitPages sets; never used |
| `f2f3a` | `page1_mem` | HGLOBAL of page 1 |
| `f2f3c` | `page2_mem` | HGLOBAL of page 2 |
| `f2f3e` | `hdc` | the window DC everything is drawn on |
| `f2f40` | `page1` | page 1: the frame being drawn (bottom-up 8-bit DIB) |
| `f2f44` | `page2` | page 2: the background page 1 is restored from |
| `f2f48` | `page1_info` | page 1's BITMAPINFO (DIB_PAL_COLORS; biCompression BI_RLE8 if loaded RLE) |
| `f3374` | `page2_info` | page 2's BITMAPINFO |
| `f37a0` | `f37a0` | zeroed by WAP_Init only |
| `f37a2` | `f37a2` | zeroed by WAP_Init only |
| `f37a4` | `f37a4` | zeroed by WAP_Init only |
| `f37a8` | `page_size` | a page's size in bytes (width * height) |
| `f37ac` | `stride` | bytes per page row (= width) |
| `f37ae` | `row_offset` | each row's offset in a page, row y (from the top) at (height-1-y)*width |
| `f4bae` | `pat_count` | pats in use this frame |
| `f4bb0` | `f4bb0` | WAP_InitPats' argument, stored, never read |
| `f4bb2` | `pats` | the pat list (0x400 WAPPATs) |
| `f4bb6` | `pats_mem` | HGLOBAL of pats (never freed) |
| `f4bb8` | `room_count` | rooms loaded from MICRO1.RMP |
| `f4bba` | `room` | current room, 1-based (0 or 0xFFFF: none) |
| `f4bbc` | `tile_height` | tile height in pixels (20) |
| `f4bbe` | `tile_width` | tile width in pixels (32) |
| `f4bc0` | `map_left` | x of the map's left edge in the view (0) |
| `f4bc2` | `map_top` | y of the map's top edge in the view (0) |
| `f4bc4` | `map_rows` | map height in tiles (16) |
| `f4bc6` | `map_cols` | map width in tiles (16), the map's row stride |
| `f4bc8` | `f4bc8` | WAP_InitRooms' argument, stored, never read |
| `f4bca` | `object_proc` | each object type's sprite procedure, [type - 1] (WAP_SetObjectProc) |
| `f4fca` | `tiles` | the 256 tile records; map value v -> tiles[v - 1] |
| `rooms` | `rooms` | already named |
| `f85ca` | `f85ca` | WAP_InitSprites' last argument, stored, never read |
| `f85cc` | `class2_size` | sprite slots of class 2 (first in the block); E_rooms.c calls it class 0 |
| `f85ce` | `class1_size` | sprite slots of class 1 (the player) |
| `f85d0` | `class3_size` | sprite slots of class 3 |
| `f85d2` | `class4_size` | sprite slots of class 4 (player shots) |
| `f85d4` | `class5_size` | sprite slots of class 5 (enemy shots) |
| `f85d6` | `class6_size` | sprite slots of class 6 (puffs) |
| `f85d8` | `class7_size` | sprite slots of class 7 |
| `f85da` | `sprite_count` | sprite slots in all (at most 64) |
| `f85dc` | `class2_used` | class 2 count; only ever decreased (AddSprite never increases it: bug) |
| `f85de` | `class1_used` | class 1 count (same) |
| `f85e0` | `class3_used` | class 3 count (same) |
| `f85e2` | `class4_used` | class 4 count (same) |
| `f85e4` | `class5_used` | class 5 count (same) |
| `f85e6` | `class6_used` | class 6 count (same) |
| `f85e8` | `class7_used` | class 7 count (same) |
| `f85ea` | `sprites_live` | sprites in use in all |
| `f85ec` | `sprites` | all the sprites (sprite_count of them) |
| `f85f0` | `class2_sprites` | class 2's first sprite (= sprites) |
| `f85f4` | `class1_sprites` | class 1's first sprite |
| `f85f8` | `class3_sprites` | class 3's first sprite |
| `f85fc` | `class4_sprites` | class 4's first sprite |
| `f8600` | `class5_sprites` | class 5's first sprite |
| `f8604` | `class6_sprites` | class 6's first sprite |
| `f8608` | `class7_sprites` | class 7's first sprite |
| `f860c` | `sprite_block` | the sprite block again (GlobalLock result; WAP_InitSprites, WAP_RandomSprite) |
| `f8610` | `sprites_mem` | HGLOBAL of the sprite block |
| `f8612` | `pal_device` | 1: the screen is a palette device (RC_PALETTE); palette functions need it |
| `f8614` | `palette` | the game's current HPALETTE |
| `f8616` | `old_palette` | the game palette before the last WAP_LoadPal (kept, never deleted or used) |
| `f8618` | `orig_palette` | the palette selected before the game's first, put back by 1:AF24 |
| `f861a` | `f861a` | WAP_InitPal's argument, stored, never read |
| `f861c` | `logpal` | the game's colours (LOGPALETTE, from MICRO1.IMG's first 0x400 bytes) |
| `f8e24` | `remap` | colour remap table, game colour -> palette index |
| `f8f24` | `self_mem` | HGLOBAL of the context itself |
| `f8f26` | `hwnd` | the main window (WAP_Init's argument) |
| `f8f28` | `pal_device_init` | 1: the screen is a palette device, noted by WAP_Init; never read |
| `f8f2a` | `f8f2a` | WAP_Init's second argument, stored, never read |

`WAPIMAGE` fields
-----------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `slot` | its own slot index, 0-based (images[slot]); -1: empty (header comment "0: none" is wrong) |
| `f02` | `frame_count` | number of frames |
| `f04` | `width` | frame width in pixels |
| `f06` | `height` | frame height in pixels |
| `f08` | `f08` | IMG directory entry word +1A (always 0), stored by WAP_ReadImage, never read |
| `f0a` | `frame_offset_mem` | HGLOBAL of f10 (frame_offset) |
| `f0c` | `frame_size_mem` | HGLOBAL of f14 (frame_size) |
| `f0e` | `data_mem` | HGLOBAL of f18 (data) |
| `f10` | `frame_offset` | each frame's offset in data (uint32 per frame) |
| `f14` | `frame_size` | each frame's size in bytes (written, never read) |
| `f18` | `data` | the frames, each a bottom-up BI_RLE8 bitmap; frame n at data + frame_offset[n] |

`WAPPAT` fields
---------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `index` | its index in the pat list (WAP.f4bb2); -1: none |
| `f02` | `x` | centre x (left = x - width/2 + 1) |
| `f04` | `y` | centre y |
| `f06` | `image` | image number, 1-based (0: none) |
| `f08` | `frame` | frame number, 1-based (0: none); past the frame count picks flipped copies (1:179A) |
| `f0a` | `flags` | bit 0: drawn on page 1 only, not copied to page 2 (set for room tiles) |
| `f0c` | `draw_flags` | bit 0: draw with 1:1336 (RLE, unclipped) instead of 1:179A; 2 vflip, 4 hflip, 8 both (1:179A), as sprite f1e |
| `f0e` | `clip_left` | clip rectangle left; -1 on add: the whole view (1:179A fills in 0,0,width-1,height-1); f0e..f14 is a RECT |
| `f10` | `clip_top` | clip rectangle top |
| `f12` | `clip_right` | clip rectangle right (inclusive) |
| `f14` | `clip_bottom` | clip rectangle bottom (inclusive) |
| `f16` | `dib_y` | first scan line of the drawn rectangle counted from the page bottom (height - drawn_height - drawn_top), SetDIBitsToDevice's ySrc |
| `f18` | `drawn_left` | rectangle drawn, left; -1: nothing drawn; f18..f1e is a RECT (same layout as sprite fd4..fda) |
| `f1a` | `drawn_top` | rectangle drawn, top |
| `f1c` | `drawn_right` | rectangle drawn, right (inclusive) |
| `f1e` | `drawn_bottom` | rectangle drawn, bottom (inclusive) |
| `f20` | `drawn_width` | width of the rectangle drawn |
| `f22` | `drawn_height` | height of the rectangle drawn |
| `f24` | `drawn_offset` | page offset of the drawn rectangle's top-left pixel (row_offset[top] + left) |

`WAPTILE` fields
----------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `flags` | 2: solid (rect f02), 4: ladder (rect f0a), 0x40: solid only from above (a floor, not a wall/ceiling) |
| `f02` | `solid` | solid part, relative to the tile (left -1: the whole tile) |
| `f0a` | `ladder` | ladder part, relative to the tile (left -1: the whole tile) |
| `f12` | `f12` | unused (zero in MICRO1.RMP) |

`WAPOBJ` fields
---------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `f00` | passed as WAP_AddSprite's 3rd argument (-> sprite f02), which nothing reads |
| `f02` | `x` | <-> sprite f04: x (centre) |
| `f04` | `y` | <-> sprite f06: y (centre) |
| `f06` | `image` | <-> sprite f0c: image, 1-based |
| `f08` | `frame` | <-> sprite f0e: frame, 1-based |
| `f0a` | `width` | <-> sprite f10: width (halved to find the left) |
| `f0c` | `height` | <-> sprite f12: height |
| `f0e` | `f0e` | <-> sprite f14: unused (0 in all 180 objects of MICRO1.RMP; only copied by WAP_SpawnObject/WAP_StoreObject) |
| `f10` | `wait` | <-> sprite f16: frames before its behaviour runs again |
| `f12` | `f12` | <-> sprite f1a: unused (0 in all 180 objects of MICRO1.RMP; only copied) |
| `f14` | `sprite_flags` | <-> sprite f1c: flags (1 remove, 0x10 can't be hurt, 0x40 platform, 0x80 reflects shots ...) |
| `f16` | `draw_flags` | <-> sprite f1e: draw flags (1 uncompressed, 2 vflip, 4 hflip, 0x20 hidden ...) |
| `f18` | `f18` | <-> sprite f22: per-behaviour parameter |
| `f1a` | `f1a` | <-> sprite f24: per-behaviour parameter |
| `f1c` | `f1c` | <-> sprite f26: per-behaviour parameter (patrol left in several) |
| `f1e` | `f1e` | <-> sprite f28: per-behaviour parameter (patrol right in several) |
| `f20` | `f20` | <-> sprite f2a: per-behaviour counter/parameter |
| `f22` | `f22` | <-> sprite f2c: per-behaviour counter/parameter |
| `f24` | `f24` | <-> sprite f2e: per-behaviour (table index) |
| `f26` | `f26` | <-> sprite f30: per-behaviour |
| `f28` | `score` | <-> sprite f4a (low word; zero-extended on spawn): score |
| `f2a` | `points` | <-> sprite f4e: points given to the shooter's owner when killed |
| `f2c` | `energy` | <-> sprite f50: energy / health |
| `f2e` | `f2e` | <-> sprite f56 (direction in shots; per-behaviour); could follow the WAPSPRITE name |
| `f30` | `f30` | <-> sprite f58 (dx in some behaviours) |
| `f32` | `f32` | <-> sprite f5a (dy in some behaviours) |
| `f34` | `f34` | <-> sprite f5c (facing in some behaviours) |
| `f36` | `f36` | <-> sprite f5e (gun offset x in some behaviours) |
| `f38` | `f38` | <-> sprite f60 (gun offset y in some behaviours) |
| `f3a` | `f3a` | <-> sprite f62 (never read) |
| `f3c` | `damage` | <-> sprite f64: damage it does on touch |
| `f3e` | `box_left` | <-> sprite fc2: hit box left, relative to the image's top-left; f3e..f44 is a RECT |
| `f40` | `box_top` | <-> sprite fc4: hit box top |
| `f42` | `box_right` | <-> sprite fc6: hit box right |
| `f44` | `box_bottom` | <-> sprite fc8: hit box bottom |
| `f46` | `f46` | <- sprite f6a (written back only; touch state?) |
| `f48` | `state` | <- sprite f70: behaviour/movement state (written back only) |
| `f4a` | `proc` | <- sprite fa2: its behaviour then (a far code pointer; written back, never read) |
| `f4e` | `f4e` | never used |
| `f50` | `type` | object type 1..255: index+1 of the sprite-making procedure in WAP.f4bca |
| `f52` | `flags` | <-> sprite f20: 1 once only, 2 write back on store, \|=0x3000 when spawned, 0x4000 gone; 1+0x1000 or 2+0x4000: not spawned again |
| `f54` | `sprite_class` | sprite class 1-7 for WAP_AddSprite |
| `f56` | `f56` | unused bytes |

`WAPROOM` fields
----------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `index` | its own index 0..255; -1: no room |
| `f02` | `tile_image` | image number (1-based) holding the tiles as frames |
| `f04` | `room_up` | room above, 1-based (0 none); WAP_GetRoomUp |
| `f06` | `room_down` | room below; WAP_GetRoomDown |
| `f08` | `room_right` | room to the right; WAP_GetRoomRight |
| `f0a` | `room_left` | room to the left; WAP_GetRoomLeft |
| `f0c` | `under_room` | room whose tiles are drawn under this one (1-based, 0 none) |
| `f0e` | `object_count` | number of objects |
| `f10` | `f10` | never used |
| `f12` | `tile_map_mem` | HGLOBAL of f14 |
| `f14` | `tile_map` | map rows x columns of tile numbers (1-based frames of tile_image / WAP tiles) |
| `f18` | `objects_mem` | HGLOBAL of f1a |
| `f1a` | `objects` | the room's objects (object_count of them) |

`WAPSPRITE` fields
------------------

| Old (offset) | New | What it is |
|---|---|---|
| `f00` | `id` | index of the sprite within its class; -1: a free slot |
| `f02` | `tag` | WAP_AddSprite's 3rd argument (room object's f00 when spawned; game passes 1, player 4); never read |
| `f04` | `x` | x of the image's centre |
| `f06` | `y` | y of the image's centre |
| `f08` | `f08` | KEEP: per behaviour: x speed (2:1352, 2:1c50, 2:1e2c, 2:2b2e) or target x (2:276e) |
| `f0a` | `f0a` | KEEP: per behaviour: saved y (2:0990) or target y (2:276e) |
| `f0c` | `image` | image number, 1-based (0: none) |
| `f0e` | `frame` | frame number, 1-based (0: none) |
| `f10` | `width` | width (hit box and tile tests are relative to x - width/2 + 1) |
| `f12` | `height` | height (relative to y - height/2 + 1) |
| `f14` | `f14` | KEEP: object parameter copied to/from the room object (WAPOBJ f0e), otherwise unused |
| `f16` | `wait` | frames before the behaviour runs again (counted down by WAP_MoveSprites) |
| `f18` | `cls` | sprite class 1-7 (WAP_AddSprite's 4th argument) |
| `f1a` | `f1a` | KEEP: object parameter copied to/from the room object (WAPOBJ f12), otherwise unused |
| `f1c` | `flags` | 1 remove, 4 dying/not a target, 0x0C touch runs own hit proc, 0x10 not hurt, 0x40 platform, 0x80 bounces shots |
| `f1e` | `draw_flags` | 1 uncompressed/unclipped, 2 vflip, 4 hflip, 8 both, 0x20 hidden, 0x80 blink, 0x100 blink phase |
| `f20` | `obj_flags` | the room object's flags (WAPOBJ f52): 2 write back, 0x2000 made from an object, 0x4000 gone |
| `f22` | `f22` | KEEP: object parameter; per behaviour: left limit, start delay, rest y, speed, saved image, saved player f1c |
| `f24` | `f24` | KEEP: object parameter; per behaviour: right limit, clip bottom, other y, saved frame |
| `f26` | `f26` | KEEP: object parameter; per behaviour: patrol left, teleport x, save x, push dx, tile value |
| `f28` | `f28` | KEEP: object parameter; per behaviour: patrol right, teleport y, save y, push dy, tile value |
| `f2a` | `f2a` | KEEP: object parameter; a counter/countdown in all behaviours but 2:0b0c (rise length limit) |
| `f2c` | `f2c` | KEEP: object parameter; per behaviour: shots per burst (2:0b0c) or countdown (2:2240) |
| `f2e` | `step` | object parameter; step count / index into a movement or animation table |
| `f30` | `step2` | object parameter; index into an animation table (2:74ba only) |
| `f32` | `counter1` | counter (shots fired, or a countdown) |
| `f34` | `counter2` | counter (shots fired, or a countdown) |
| `f36` | `timer` | countdown timer (lifetime of homing shots, firing picture of the player, fire delay) |
| `f38` | `timer2` | second countdown timer (steering delay of homing shots, pauses) |
| `f3a` | `f3a` | KEEP: never used |
| `f3c` | `f3c` | KEEP: never used |
| `f3e` | `f3e` | KEEP: never used |
| `f40` | `f40` | KEEP: never used |
| `f42` | `f42` | KEEP: never used |
| `f44` | `f44` | KEEP: never used |
| `f46` | `f46` | KEEP: never used |
| `f48` | `f48` | KEEP: never used |
| `f4a` | `score` | score: a shot's owner gets the points (f4e) of what it kills; from/to the object's f28 |
| `f4e` | `points` | points scored for killing it |
| `f50` | `energy` | energy / hit points; hurt by damage (f64), killed at 0 |
| `f52` | `hit_x` | x where it was last hit or touched |
| `f54` | `hit_y` | y where it was last hit or touched |
| `f56` | `dir` | direction, keypad style (4 left, 6 right, 8 up, 2 down, 7 9 1 3) |
| `f58` | `f58` | KEEP: x velocity of shots and missiles, but tile column in 2:6666 |
| `f5a` | `f5a` | KEEP: y velocity of shots and missiles, but tile row in 2:6666 |
| `f5c` | `facing` | the way it faces (4 / 6; 2 / 8 in 2:2240) |
| `f5e` | `gun_x` | x offset of its gun from x |
| `f60` | `gun_y` | y offset of its gun from y |
| `f62` | `f62` | KEEP: object parameter copied to/from the room object (WAPOBJ f3a), otherwise unused |
| `f64` | `damage` | damage it does to what it hits or touches (0: none) |
| `f66` | `f66` | KEEP: never used |
| `f68` | `anim_step` | index into the player's walking/climbing frame tables |
| `f6a` | `hit_state` | 1 normal, 2 touched/hurt, 3 dying (set 1 by WAP_AddSprite) |
| `f6c` | `prev_state` | player: the state whose picture is shown (0 forces a new picture) |
| `f6e` | `f6e` | KEEP: never used |
| `f70` | `state` | state: 1 new; engine movement 2 stand, 3 walk, 4 jump, 5 fall, 6 ladder, 7 duck; else per behaviour |
| `f72` | `f72` | KEEP: only ever set to 0 |
| `f74` | `move_flags` | movement flags: 1 catch ladder (up held), 8 ladder below, 0x10 may duck, 0x40 on a platform, 0x80 firing picture |
| `f76` | `jump_step` | index into jump_table |
| `f78` | `jump_table` | rise per frame while jumping, ends with 0xDCBA (NULL: jump_rise) |
| `f7c` | `jump_rise` | rise per frame when jump_table is NULL |
| `f7e` | `jump_count` | frames jumped so far |
| `f80` | `jump_len` | jump length in frames when jump_table is NULL |
| `f82` | `fall_step` | index into fall_table (stays on the last entry) |
| `f84` | `fall_table` | fall per frame, ends with 0xDCBA (NULL: fall_accel) |
| `f88` | `fall_accel` | fall = min(fall_accel * fall_count, fall_max) when fall_table is NULL |
| `f8a` | `fall_count` | frames fallen so far (player dies past 500) |
| `f8c` | `fall_max` | maximum fall per frame |
| `f8e` | `touched_by` | the class-1 sprite (player) that touched it; written, never read |
| `f92` | `f92` | KEEP: platform: the sprite riding it; shot: its owner who scores (never set by the game) |
| `f96` | `platform` | the platform sprite it last stood on (not cleared when it leaves) |
| `f9a` | `target` | target sprite of a homing missile |
| `f9e` | `obj` | the room object it was made from |
| `fa2` | `proc` | the behaviour now (NULL: frozen) |
| `fa6` | `proc_default` | the default behaviour (given to WAP_AddSprite) |
| `faa` | `proc_hit` | behaviour when touched or hurt |
| `fae` | `fae` | KEEP: never used |
| `fb2` | `proc_killed` | behaviour when killed |
| `fb6` | `fb6` | KEEP: never used |
| `fba` | `clip_left` | clip rectangle left; -1: the whole view |
| `fbc` | `clip_top` | clip rectangle top |
| `fbe` | `clip_right` | clip rectangle right (inclusive) |
| `fc0` | `clip_bottom` | clip rectangle bottom (inclusive) |
| `fc2` | `box_left` | collision box left, relative to the image's top left (hits, touches, platform top) |
| `fc4` | `box_top` | collision box top |
| `fc6` | `box_right` | collision box right |
| `fc8` | `box_bottom` | collision box bottom |
| `fca` | `body_left` | body box left, relative to the image's top left (walls, floors, ladders) |
| `fcc` | `body_top` | body box top |
| `fce` | `body_right` | body box right |
| `fd0` | `body_bottom` | body box bottom |
| `fd2` | `drawn_row` | first scan line of the drawn rectangle, counted from the page's bottom |
| `rc_d4` | `drawn` | the rectangle drawn this frame (left -1: none) |
| `fd4` | `drawn_left` | drawn rectangle left (-1: nothing drawn) |
| `fd6` | `drawn_top` | drawn rectangle top |
| `fd8` | `drawn_right` | drawn rectangle right (inclusive) |
| `fda` | `drawn_bottom` | drawn rectangle bottom (inclusive) |
| `fdc` | `drawn_width` | drawn rectangle width |
| `fde` | `drawn_height` | drawn rectangle height |
| `fe0` | `drawn_ofs` | page offset of the drawn rectangle's top-left pixel |
| `fe4` | `old_row` | drawn_row of the frame before |
| `rc_e6` | `old_drawn` | the rectangle drawn the frame before (left -1: none) |
| `fe6` | `old_left` | previous drawn rectangle left (-1: none) |
| `fe8` | `old_top` | previous drawn rectangle top |
| `fea` | `old_right` | previous drawn rectangle right |
| `fec` | `old_bottom` | previous drawn rectangle bottom |
| `fee` | `old_width` | previous drawn rectangle width |
| `ff0` | `old_height` | previous drawn rectangle height |
| `ff2` | `ff2` | KEEP: never used |
| `ff4` | `ff4` | KEEP: never used |
