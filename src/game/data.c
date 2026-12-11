/* data.c: the game's global variables, with their initial values from MICRO1.EXE's data
 * segment. Written by decomp/tools/gendata.py; the names are their addresses there. */
#include "game.h"

int16_t g_3e = 1;    /* [Sound] Music: music wanted */
int16_t g_40;    /* a MIDI device exists */
int16_t g_42;    /* music pause nesting count */
HINSTANCE g_44;    /* given to the music init */
HWND g_46;    /* the window that gets MM_MCINOTIFY */
int16_t g_12a[21] = {
    4, 4, 5, 4, 5, 5, 6, 5, 6, 6, 7, 6, 7, 7, 8, 7, 8, 8, 8, TBL_END, TBL_END
};    /* fall steps (2:1954) */
int16_t g_154[21] = {
    8, 8, 8, 7, 8, 7, 7, 6, 7, 6, 6, 5, 6, 5, 5, 4, 5, 4, 4, TBL_END, TBL_END
};    /* jump-up steps (2:1954) */
int16_t g_17e[18] = {
    4, 3, 2, 1, 0, -1, -2, -3, -4, -3, -2, -1, 0, 1, 2, 3, TBL_END, TBL_END
};    /* bobbing shot y steps */
int16_t g_1a2[9] = {
    -5, -3, -2, -1, 1, 3, 5, TBL_END, TBL_END
};    /* arc shot y steps (2:0230) */
int16_t g_1b4[30] = {
    1, 1, 2, 1, 2, 1, 2, 3, 1, 2, 3, 1, 2, 1, 2, 1, 2, 3, 2, 1, 2, 3, 2, 1, 2, 3, 0, 0, 0, 0
};    /* puff frames (2:0540) */
int16_t g_1f0[30] = {
    -2, -3, -4, -5, -3, -1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, TBL_END, TBL_END
};    /* fall y steps when shot */
int16_t g_22c[21] = {
    3, 3, 2, 2, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, TBL_END
};    /* 2:24e2 frame delays */
int16_t g_256[21] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, TBL_END
};    /* 2:24e2 y steps */
int16_t g_280;    /* quitting */
int16_t g_282;    /* busy: inside a tick or a paint */
int16_t g_284;    /* paused */
int16_t g_286;    /* a menu is open */
int16_t g_288;    /* a dialog is open or the window is minimised */
int16_t g_28a;    /* [Speed] SkipFrames */
int16_t g_28c;    /* skip-frames toggle */
int16_t g_28e = 1;    /* [Display] FancyWipes */
int16_t g_290;    /* cheat mode (keys 1 to 6) */
int16_t g_292 = 1;    /* [Display] RemapPal */
int16_t g_294 = 1;    /* [Display] EnergyBar */
int16_t g_296;    /* long jump (spring board) */
int16_t g_298 = 1;    /* a sound device exists */
int16_t g_29a = 2;    /* title-music counter */
int16_t g_29e;    /* the window is inactive */
int16_t g_2a0;    /* the MICRO1.DLL timer is running */
int16_t g_2a2;    /* the SetTimer timer is running */
uint16_t g_2a6 = 55;    /* [Speed] Timer: ms per tick */
int16_t g_2a8;    /* MICRO1.DLL timer usable */
int16_t g_2ae;    /* About Music / Programmer count (Monolith egg) */
int16_t g_2b0;    /* long jump count */
int16_t g_2b2;
int16_t g_2b4 = 250;
int16_t g_2b6;    /* [Use] NumRuns */
int16_t g_2b8;    /* [Use] NewNumRuns */
uint16_t g_2c2;    /* key left */
uint16_t g_2c4;    /* key right */
uint16_t g_2c6;    /* key up */
uint16_t g_2c8;    /* key down */
uint16_t g_2ca;    /* key jump (Space) */
uint16_t g_2cc;    /* key fire (Insert) */
uint16_t g_2ce;    /* key fire (Z) */
int16_t g_2d0;    /* jump key latch */
int16_t g_2d2;    /* fire key 1 latch */
int16_t g_2d4;    /* fire key 2 latch */
int16_t g_2d6;    /* frames standing still */
int16_t g_2d8 = 1;    /* debug frame delay */
int16_t g_2da = 1;
uint16_t g_2dc;    /* next vehicle image */
int16_t g_2de;    /* the demo is over */
int16_t g_2e0;    /* a game is being played */
int16_t g_2e2;    /* music end pokes g_2b92 */
int16_t g_2e4;    /* the demo is running */
int16_t g_2e6;    /* the title pages are showing */
int16_t g_2e8 = 1;    /* no game (title or demo) */
int16_t g_2ea;    /* power-up in use (0 to 5) */
int16_t g_2ec;    /* power-up frames left */
int16_t g_300;    /* RASTERCAPS */
int16_t g_302;    /* palette device */
int16_t g_304;    /* About Programmer count */
int16_t g_306;    /* About Music count */
int16_t g_a0e[16] = {
    3, 1, 3, 2, 1, 2, 3, 2, 2, 1, 1, 2, 2, 2, 3, TBL_END
};    /* table */
int16_t g_a2e[17] = {
    1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, TBL_END, TBL_END, TBL_END
};    /* table */
int16_t g_a50[17] = {
    7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1, TBL_END, TBL_END, TBL_END
};    /* table */
int16_t g_a72[27] = {
    1, 2, 3, 4, 5, 6, 7, 8, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 7, 6, 5, 4, 3, 2, 1, TBL_END, TBL_END
};    /* table: the Monolith frames */
int16_t g_aa8[12] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 1, TBL_END, TBL_END
};    /* table */
int16_t g_ac0[178] = {
    0, 99, 6, 6, 6, 6, 6, 5, 5, 4, 4, 5, 5, 6, 6, 5, 5, 4, 4, 3, 3, 4, 4, 5, 5, 4, 4, 3, 3, 2, 2,
    3, 3, 4, 4, 3, 3, 2, 2, 1, 1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 99, 1, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 1, 99, 1, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 1, 99, 1, 41, 42, 43, 44, 45, 44, 43, 42, 41, 1, 46, 47,
    48, 49, 50, 49, 48, 47, 46, 1, 99, 51, 52, 53, 54, 55, 54, 53, 52, 51, 1, 56, 57, 58, 59, 60,
    59, 58, 57, 56, 1, 99, 61, 62, 63, 64, 65, 64, 63, 62, 61, 1, 66, 67, 68, 69, 70, 69, 68, 67,
    66, 1, 99, 1, 2, 3, 4, 5, 6, 0, 99, 0, TBL_END, TBL_END, 18765, 21059, 12623, 19758, 13104, 0
};    /* table: the closing animation */
int16_t g_c24 = 3;    /* walking speed */
int16_t g_c26 = 3;    /* climbing speed */
int16_t g_c2c[6] = {
    5, 4, 3, 2, 1, TBL_END
};    /* table */
int16_t g_c38[8] = {
    1, 2, 3, 4, 5, 6, 7, TBL_END
};    /* table */
int16_t g_c48[32] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 12, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, 1, 2, 3,
    4, 5, 6, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END
};    /* table */
int16_t g_c88[16] = {
    2, 3, 4, 5, 6, 1, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END, TBL_END
};    /* table */
int16_t g_ca8[16] = {
    1, 6, 5, 4, 3, 2, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END, TBL_END,
    TBL_END, TBL_END
};    /* table */
int16_t g_cc8[12] = {
    1, 2, 3, 2, 3, 1, 2, 3, 2, 3, TBL_END, TBL_END
};    /* table */
int16_t g_ce0[30] = {
    -2, -3, -4, -5, -3, -1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, TBL_END, TBL_END
};    /* table */
int16_t g_d1c[24] = {
    6, 5, 5, 4, 4, 3, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, TBL_END, TBL_END
};    /* table */
int16_t g_d4c = 1;    /* [Sound] SoundOn */
int16_t g_d4e = 1;    /* [Sound] UseWaveMix */
int16_t g_d50;    /* WaveMix in use */
int16_t g_d52;    /* a wave device exists */
int16_t g_d54;    /* WaveMix active */
HWAVEMIX g_d56;    /* the WaveMix session */
int16_t g_d58;    /* count of g_2ba8 */
HINSTANCE g_d5a;    /* given to the sound init */
HWND g_d5c;    /* given to the sound init */
MIXPLAYPARAMS g_12d0;    /* WaveMix play parameters */
LPMIXWAVE g_12e2[24];    /* effects 1 to 23 */
char g_1346[128];    /* folder of g_16e0 */
HWND g_13c6;    /* the main window */
int16_t g_13c8;    /* title countdown */
char g_13cc[512];    /* sprintf buffer */
char g_15cc[6];    /* drive of g_16e0 */
int16_t g_15d2;
int16_t g_15d4;
HDC g_165a;    /* the window DC */
UINT g_16dc;    /* SetTimer id */
char g_16e0[128];    /* Windows folder */
char g_1760[128];    /* module path */
char g_17e4[6];    /* extension of g_1760 */
char g_17ea[128];    /* folder of g_1760 */
int16_t g_186a;    /* title stage */
RECT g_186c = {0, 0, 0, 0};    /* the view in the window */
void *g_1878[24];    /* locked WAVE resources */
int16_t g_18de;    /* PLANES */
int16_t g_18e0;    /* real mode */
int16_t g_18e2;    /* screen height */
char g_18ec[15];    /* name of g_1760 */
char g_18fb[5];    /* drive of g_1760 */
char g_1900[128];    /* the INI file path */
int16_t g_1988;
HACCEL g_198e;    /* the accelerators */
uint8_t g_1990[3862];    /* the MICRO1.GSF image */
char g_28a6[250];    /* path of WAVEMIX.INI */
int16_t g_29a6;    /* power-up length */
int16_t g_29a8;    /* demo countdown */
int16_t g_29b0;    /* display colours */
WAP *g_29b2;    /* the WAP context */
WAPSPRITE *g_29b6;    /* the player sprite */
int16_t g_29ba;    /* jump length */
int16_t g_29bc;    /* slot picked in the save/restore dialogs */
int16_t g_29be;
char g_29c0[256];    /* the current music file */
int16_t g_2ac0;    /* Windows 3.10 or later */
HGLOBAL g_2ac6[24];    /* WAVE resource handles */
int16_t g_2b7a;    /* screen width */
HINSTANCE g_2b7c;    /* the instance */
int16_t g_2b7e;
int16_t g_2b8c;    /* title page showing, 1 or 2 */
int16_t g_2b90;    /* average character width */
WAPSPRITE *g_2b92;    /* the ending sprite */
int16_t g_2b96;    /* scratch y */
int16_t g_2b98;    /* scratch x */
int16_t g_2b9a;    /* text height + descent */
int16_t g_2b9c;    /* BITSPIXEL */
LPMIXWAVE g_2ba8[256];    /* WAV files opened by 2:8476 */
