/* data.h: the game's global variables (data.c). Written by decomp/tools/gendata.py. */
#ifndef DATA_H
#define DATA_H

extern int16_t g_3e;    /* [Sound] Music: music wanted */
extern int16_t g_40;    /* a MIDI device exists */
extern int16_t g_42;    /* music pause nesting count */
extern HINSTANCE g_44;    /* given to the music init */
extern HWND g_46;    /* the window that gets MM_MCINOTIFY */
extern int16_t g_12a[21];    /* fall steps (2:1954) */
extern int16_t g_154[21];    /* jump-up steps (2:1954) */
extern int16_t g_17e[18];    /* bobbing shot y steps */
extern int16_t g_1a2[9];    /* arc shot y steps (2:0230) */
extern int16_t g_1b4[30];    /* puff frames (2:0540) */
extern int16_t g_1f0[30];    /* fall y steps when shot */
extern int16_t g_22c[21];    /* 2:24e2 frame delays */
extern int16_t g_256[21];    /* 2:24e2 y steps */
extern int16_t g_280;    /* quitting */
extern int16_t g_282;    /* busy: inside a tick or a paint */
extern int16_t g_284;    /* paused */
extern int16_t g_286;    /* a menu is open */
extern int16_t g_288;    /* a dialog is open or the window is minimised */
extern int16_t g_28a;    /* [Speed] SkipFrames */
extern int16_t g_28c;    /* skip-frames toggle */
extern int16_t g_28e;    /* [Display] FancyWipes */
extern int16_t g_290;    /* cheat mode (keys 1 to 6) */
extern int16_t g_292;    /* [Display] RemapPal */
extern int16_t g_294;    /* [Display] EnergyBar */
extern int16_t g_296;    /* long jump (spring board) */
extern int16_t g_298;    /* a sound device exists */
extern int16_t g_29a;    /* title-music counter */
extern int16_t g_29e;    /* the window is inactive */
extern int16_t g_2a0;    /* the MICRO1.DLL timer is running */
extern int16_t g_2a2;    /* the SetTimer timer is running */
extern uint16_t g_2a6;    /* [Speed] Timer: ms per tick */
extern int16_t g_2a8;    /* MICRO1.DLL timer usable */
extern int16_t g_2ae;    /* About Music / Programmer count (Monolith egg) */
extern int16_t g_2b0;    /* long jump count */
extern int16_t g_2b2;
extern int16_t g_2b4;
extern int16_t g_2b6;    /* [Use] NumRuns */
extern int16_t g_2b8;    /* [Use] NewNumRuns */
extern uint16_t g_2c2;    /* key left */
extern uint16_t g_2c4;    /* key right */
extern uint16_t g_2c6;    /* key up */
extern uint16_t g_2c8;    /* key down */
extern uint16_t g_2ca;    /* key jump (Space) */
extern uint16_t g_2cc;    /* key fire (Insert) */
extern uint16_t g_2ce;    /* key fire (Z) */
extern int16_t g_2d0;    /* jump key latch */
extern int16_t g_2d2;    /* fire key 1 latch */
extern int16_t g_2d4;    /* fire key 2 latch */
extern int16_t g_2d6;    /* frames standing still */
extern int16_t g_2d8;    /* debug frame delay */
extern int16_t g_2da;
extern uint16_t g_2dc;    /* next vehicle image */
extern int16_t g_2de;    /* the demo is over */
extern int16_t g_2e0;    /* a game is being played */
extern int16_t g_2e2;    /* music end pokes g_2b92 */
extern int16_t g_2e4;    /* the demo is running */
extern int16_t g_2e6;    /* the title pages are showing */
extern int16_t g_2e8;    /* no game (title or demo) */
extern int16_t g_2ea;    /* power-up in use (0 to 5) */
extern int16_t g_2ec;    /* power-up frames left */
extern int16_t g_300;    /* RASTERCAPS */
extern int16_t g_302;    /* palette device */
extern int16_t g_304;    /* About Programmer count */
extern int16_t g_306;    /* About Music count */
extern int16_t g_a0e[16];    /* table */
extern int16_t g_a2e[17];    /* table */
extern int16_t g_a50[17];    /* table */
extern int16_t g_a72[27];    /* table: the Monolith frames */
extern int16_t g_aa8[12];    /* table */
extern int16_t g_ac0[178];    /* table: the closing animation */
extern int16_t g_c24;    /* walking speed */
extern int16_t g_c26;    /* climbing speed */
extern int16_t g_c2c[6];    /* table */
extern int16_t g_c38[8];    /* table */
extern int16_t g_c48[32];    /* table */
extern int16_t g_c88[16];    /* table */
extern int16_t g_ca8[16];    /* table */
extern int16_t g_cc8[12];    /* table */
extern int16_t g_ce0[30];    /* table */
extern int16_t g_d1c[24];    /* table */
extern int16_t g_d4c;    /* [Sound] SoundOn */
extern int16_t g_d4e;    /* [Sound] UseWaveMix */
extern int16_t g_d50;    /* WaveMix in use */
extern int16_t g_d52;    /* a wave device exists */
extern int16_t g_d54;    /* WaveMix active */
extern HWAVEMIX g_d56;    /* the WaveMix session */
extern int16_t g_d58;    /* count of g_2ba8 */
extern HINSTANCE g_d5a;    /* given to the sound init */
extern HWND g_d5c;    /* given to the sound init */
extern MIXPLAYPARAMS g_12d0;    /* WaveMix play parameters */
extern LPMIXWAVE g_12e2[24];    /* effects 1 to 23 */
extern char g_1346[128];    /* folder of g_16e0 */
extern HWND g_13c6;    /* the main window */
extern int16_t g_13c8;    /* title countdown */
extern char g_13cc[512];    /* sprintf buffer */
extern char g_15cc[6];    /* drive of g_16e0 */
extern int16_t g_15d2;
extern int16_t g_15d4;
extern HDC g_165a;    /* the window DC */
extern UINT g_16dc;    /* SetTimer id */
extern char g_16e0[128];    /* Windows folder */
extern char g_1760[128];    /* module path */
extern char g_17e4[6];    /* extension of g_1760 */
extern char g_17ea[128];    /* folder of g_1760 */
extern int16_t g_186a;    /* title stage */
extern RECT g_186c;    /* the view in the window */
extern void *g_1878[24];    /* locked WAVE resources */
extern int16_t g_18de;    /* PLANES */
extern int16_t g_18e0;    /* real mode */
extern int16_t g_18e2;    /* screen height */
extern char g_18ec[15];    /* name of g_1760 */
extern char g_18fb[5];    /* drive of g_1760 */
extern char g_1900[128];    /* the INI file path */
extern int16_t g_1988;
extern HACCEL g_198e;    /* the accelerators */
extern uint8_t g_1990[3862];    /* the MICRO1.GSF image */
extern char g_28a6[250];    /* path of WAVEMIX.INI */
extern int16_t g_29a6;    /* power-up length */
extern int16_t g_29a8;    /* demo countdown */
extern int16_t g_29b0;    /* display colours */
extern WAP *g_29b2;    /* the WAP context */
extern WAPSPRITE *g_29b6;    /* the player sprite */
extern int16_t g_29ba;    /* jump length */
extern int16_t g_29bc;    /* slot picked in the save/restore dialogs */
extern int16_t g_29be;
extern char g_29c0[256];    /* the current music file */
extern int16_t g_2ac0;    /* Windows 3.10 or later */
extern HGLOBAL g_2ac6[24];    /* WAVE resource handles */
extern int16_t g_2b7a;    /* screen width */
extern HINSTANCE g_2b7c;    /* the instance */
extern int16_t g_2b7e;
extern int16_t g_2b8c;    /* title page showing, 1 or 2 */
extern int16_t g_2b90;    /* average character width */
extern WAPSPRITE *g_2b92;    /* the ending sprite */
extern int16_t g_2b96;    /* scratch y */
extern int16_t g_2b98;    /* scratch x */
extern int16_t g_2b9a;    /* text height + descent */
extern int16_t g_2b9c;    /* BITSPIXEL */
extern LPMIXWAVE g_2ba8[256];    /* WAV files opened by 2:8476 */

#endif
