/* game.h: MicroMan's own code (segment 2 up to the C runtime): the sprites' behaviours, WinMain,
 * the window procedure and dialogs, the player, objects, sound and music. */
#ifndef GAME_H
#define GAME_H

#include "wap.h"

#define TBL_END ((int16_t)0xDCBA)       /* ends the movement and frame tables */

/* menu commands and accelerators (the MICROMANMENU and MAINACC resources) */
#define IDM_ABOUTMUSIC 105
#define IDM_MIXEFFECTS 106
#define IDM_QUICKREF 304          /* F1 */
#define IDM_END 417               /* Ctrl+E */
#define IDM_NEW 505               /* Ctrl+N */
#define IDM_EXIT 510              /* Ctrl+X */
#define IDM_ABOUTWAP 512
#define IDM_DBG_SLOWER 802        /* not in the shareware menu: frame delay g_2d8 + 1 */
#define IDM_DBG_FASTER 803        /* not in the shareware menu: frame delay g_2d8 - 1 */
#define IDM_DBG_NORMAL 804        /* not in the shareware menu: frame delay g_2d8 = 1 */
#define IDM_DBG_FASTEST 805       /* not in the shareware menu: frame delay g_2d8 = 0 */
#define IDM_PAUSE 806             /* Ctrl+P */
#define IDM_SKIPFRAMES 810        /* Ctrl+K */
#define IDM_SOUNDS 823            /* Ctrl+S */
#define IDM_RESTART 827           /* Ctrl+R */
#define IDM_REFRESH 829           /* Ctrl+F */
#define IDM_FANCYWIPES 830        /* Ctrl+W */
#define IDM_ABOUTMICROMAN 831
#define IDM_ABOUTPROGRAMMER 832
#define IDM_CHEAT1 833            /* key 1: power-up 1 (with the cheat mode, g_290) */
#define IDM_CHEAT3 834            /* key 3 */
#define IDM_CHEAT4 835            /* key 4 */
#define IDM_CHEAT5 836            /* key 5 */
#define IDM_CHEAT2 837            /* key 2 */
#define IDM_GAMESTARTED 838       /* internal: a game has started (menu items on, game music) */
#define IDM_GAMESTOPPED 839       /* internal: back to the title (menu items off) */
#define IDM_ENERGYBAR 840         /* Ctrl+B */
#define IDM_ENGINE 841            /* Help, Engine Availability (SOURCECODE dialog) */
#define IDM_REGISTER 842
#define IDM_NOTHING 843           /* internal, posted after the debug speed commands: does nothing */
#define IDM_GAMEEND 844           /* internal: the end of the adventure */
#define IDM_STORY 845
#define IDM_CHEAT6 846            /* key 6 */
#define IDM_MUSIC 942             /* Ctrl+M */
#define IDM_SETSPEED 943          /* Ctrl+A */
#define IDM_SAVEPICKUP 1311       /* internal: the player picked up a save-game disk */
#define IDM_RESTORE 1312          /* Ctrl+L */
#define IDM_SAVE 1313
#define IDM_NEWFEATURES 1314
#define IDM_MONOLITH 1490         /* internal: the About MONOLITH easter egg */

/* SETANISPEED dialog */
#define IDC_FASTEST 805           /* 25 ms */
#define IDC_FASTER 803            /* 35 ms */
#define IDC_FAST 1300             /* 45 ms */
#define IDC_MEDIUM 1304           /* 55 ms, the default */
#define IDC_SLOW 1301             /* 65 ms */
#define IDC_SLOWER 802            /* 75 ms */
#define IDC_SLOWEST 1305          /* 85 ms */
#define IDC_DEFAULT 1306
/* ABOUTMONOLITH dialog */
#define IDC_MONOLITHTEXT 401

#define IDM_828 828               /* not in the menu: greyed when there is no sound device */

/* the C runtime functions the game used (crt.c) */
void w16_splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);

