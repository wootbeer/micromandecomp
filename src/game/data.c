/* data.c: the game's global variables, with their initial values from MICRO1.EXE's data
 * segment. Written by decomp/tools/gendata.py; the names are their addresses there. */
#include "game.h"

int16_t g_musicOn = 1;    /* [Sound] Music: music wanted (cleared when there is no MIDI device) */
int16_t g_midiDevice;    /* a MIDI device exists */
int16_t g_musicPauseCount;    /* music pause nesting count */
HINSTANCE g_musicInst;    /* MusicInit's instance argument; stored, never read */
HWND g_musicWnd;    /* the window that gets MM_MCINOTIFY */
int16_t g_bossFallSteps[21] = {
    4, 4, 5, 4, 5, 5, 6, 5, 6, 6, 7, 6, 7, 7, 8, 7, 8, 8, 8, TBL_END, TBL_END
};    /* y steps down for the jumping boss 2:1954 */
int16_t g_bossJumpSteps[21] = {
    8, 8, 8, 7, 8, 7, 7, 6, 7, 6, 6, 5, 6, 5, 5, 4, 5, 4, 4, TBL_END, TBL_END
};    /* y steps up for the jumping boss 2:1954 */
int16_t g_bobShotSteps[18] = {
    4, 3, 2, 1, 0, -1, -2, -3, -4, -3, -2, -1, 0, 1, 2, 3, TBL_END, TBL_END
};    /* y steps of the level bobbing shot 2:0336 */
int16_t g_arcShotSteps[9] = {
    -5, -3, -2, -1, 1, 3, 5, TBL_END, TBL_END
};    /* y steps over the top of the arc shot 2:0230 */
int16_t g_puffFrames[30] = {
    1, 1, 2, 1, 2, 1, 2, 3, 1, 2, 3, 1, 2, 1, 2, 1, 2, 3, 2, 1, 2, 3, 2, 1, 2, 3, 0, 0, 0, 0
};    /* frames of the puff (2:0540, 2:05aa) */
int16_t g_shotFallSteps[30] = {
    -2, -3, -4, -5, -3, -1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, TBL_END, TBL_END
};    /* y steps of an enemy falling off the screen when shot */
int16_t g_stretchDelays[21] = {
    3, 3, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, TBL_END
};    /* frame delays of the stretcher 2:24e2 */
int16_t g_stretchSteps[21] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, TBL_END
};    /* y steps of the stretcher 2:24e2 */
int16_t g_quitting;    /* quitting (WM_CLOSE, WM_DESTROY, Exit) */
int16_t g_busy;    /* inside a tick or a paint; the timer does nothing while set */
int16_t g_paused;    /* paused */
int16_t g_menuOpen;    /* a menu is open (WM_MENUSELECT) */
int16_t g_suspended;    /* a dialog is open or the window is minimised: ticks do nothing */
int16_t g_skipFrames;    /* [Speed] SkipFrames */
int16_t g_skipFrameToggle;    /* flips every tick when skipping frames */
int16_t g_fancyWipes = 1;    /* [Display] FancyWipes */
int16_t g_cheatMode;    /* cheat mode (keys 1 to 6); nothing sets it */
int16_t g_remapPal = 1;    /* [Display] RemapPal */
int16_t g_energyBar = 1;    /* [Display] EnergyBar */
int16_t g_longJump;    /* long jump in progress (thrown by a spring board) */
int16_t g_soundDevice = 1;    /* a sound device exists */
int16_t g_titleMusicCount = 2;    /* title music plays when 2 (every third title); set to 2 on death and restart */
int16_t g_inactive;    /* the window is inactive (WM_ACTIVATE) */
int16_t g_dllTimerOn;    /* the MICRO1.DLL timer is running */
int16_t g_winTimerOn;    /* the SetTimer timer is running */
uint16_t g_timerMs = 55;    /* [Speed] Timer: ms per tick */
int16_t g_dllTimerOk;    /* MICRO1.DLL timer usable (else Set Speed is greyed) */
int16_t g_aboutEggCount;    /* About Music / About Programmer count; past 6 shows the Monolith egg */
int16_t g_longJumpCount;    /* frames of the long jump (ends past 0x14) */
int16_t g_2b2;    /* set from g_2b4 by IDM_DBG_FASTEST, never read */
int16_t g_2b4 = 250;    /* initial 250; only copied into g_2b2 */
int16_t g_numRuns;    /* [Use] NumRuns */
int16_t g_newNumRuns;    /* [Use] NewNumRuns */
uint16_t g_keyLeft;    /* Left key state */
uint16_t g_keyRight;    /* Right key state */
uint16_t g_keyUp;    /* Up key state */
uint16_t g_keyDown;    /* Down key state */
uint16_t g_keyJump;    /* jump key (Space), 0 while latched */
uint16_t g_keyFire;    /* fire key (Insert), 0 while latched */
uint16_t g_keyFire2;    /* fire key (Z), 0 while latched */
int16_t g_jumpLatch;    /* jump key latch (set by the player, cleared when Space is up) */
int16_t g_fireLatch;    /* fire key (Insert) latch */
int16_t g_fireLatch2;    /* fire key (Z) latch */
int16_t g_stillFrames;    /* frames the player has stood still (past 10000 he dies) */
int16_t g_debugDelay = 1;    /* debug frame delay (menu 802 to 805), 0 to 500 */
int16_t g_2da = 1;    /* set to 1 by IDM_DBG_FASTEST, never read */
uint16_t g_vehicleImage;    /* next vehicle image (0x17 to 0x19) */
int16_t g_vehiclePasses;    /* vehicle passes; the demo ends at 1 or more */
int16_t g_inGame;    /* a game is being played */
int16_t g_musicPokesEnding;    /* the music ending pokes the ending sprite g_2b92 */
int16_t g_demoRunning;    /* the demo is running */
int16_t g_titleShowing;    /* the title pages are showing */
int16_t g_noGame = 1;    /* no game (title or demo): game commands do nothing */
int16_t g_powerUp;    /* power-up in use (0 to 5) */
int16_t g_powerUpFrames;    /* power-up frames left */
int16_t g_rasterCaps;    /* GetDeviceCaps RASTERCAPS */
int16_t g_paletteDevice;    /* palette device (RASTERCAPS & RC_PALETTE) */
int16_t g_aboutProgCount;    /* About Programmer count */
int16_t g_aboutMusicCount;    /* About Music count */
int16_t g_springFrames[16] = {
    3, 1, 3, 2, 1, 2, 3, 2, 2, 1, 1, 2, 2, 2, 3, TBL_END
};    /* spring-board frames after it throws (2:6394) */
int16_t g_blockOnFrames[17] = {
    1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, TBL_END, TBL_END, TBL_END
};    /* frames 1 to 7 of the come-and-go block before the tile becomes f26 (2:6666) */
int16_t g_blockOffFrames[17] = {
    7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1, TBL_END, TBL_END, TBL_END
};    /* frames 7 to 1 of the come-and-go block before the tile becomes f28 (2:6666) */
int16_t g_monolithFrames[27] = {
    1, 2, 3, 4, 5, 6, 7, 8, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 7, 6, 5, 4, 3, 2, 1, TBL_END, TBL_END
};    /* the Monolith frames (2:690C) */
int16_t g_decorFrames[12] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 1, TBL_END, TBL_END
};    /* frames of the animated decoration 2:6866 */
int16_t g_endingAnim[178] = {
    0, 99, 6, 6, 6, 6, 6, 5, 5, 4, 4, 5, 5, 6, 6, 5, 5, 4, 4, 3, 3, 4, 4, 5, 5, 4, 4, 3, 3, 2, 2,
    3, 3, 4, 4, 3, 3, 2, 2, 1, 1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 99, 1, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 1, 99, 1, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 1, 99, 1, 41, 42, 43, 44, 45, 44, 43, 42, 41, 1, 46, 47,
    48, 49, 50, 49, 48, 47, 46, 1, 99, 51, 52, 53, 54, 55, 54, 53, 52, 51, 1, 56, 57, 58, 59, 60,
    59, 58, 57, 56, 1, 99, 61, 62, 63, 64, 65, 64, 63, 62, 61, 1, 66, 67, 68, 69, 70, 69, 68, 67,
    66, 1, 99, 1, 2, 3, 4, 5, 6, 0, 99, 0, TBL_END, TBL_END, 18765, 21059, 12623, 19758, 13104, 0
};    /* the closing MicroMan animation (2:690C; 99 is a pause) */
int16_t g_walkSpeed = 3;    /* walking speed (x step) */
int16_t g_climbSpeed = 3;    /* climbing speed (y step) */
int16_t g_playerJumpSteps[6] = {
    5, 4, 3, 2, 1, TBL_END
};    /* player's jump-up y steps (sprite f78) */
int16_t g_playerFallSteps[8] = {
    1, 2, 3, 4, 5, 6, 7, TBL_END
};    /* player's fall y steps (sprite f84) */
int16_t g_walkFrames[32] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 12, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, 1, 2, 3,
    4, 5, 6, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END
};    /* player's walking frames */
int16_t g_climbUpFrames[16] = {
    2, 3, 4, 5, 6, 1, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END, TBL_END
};    /* player's frames climbing up a ladder */
int16_t g_climbDownFrames[16] = {
    1, 6, 5, 4, 3, 2, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END, TBL_END
};    /* player's frames climbing down a ladder */
int16_t g_hurtFrames[12] = {
    1, 2, 3, 2, 3, 1, 2, 3, 2, 3, TBL_END, TBL_END
};    /* player's flashing frames when hit (2:74BA) */
int16_t g_deathFallSteps[30] = {
    -2, -3, -4, -5, -3, -1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, TBL_END, TBL_END
};    /* y steps of the dead player falling off the screen (2:7572) */
int16_t g_shotDropSteps[24] = {
    6, 5, 5, 4, 4, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, TBL_END, TBL_END
};    /* x steps of a shot that hit dropping away (2:8056) */
int16_t g_soundOn = 1;    /* [Sound] SoundOn */
int16_t g_useWaveMix = 1;    /* [Sound] UseWaveMix */
int16_t g_waveMixOn;    /* WaveMix in use */
int16_t g_waveDevice;    /* a wave output device exists */
int16_t g_waveMixActive;    /* WaveMix activated (WaveMixActivate state) */
HWAVEMIX g_waveMix;    /* the WaveMix session */
int16_t g_extraWaveCount;    /* count of g_2ba8 */
HINSTANCE g_soundInst;    /* instance given to the sound init (WAVE resources) */
HWND g_soundWnd;    /* window given to the sound init */
MIXPLAYPARAMS g_mixPlayParams;    /* WaveMix play parameters */
LPMIXWAVE g_effectWaves[24];    /* WaveMix waves of effects 1 to 23 */
char g_winDirPath[128];    /* folder of the Windows folder; written by splitpath, never read */
HWND g_mainWnd;    /* the main window */
int16_t g_titleCountdown;    /* title countdown in ticks */
char g_iniBuf[512];    /* sprintf buffer for the INI writes */
char g_winDrive[6];    /* drive of the Windows folder; written by splitpath, never read */
int16_t g_15d2;    /* only cleared at startup */
int16_t g_15d4;    /* only cleared at startup */
HDC g_wndDC;    /* the window DC */
UINT g_timerId;    /* SetTimer id */
char g_winDir[128];    /* Windows folder */
char g_modulePath[128];    /* module path */
char g_exeExt[6];    /* extension of g_1760; written by splitpath, never read */
char g_exeDir[128];    /* folder of g_1760; written by splitpath, never read */
int16_t g_titleStage;    /* title stage (-1 restart, 1 to 3 pages, past 3 the demo) */
RECT g_viewRect = {0, 0, 0, 0};    /* the view in the window */
void *g_waveData[24];    /* locked WAVE resources (non-WaveMix sounds) */
int16_t g_planes;    /* GetDeviceCaps PLANES */
int16_t g_realMode;    /* real mode; set, never read */
int16_t g_screenHeight;    /* screen height; set, never read */
char g_exeName[15];    /* name of g_1760; written by splitpath, never read */
char g_exeDrive[5];    /* drive of g_1760; written by splitpath, never read */
char g_iniPath[128];    /* the INI file path */
int16_t g_1988;    /* only cleared at startup */
HACCEL g_accel;    /* the accelerators (MainAcc) */
uint8_t g_gsfImage[3862];    /* the MICRO1.GSF image (saved games) */
char g_waveMixIniPath[250];    /* path of WAVEMIX.INI */
int16_t g_invulnFrames;    /* frames left of invulnerability (-1 none); set by power-up 5 and after a hit */
int16_t g_demoCountdown;    /* demo countdown (624 at start, 10 when the music ends); only decremented */
int16_t g_numColours;    /* display colours (1 << max(planes, bitspixel)) */
WAP *g_wap;    /* the WAP context */
WAPSPRITE *g_player;    /* the player sprite */
int16_t g_jumpLength;    /* jump length (7, 0x1C with power-up 2, 0x26 by cheat 2) */
int16_t g_saveSlot;    /* slot picked in the save/restore dialogs (1 to 10, 0 none) */
int16_t g_29be;    /* only cleared at startup */
char g_musicFile[256];    /* the current music file */
int16_t g_win310;    /* Windows 3.10 or later; set, never read */
HGLOBAL g_waveRes[24];    /* WAVE resource handles (non-WaveMix sounds) */
int16_t g_screenWidth;    /* screen width; set, never read */
HINSTANCE g_instance;    /* the instance */
int16_t g_2b7e;    /* only cleared at startup */
int16_t g_titlePage;    /* title page showing, 1 or 2 */
int16_t g_charWidth;    /* average character width; set, never read */
WAPSPRITE *g_endingSprite;    /* the ending sprite (2:690C) */
int16_t g_moveY;    /* scratch y for moving the player */
int16_t g_moveX;    /* scratch x for moving the player */
int16_t g_textHeight;    /* system font height + descent (sizes the window) */
int16_t g_bitsPixel;    /* GetDeviceCaps BITSPIXEL */
LPMIXWAVE g_extraWaves[256];    /* WAV files opened by 2:8476 */
