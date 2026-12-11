/* data.h: the game's global variables (data.c). Written by decomp/tools/gendata.py. */
#ifndef DATA_H
#define DATA_H

extern int16_t g_musicOn;    /* [Sound] Music: music wanted (cleared when there is no MIDI device) */
extern int16_t g_midiDevice;    /* a MIDI device exists */
extern int16_t g_musicPauseCount;    /* music pause nesting count */
extern HINSTANCE g_musicInst;    /* MusicInit's instance argument; stored, never read */
extern HWND g_musicWnd;    /* the window that gets MM_MCINOTIFY */
extern int16_t g_bossFallSteps[21];    /* y steps down for the jumping boss 2:1954 */
extern int16_t g_bossJumpSteps[21];    /* y steps up for the jumping boss 2:1954 */
extern int16_t g_bobShotSteps[18];    /* y steps of the level bobbing shot 2:0336 */
extern int16_t g_arcShotSteps[9];    /* y steps over the top of the arc shot 2:0230 */
extern int16_t g_puffFrames[30];    /* frames of the puff (2:0540, 2:05aa) */
extern int16_t g_shotFallSteps[30];    /* y steps of an enemy falling off the screen when shot */
extern int16_t g_stretchDelays[21];    /* frame delays of the stretcher 2:24e2 */
extern int16_t g_stretchSteps[21];    /* y steps of the stretcher 2:24e2 */
extern int16_t g_quitting;    /* quitting (WM_CLOSE, WM_DESTROY, Exit) */
extern int16_t g_busy;    /* inside a tick or a paint; the timer does nothing while set */
extern int16_t g_paused;    /* paused */
extern int16_t g_menuOpen;    /* a menu is open (WM_MENUSELECT) */
extern int16_t g_suspended;    /* a dialog is open or the window is minimised: ticks do nothing */
extern int16_t g_skipFrames;    /* [Speed] SkipFrames */
extern int16_t g_skipFrameToggle;    /* flips every tick when skipping frames */
extern int16_t g_fancyWipes;    /* [Display] FancyWipes */
extern int16_t g_cheatMode;    /* cheat mode (keys 1 to 6); nothing sets it */
extern int16_t g_remapPal;    /* [Display] RemapPal */
extern int16_t g_energyBar;    /* [Display] EnergyBar */
extern int16_t g_longJump;    /* long jump in progress (thrown by a spring board) */
extern int16_t g_soundDevice;    /* a sound device exists */
extern int16_t g_titleMusicCount;    /* title music plays when 2 (every third title); set to 2 on death and restart */
extern int16_t g_inactive;    /* the window is inactive (WM_ACTIVATE) */
extern int16_t g_dllTimerOn;    /* the MICRO1.DLL timer is running */
extern int16_t g_winTimerOn;    /* the SetTimer timer is running */
extern uint16_t g_timerMs;    /* [Speed] Timer: ms per tick */
extern int16_t g_dllTimerOk;    /* MICRO1.DLL timer usable (else Set Speed is greyed) */
extern int16_t g_aboutEggCount;    /* About Music / About Programmer count; past 6 shows the Monolith egg */
extern int16_t g_longJumpCount;    /* frames of the long jump (ends past 0x14) */
extern int16_t g_2b2;    /* set from g_2b4 by IDM_DBG_FASTEST, never read */
extern int16_t g_2b4;    /* initial 250; only copied into g_2b2 */
extern int16_t g_numRuns;    /* [Use] NumRuns */
extern int16_t g_newNumRuns;    /* [Use] NewNumRuns */
extern uint16_t g_keyLeft;    /* Left key state */
extern uint16_t g_keyRight;    /* Right key state */
extern uint16_t g_keyUp;    /* Up key state */
extern uint16_t g_keyDown;    /* Down key state */
extern uint16_t g_keyJump;    /* jump key (Space), 0 while latched */
extern uint16_t g_keyFire;    /* fire key (Insert), 0 while latched */
extern uint16_t g_keyFire2;    /* fire key (Z), 0 while latched */
extern int16_t g_jumpLatch;    /* jump key latch (set by the player, cleared when Space is up) */
extern int16_t g_fireLatch;    /* fire key (Insert) latch */
extern int16_t g_fireLatch2;    /* fire key (Z) latch */
extern int16_t g_stillFrames;    /* frames the player has stood still (past 10000 he dies) */
extern int16_t g_debugDelay;    /* debug frame delay (menu 802 to 805), 0 to 500 */
extern int16_t g_2da;    /* set to 1 by IDM_DBG_FASTEST, never read */
extern uint16_t g_vehicleImage;    /* next vehicle image (0x17 to 0x19) */
extern int16_t g_vehiclePasses;    /* vehicle passes; the demo ends at 1 or more */
extern int16_t g_inGame;    /* a game is being played */
extern int16_t g_musicPokesEnding;    /* the music ending pokes the ending sprite g_2b92 */
extern int16_t g_demoRunning;    /* the demo is running */
extern int16_t g_titleShowing;    /* the title pages are showing */
extern int16_t g_noGame;    /* no game (title or demo): game commands do nothing */
extern int16_t g_powerUp;    /* power-up in use (0 to 5) */
extern int16_t g_powerUpFrames;    /* power-up frames left */
extern int16_t g_rasterCaps;    /* GetDeviceCaps RASTERCAPS */
extern int16_t g_paletteDevice;    /* palette device (RASTERCAPS & RC_PALETTE) */
extern int16_t g_aboutProgCount;    /* About Programmer count */
extern int16_t g_aboutMusicCount;    /* About Music count */
extern int16_t g_springFrames[16];    /* spring-board frames after it throws (2:6394) */
extern int16_t g_blockOnFrames[17];    /* frames 1 to 7 of the come-and-go block before the tile becomes f26 (2:6666) */
extern int16_t g_blockOffFrames[17];    /* frames 7 to 1 of the come-and-go block before the tile becomes f28 (2:6666) */
extern int16_t g_monolithFrames[27];    /* the Monolith frames (2:690C) */
extern int16_t g_decorFrames[12];    /* frames of the animated decoration 2:6866 */
extern int16_t g_endingAnim[178];    /* the closing MicroMan animation (2:690C; 99 is a pause) */
extern int16_t g_walkSpeed;    /* walking speed (x step) */
extern int16_t g_climbSpeed;    /* climbing speed (y step) */
extern int16_t g_playerJumpSteps[6];    /* player's jump-up y steps (sprite f78) */
extern int16_t g_playerFallSteps[8];    /* player's fall y steps (sprite f84) */
extern int16_t g_walkFrames[32];    /* player's walking frames */
extern int16_t g_climbUpFrames[16];    /* player's frames climbing up a ladder */
extern int16_t g_climbDownFrames[16];    /* player's frames climbing down a ladder */
extern int16_t g_hurtFrames[12];    /* player's flashing frames when hit (2:74BA) */
extern int16_t g_deathFallSteps[30];    /* y steps of the dead player falling off the screen (2:7572) */
extern int16_t g_shotDropSteps[24];    /* x steps of a shot that hit dropping away (2:8056) */
extern int16_t g_soundOn;    /* [Sound] SoundOn */
extern int16_t g_useWaveMix;    /* [Sound] UseWaveMix */
extern int16_t g_waveMixOn;    /* WaveMix in use */
extern int16_t g_waveDevice;    /* a wave output device exists */
extern int16_t g_waveMixActive;    /* WaveMix activated (WaveMixActivate state) */
extern HWAVEMIX g_waveMix;    /* the WaveMix session */
extern int16_t g_extraWaveCount;    /* count of g_2ba8 */
extern HINSTANCE g_soundInst;    /* instance given to the sound init (WAVE resources) */
extern HWND g_soundWnd;    /* window given to the sound init */
extern MIXPLAYPARAMS g_mixPlayParams;    /* WaveMix play parameters */
extern LPMIXWAVE g_effectWaves[24];    /* WaveMix waves of effects 1 to 23 */
extern char g_winDirPath[128];    /* folder of the Windows folder; written by splitpath, never read */
extern HWND g_mainWnd;    /* the main window */
extern int16_t g_titleCountdown;    /* title countdown in ticks */
extern char g_iniBuf[512];    /* sprintf buffer for the INI writes */
extern char g_winDrive[6];    /* drive of the Windows folder; written by splitpath, never read */
extern int16_t g_15d2;    /* only cleared at startup */
extern int16_t g_15d4;    /* only cleared at startup */
extern HDC g_wndDC;    /* the window DC */
extern UINT g_timerId;    /* SetTimer id */
extern char g_winDir[128];    /* Windows folder */
extern char g_modulePath[128];    /* module path */
extern char g_exeExt[6];    /* extension of g_1760; written by splitpath, never read */
extern char g_exeDir[128];    /* folder of g_1760; written by splitpath, never read */
extern int16_t g_titleStage;    /* title stage (-1 restart, 1 to 3 pages, past 3 the demo) */
extern RECT g_viewRect;    /* the view in the window */
extern void *g_waveData[24];    /* locked WAVE resources (non-WaveMix sounds) */
extern int16_t g_planes;    /* GetDeviceCaps PLANES */
extern int16_t g_realMode;    /* real mode; set, never read */
extern int16_t g_screenHeight;    /* screen height; set, never read */
extern char g_exeName[15];    /* name of g_1760; written by splitpath, never read */
extern char g_exeDrive[5];    /* drive of g_1760; written by splitpath, never read */
extern char g_iniPath[128];    /* the INI file path */
extern int16_t g_1988;    /* only cleared at startup */
extern HACCEL g_accel;    /* the accelerators (MainAcc) */
extern uint8_t g_gsfImage[3862];    /* the MICRO1.GSF image (saved games) */
extern char g_waveMixIniPath[250];    /* path of WAVEMIX.INI */
extern int16_t g_invulnFrames;    /* frames left of invulnerability (-1 none); set by power-up 5 and after a hit */
extern int16_t g_demoCountdown;    /* demo countdown (624 at start, 10 when the music ends); only decremented */
extern int16_t g_numColours;    /* display colours (1 << max(planes, bitspixel)) */
extern WAP *g_wap;    /* the WAP context */
extern WAPSPRITE *g_player;    /* the player sprite */
extern int16_t g_jumpLength;    /* jump length (7, 0x1C with power-up 2, 0x26 by cheat 2) */
extern int16_t g_saveSlot;    /* slot picked in the save/restore dialogs (1 to 10, 0 none) */
extern int16_t g_29be;    /* only cleared at startup */
extern char g_musicFile[256];    /* the current music file */
extern int16_t g_win310;    /* Windows 3.10 or later; set, never read */
extern HGLOBAL g_waveRes[24];    /* WAVE resource handles (non-WaveMix sounds) */
extern int16_t g_screenWidth;    /* screen width; set, never read */
extern HINSTANCE g_instance;    /* the instance */
extern int16_t g_2b7e;    /* only cleared at startup */
extern int16_t g_titlePage;    /* title page showing, 1 or 2 */
extern int16_t g_charWidth;    /* average character width; set, never read */
extern WAPSPRITE *g_endingSprite;    /* the ending sprite (2:690C) */
extern int16_t g_moveY;    /* scratch y for moving the player */
extern int16_t g_moveX;    /* scratch x for moving the player */
extern int16_t g_textHeight;    /* system font height + descent (sizes the window) */
extern int16_t g_bitsPixel;    /* GetDeviceCaps BITSPIXEL */
extern LPMIXWAVE g_extraWaves[256];    /* WAV files opened by 2:8476 */

#endif
