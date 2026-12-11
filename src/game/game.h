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
#define IDM_DBG_SLOWER 802        /* not in the shareware menu: frame delay g_debugDelay + 1 */
#define IDM_DBG_FASTER 803        /* not in the shareware menu: frame delay g_debugDelay - 1 */
#define IDM_DBG_NORMAL 804        /* not in the shareware menu: frame delay g_debugDelay = 1 */
#define IDM_DBG_FASTEST 805       /* not in the shareware menu: frame delay g_debugDelay = 0 */
#define IDM_PAUSE 806             /* Ctrl+P */
#define IDM_SKIPFRAMES 810        /* Ctrl+K */
#define IDM_SOUNDS 823            /* Ctrl+S */
#define IDM_RESTART 827           /* Ctrl+R */
#define IDM_REFRESH 829           /* Ctrl+F */
#define IDM_FANCYWIPES 830        /* Ctrl+W */
#define IDM_ABOUTMICROMAN 831
#define IDM_ABOUTPROGRAMMER 832
#define IDM_CHEAT1 833            /* key 1: power-up 1 (with the cheat mode, g_cheatMode) */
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
int WalkerProc(WAPSPRITE *spr);                                                                  /* 2:0000 */
int ShotStraightProc(WAPSPRITE *spr);                                                                  /* 2:0122 */
int ShotArcProc(WAPSPRITE *spr);                                                                  /* 2:0230 */
int ShotBobProc(WAPSPRITE *spr);                                                                  /* 2:0336 */
int ShotVectorProc(WAPSPRITE *spr);                                                                  /* 2:03dc */
int EnemyHurtProc(WAPSPRITE *spr);                                                                  /* 2:043e */
int BossHurtProc(WAPSPRITE *spr);                                                                  /* 2:04bc */
int PuffProc(WAPSPRITE *spr);                                                                  /* 2:0540 */
int SmallPuffProc(WAPSPRITE *spr);                                                                  /* 2:05aa */
int EnemyDieProc(WAPSPRITE *spr);                                                                  /* 2:0608 */
int BossDieProc(WAPSPRITE *spr);                                                                  /* 2:0740 */
int FlyerDieProc(WAPSPRITE *spr);                                                                  /* 2:0990 */
int FloorGunnerProc(WAPSPRITE *spr);                                                                  /* 2:0b0c */
int OpenerAimProc(WAPSPRITE *spr);                                                                  /* 2:0d26 */
int PatrolShooterProc(WAPSPRITE *spr);                                                                  /* 2:10d8 */
int WanderShooterProc(WAPSPRITE *spr);                                                                  /* 2:1352 */
int FlyerProc(WAPSPRITE *spr);                                                                  /* 2:15d4 */
int HomingMissileProc(WAPSPRITE *spr);                                                                  /* 2:16d0 */
int JumpBossProc(WAPSPRITE *spr);                                                                  /* 2:1954 */
int ThrowerProc(WAPSPRITE *spr);                                                                  /* 2:1c50 */
int FastWalkerProc(WAPSPRITE *spr);                                                                  /* 2:1e2c */
int OpenerDiagProc(WAPSPRITE *spr);                                                                  /* 2:1f0e */
int MagnetProc(WAPSPRITE *spr);                                                                  /* 2:2126 */
int FlyInShooterProc(WAPSPRITE *spr);                                                                  /* 2:2240 */
int StretcherProc(WAPSPRITE *spr);                                                                  /* 2:24e2 */
int DrifterProc(WAPSPRITE *spr);                                                                  /* 2:276e */
int PatrolBossProc(WAPSPRITE *spr);                                                                  /* 2:2b2e */
int VehicleProc(WAPSPRITE *spr);                                                                  /* 2:2d7a */
int MirrorXYProc(WAPSPRITE *spr);                                                                  /* 2:2fb0 */
int MirrorXProc(WAPSPRITE *spr);                                                                  /* 2:3052 */
int MirrorYProc(WAPSPRITE *spr);                                                                  /* 2:30f0 */
int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);        /* 2:31a0 */
BOOL InitApplication(HINSTANCE hInstance);                                                            /* 2:32ac */
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow);                                              /* 2:330a */
LRESULT MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);                          /* 2:3698 */
BOOL DlgAbout(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                                /* 2:5294 */
BOOL DlgAboutMonolith(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                        /* 2:52c4 */
BOOL DlgQuickRef(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                             /* 2:53ec */
BOOL DlgSetAniSpeed(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                          /* 2:541c */
int16_t Sys_GetMachineInfo(void);                                                                        /* 2:5644 */
int16_t Timer_Set(int16_t ms);                                                                  /* 2:5796 */
int16_t Util_AskYesNo(const char *caption, const char *text);                                       /* 2:5828 */
void Util_Wait(int16_t seconds);                                                                /* 2:584e */
void Util_InfoBox(const char *text);                                                               /* 2:587e */
void Util_DebugText(const char *text);                                                               /* 2:5894 */
void Util_ErrorBox(const char *text);                                                               /* 2:58e0 */
void Util_DebugInt(const char *text, int16_t value);                                                /* 2:58f8 */
void Util_DebugLong(const char *text, uint32_t value);                                               /* 2:5926 */
int16_t Util_FileExists(const char *path);                                                            /* 2:5956 */
int16_t Util_ReplaceExt(char *name, const char *ext);                                                 /* 2:597e */
int16_t Rand_Range(int16_t lo, int16_t hi);                                                      /* 2:59fc */
int16_t Rand_Chance(int16_t percent);                                                             /* 2:5a18 */
int PlatformProc(WAPSPRITE *spr);                                                                  /* 2:5a34 */
int PlatformStopProc(WAPSPRITE *spr);                                                                  /* 2:5baa */
int PlatformRideProc(WAPSPRITE *spr);                                                                  /* 2:5ce0 */
int PowerUpProc(WAPSPRITE *spr);                                                                  /* 2:5e6a */
int PowerUpTouchProc(WAPSPRITE *spr);                                                                  /* 2:5eac */
int EnergyBarProc(WAPSPRITE *spr);                                                                  /* 2:5f54 */
int TeleporterProc(WAPSPRITE *spr);                                                                  /* 2:5fee */
int TeleporterTouchProc(WAPSPRITE *spr);                                                                  /* 2:6066 */
int EnergyItemProc(WAPSPRITE *spr);                                                                  /* 2:62e4 */
int EnergyItemTouchProc(WAPSPRITE *spr);                                                                  /* 2:633c */
int SpringboardProc(WAPSPRITE *spr);                                                                  /* 2:6394 */
int SaveDiskProc(WAPSPRITE *spr);                                                                  /* 2:65b4 */
int SaveDiskTouchProc(WAPSPRITE *spr);                                                                  /* 2:6602 */
int FlipTileProc(WAPSPRITE *spr);                                                                  /* 2:6666 */
int TileFlickerProc(WAPSPRITE *spr);                                                                  /* 2:67cc */
int DemoDecorProc(WAPSPRITE *spr);                                                                  /* 2:6866 */
int GameEndProc(WAPSPRITE *spr);                                                                  /* 2:690c */
int PlayerInit(WAPSPRITE *spr);                                                                  /* 2:6ab8 */
int PlayerProc(WAPSPRITE *spr);                                                                  /* 2:6bc4 */
int PlayerShotProc(WAPSPRITE *spr);                                                                  /* 2:742e */
int PlayerHurtProc(WAPSPRITE *spr);                                                                  /* 2:74ba */
int PlayerDieProc(WAPSPRITE *spr);                                                                  /* 2:7572 */
int DemoPlayerProc(WAPSPRITE *spr);                                                                  /* 2:7722 */
int HomingShotProc(WAPSPRITE *spr);                                                                  /* 2:78f8 */
int PlayerFire(WAPSPRITE *player);                                                               /* 2:7bf0 */
int PlayerShotHitProc(WAPSPRITE *spr);                                                                  /* 2:8056 */
void Sound_Init(HINSTANCE inst, HWND hwnd);                                                      /* 2:80de */
void Sound_Done(void);                                                                           /* 2:82f0 */
void Sound_FreeFiles(void);                                                                           /* 2:8426 */
void Sound_PlayFile(const char *path);                                                               /* 2:8476 */
void Sound_PlayFileSnd(const char *path);                                                               /* 2:850c */
void Sound_Play(int16_t n);                                                                      /* 2:852a */
void Sound_PlayAlways(int16_t n);                                                                      /* 2:8658 */
void Sound_Pump(void);                                                                           /* 2:8700 */
void Sound_Activate(int16_t active);                                                                 /* 2:871c */
void Sound_Stop(void);                                                                           /* 2:8740 */
void Sound_SetWaveMix(int16_t usewavemix);                                                             /* 2:8772 */

#endif