/* the game's functions, in the original's order */
int sub_2_0000(WAPSPRITE *spr);                                                                  /* 2:0000 */
int sub_2_0122(WAPSPRITE *spr);                                                                  /* 2:0122 */
int sub_2_0230(WAPSPRITE *spr);                                                                  /* 2:0230 */
int sub_2_0336(WAPSPRITE *spr);                                                                  /* 2:0336 */
int sub_2_03dc(WAPSPRITE *spr);                                                                  /* 2:03dc */
int sub_2_043e(WAPSPRITE *spr);                                                                  /* 2:043e */
int sub_2_04bc(WAPSPRITE *spr);                                                                  /* 2:04bc */
int sub_2_0540(WAPSPRITE *spr);                                                                  /* 2:0540 */
int sub_2_05aa(WAPSPRITE *spr);                                                                  /* 2:05aa */
int sub_2_0608(WAPSPRITE *spr);                                                                  /* 2:0608 */
int sub_2_0740(WAPSPRITE *spr);                                                                  /* 2:0740 */
int sub_2_0990(WAPSPRITE *spr);                                                                  /* 2:0990 */
int sub_2_0b0c(WAPSPRITE *spr);                                                                  /* 2:0b0c */
int sub_2_0d26(WAPSPRITE *spr);                                                                  /* 2:0d26 */
int sub_2_10d8(WAPSPRITE *spr);                                                                  /* 2:10d8 */
int sub_2_1352(WAPSPRITE *spr);                                                                  /* 2:1352 */
int sub_2_15d4(WAPSPRITE *spr);                                                                  /* 2:15d4 */
int sub_2_16d0(WAPSPRITE *spr);                                                                  /* 2:16d0 */
int sub_2_1954(WAPSPRITE *spr);                                                                  /* 2:1954 */
int sub_2_1c50(WAPSPRITE *spr);                                                                  /* 2:1c50 */
int sub_2_1e2c(WAPSPRITE *spr);                                                                  /* 2:1e2c */
int sub_2_1f0e(WAPSPRITE *spr);                                                                  /* 2:1f0e */
int sub_2_2126(WAPSPRITE *spr);                                                                  /* 2:2126 */
int sub_2_2240(WAPSPRITE *spr);                                                                  /* 2:2240 */
int sub_2_24e2(WAPSPRITE *spr);                                                                  /* 2:24e2 */
int sub_2_276e(WAPSPRITE *spr);                                                                  /* 2:276e */
int sub_2_2b2e(WAPSPRITE *spr);                                                                  /* 2:2b2e */
int sub_2_2d7a(WAPSPRITE *spr);                                                                  /* 2:2d7a */
int sub_2_2fb0(WAPSPRITE *spr);                                                                  /* 2:2fb0 */
int sub_2_3052(WAPSPRITE *spr);                                                                  /* 2:3052 */
int sub_2_30f0(WAPSPRITE *spr);                                                                  /* 2:30f0 */
int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);        /* 2:31a0 */
BOOL sub_2_32ac(HINSTANCE hInstance);                                                            /* 2:32ac */
BOOL sub_2_330a(HINSTANCE hInstance, int nCmdShow);                                              /* 2:330a */
LRESULT MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);                          /* 2:3698 */
BOOL DlgAbout(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                                /* 2:5294 */
BOOL DlgAboutMonolith(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                        /* 2:52c4 */
BOOL DlgQuickRef(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                             /* 2:53ec */
BOOL DlgSetAniSpeed(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                          /* 2:541c */
int16_t sub_2_5644(void);                                                                        /* 2:5644 */
int16_t sub_2_5796(int16_t ms);                                                                  /* 2:5796 */
int16_t sub_2_5828(const char *caption, const char *text);                                       /* 2:5828 */
void sub_2_584e(int16_t seconds);                                                                /* 2:584e */
void sub_2_587e(const char *text);                                                               /* 2:587e */
void sub_2_5894(const char *text);                                                               /* 2:5894 */
void sub_2_58e0(const char *text);                                                               /* 2:58e0 */
void sub_2_58f8(const char *text, int16_t value);                                                /* 2:58f8 */
void sub_2_5926(const char *text, uint32_t value);                                               /* 2:5926 */
int16_t sub_2_5956(const char *path);                                                            /* 2:5956 */
int16_t sub_2_597e(char *name, const char *ext);                                                 /* 2:597e */
int16_t sub_2_59fc(int16_t lo, int16_t hi);                                                      /* 2:59fc */
int16_t sub_2_5a18(int16_t percent);                                                             /* 2:5a18 */
int sub_2_5a34(WAPSPRITE *spr);                                                                  /* 2:5a34 */
int sub_2_5baa(WAPSPRITE *spr);                                                                  /* 2:5baa */
int sub_2_5ce0(WAPSPRITE *spr);                                                                  /* 2:5ce0 */
int sub_2_5e6a(WAPSPRITE *spr);                                                                  /* 2:5e6a */
int sub_2_5eac(WAPSPRITE *spr);                                                                  /* 2:5eac */
int sub_2_5f54(WAPSPRITE *spr);                                                                  /* 2:5f54 */
int sub_2_5fee(WAPSPRITE *spr);                                                                  /* 2:5fee */
int sub_2_6066(WAPSPRITE *spr);                                                                  /* 2:6066 */
int sub_2_62e4(WAPSPRITE *spr);                                                                  /* 2:62e4 */
int sub_2_633c(WAPSPRITE *spr);                                                                  /* 2:633c */
int sub_2_6394(WAPSPRITE *spr);                                                                  /* 2:6394 */
int sub_2_65b4(WAPSPRITE *spr);                                                                  /* 2:65b4 */
int sub_2_6602(WAPSPRITE *spr);                                                                  /* 2:6602 */
int sub_2_6666(WAPSPRITE *spr);                                                                  /* 2:6666 */
int sub_2_67cc(WAPSPRITE *spr);                                                                  /* 2:67cc */
int sub_2_6866(WAPSPRITE *spr);                                                                  /* 2:6866 */
int sub_2_690c(WAPSPRITE *spr);                                                                  /* 2:690c */
int sub_2_6ab8(WAPSPRITE *spr);                                                                  /* 2:6ab8 */
int sub_2_6bc4(WAPSPRITE *spr);                                                                  /* 2:6bc4 */
int sub_2_742e(WAPSPRITE *spr);                                                                  /* 2:742e */
int sub_2_74ba(WAPSPRITE *spr);                                                                  /* 2:74ba */
int sub_2_7572(WAPSPRITE *spr);                                                                  /* 2:7572 */
int sub_2_7722(WAPSPRITE *spr);                                                                  /* 2:7722 */
int sub_2_78f8(WAPSPRITE *spr);                                                                  /* 2:78f8 */
int sub_2_7bf0(WAPSPRITE *player);                                                               /* 2:7bf0 */
int sub_2_8056(WAPSPRITE *spr);                                                                  /* 2:8056 */
void sub_2_80de(HINSTANCE inst, HWND hwnd);                                                      /* 2:80de */
void sub_2_82f0(void);                                                                           /* 2:82f0 */
void sub_2_8426(void);                                                                           /* 2:8426 */
void sub_2_8476(const char *path);                                                               /* 2:8476 */
void sub_2_850c(const char *path);                                                               /* 2:850c */
void sub_2_852a(int16_t n);                                                                      /* 2:852a */
void sub_2_8658(int16_t n);                                                                      /* 2:8658 */
void sub_2_8700(void);                                                                           /* 2:8700 */
void sub_2_871c(int16_t active);                                                                 /* 2:871c */
void sub_2_8740(void);                                                                           /* 2:8740 */
void sub_2_8772(int16_t usewavemix);                                                             /* 2:8772 */

#endif
