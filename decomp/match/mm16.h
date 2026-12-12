/* mm16.h: the game's and the engine's functions and the game's globals with 16-bit types, for
 * the matching build. Written by decomp/tools/gen_mm16.py from src/wap/wap.h, src/game/game.h
 * and src/game/data.h: do not edit. Medium model: functions are far, data near; pointers to the
 * engine's records are far. */
#ifndef MM16_H
#define MM16_H

#include "wap16.h"

/* WaveMix (WAVEMIX.DLL) */
typedef HANDLE HWAVEMIX;
typedef struct MIXWAVE MIXWAVE, FAR *LPMIXWAVE;
typedef struct { WORD wSize; HWAVEMIX hMixSession; int iChannel; LPMIXWAVE lpMixWave;
                 HWND hWndNotify; DWORD dwFlags; WORD wLoops; } MIXPLAYPARAMS;

HWAVEMIX FAR PASCAL WaveMixInit(void);
UINT FAR PASCAL WaveMixActivate(HWAVEMIX mix, BOOL activate);
LPMIXWAVE FAR PASCAL WaveMixOpenWave(HWAVEMIX mix, LPCSTR name, HINSTANCE inst, DWORD flags);
UINT FAR PASCAL WaveMixOpenChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT FAR PASCAL WaveMixPlay(MIXPLAYPARAMS FAR *params);
UINT FAR PASCAL WaveMixFlushChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT FAR PASCAL WaveMixCloseChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT FAR PASCAL WaveMixFreeWave(HWAVEMIX mix, LPMIXWAVE wave);
UINT FAR PASCAL WaveMixCloseSession(HWAVEMIX mix);
void FAR PASCAL WaveMixPump(void);
#define WMIX_QUEUEWAVE 0x00
#define WMIX_CLEARQUEUE 0x01
#define WMIX_USELRUCHANNEL 0x02
#define WMIX_HIGHPRIORITY 0x04
#define WMIX_WAIT 0x08
#define WMIX_ALL 0x0001
#define WMIX_NOREMIX 0x0002
#define WMIX_OPENSINGLE 0
#define WMIX_OPENALL 1
#define WMIX_OPENCOUNT 2
#define WMIX_FILE 0x0001
#define WMIX_RESOURCE 0x0002
#define WMIX_MEMORY 0x0004

/* the timer in MICRO1.DLL */
BOOL FAR PASCAL TIMER_INIT(UINT ms, UINT msg, HWND hwnd);
void FAR PASCAL TIMER_DONE(void);
UINT FAR PASCAL TIMER_GETMIN(void);
/* GTIMER.DLL */
BOOL FAR PASCAL TIMER_EXIST(void);

#define TBL_END ((int)0xDCBA)

/* the engine */
BOOL WAP_InitPages(WAP FAR *w, RECT rc, HDC hdc, int arg);                                           /* 1:0000 */
BOOL WAP_ShowPage(WAP FAR *w, unsigned page);                                                        /* 1:0346 */
BOOL WAP_CopyPage(WAP FAR *w, unsigned from, unsigned to);                                           /* 1:03f0 */
BOOL WAP_ShowFrame(WAP FAR *w);                                                                      /* 1:0602 */
BOOL WAP_LoadPage(WAP FAR *w, LPCSTR name, int page);                                                /* 1:0780 */
BOOL WAP_WipePage(WAP FAR *w, int page, int effect);                                                 /* 1:0a48 */
BOOL WAP_SetWipe(WAP FAR *w, int effect);                                                            /* 1:11a6 */
BOOL WAP_InitPats(WAP FAR *w, unsigned arg);                                                         /* 1:11c8 */
WAPPAT FAR *WAP_AddPat(WAP FAR *w, unsigned x, unsigned y, int image, int frame);                    /* 1:1226 */
unsigned WAP_DrawPats(WAP FAR *w);                                                                   /* 1:12b4 */
BOOL WAP_DrawPatNoClip(WAP FAR *w, WAPPAT FAR *pat);                                                 /* 1:1336 */
int WAP_DrawPat(WAP FAR *w, WAPPAT FAR *spr);                                                        /* 1:179a */
int WAP_ShowPats(WAP FAR *w);                                                                        /* 1:3c74 */
int WAP_InitImages(WAP FAR *w, int limit);                                                           /* 1:3d26 */
int WAP_ReadImage(WAP FAR *w, LPCSTR file, unsigned index, unsigned slot);                           /* 1:3d7c */
int WAP_LoadImage(WAP FAR *w, LPCSTR file);                                                          /* 1:4108 */
int WAP_InitSprites(WAP FAR *w, unsigned n2, unsigned n1, unsigned n3, unsigned n4, unsigned n5, unsigned n6, unsigned n7, int f85ca); /* 1:416e */
WAPSPRITE FAR *WAP_AddSprite(WAP FAR *w, SPRITEPROC proc, int f02, int cls);                         /* 1:432e */
int WAP_DelSprites(WAP FAR *w, unsigned cls);                                                        /* 1:4522 */
int WAP_DelSprite(WAP FAR *w, WAPSPRITE FAR *spr);                                                   /* 1:475e */
WAPSPRITE FAR *WAP_RandomSprite(WAP FAR *w, int key);                                                /* 1:4816 */
int WAP_MoveSprites(WAP FAR *w);                                                                     /* 1:48fe */
int WAP_DrawSprites(WAP FAR *w);                                                                     /* 1:4968 */
int WAP_DrawSpriteNoClip(WAP FAR *w, WAPSPRITE FAR *spr);                                            /* 1:49e4 */
int WAP_DrawSprite(WAP FAR *w, WAPSPRITE FAR *spr);                                                  /* 1:4cd8 */
int WAP_ShowSprites(WAP FAR *w);                                                                     /* 1:70c8 */
int WAP_ForgetSprites(WAP FAR *w);                                                                   /* 1:748a */
int WAP_CheckCollisions(WAP FAR *w);                                                                 /* 1:75ae */
BOOL WAP_InitRooms(WAP FAR *w, int arg);                                                             /* 1:82c4 */
unsigned WAP_LoadRooms(WAP FAR *w, LPCSTR path);                                                     /* 1:8314 */
BOOL WAP_SetObjectProc(WAP FAR *w, SPRITEPROC proc, unsigned type);                                  /* 1:86d6 */
WAPSPRITE FAR *WAP_SpawnObject(WAP FAR *w, unsigned n);                                              /* 1:8716 */
int WAP_SpawnRoomObjects(WAP FAR *w);                                                                /* 1:89e2 */
BOOL WAP_StoreObject(WAP FAR *w, WAPSPRITE FAR *spr);                                                /* 1:8a4e */
int WAP_StoreAllObjects(WAP FAR *w);                                                                 /* 1:8bac */
BOOL WAP_SetRoom(WAP FAR *w, unsigned r);                                                            /* 1:8bfc */
BOOL WAP_ChangeRoom(WAP FAR *w, unsigned r);                                                         /* 1:8e04 */
BOOL WAP_DrawRoomLayer(WAP FAR *w, unsigned r);                                                      /* 1:9084 */
int WAP_GetRoomUp(WAP FAR *w);                                                                       /* 1:9222 */
int WAP_GetRoomDown(WAP FAR *w);                                                                     /* 1:9256 */
int WAP_GetRoomRight(WAP FAR *w);                                                                    /* 1:928a */
int WAP_GetRoomLeft(WAP FAR *w);                                                                     /* 1:92be */
int WAP_MoveInRoom(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y);                                    /* 1:92f2 */
BOOL WAP_LadderAt(WAP FAR *w, int x, int y, int FAR *outx);                                          /* 1:9886 */
BOOL WAP_OnFloor(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy);                       /* 1:9990 */
unsigned WAP_GetTile(WAP FAR *w, int tx, int ty);                                                    /* 1:9d7e */
BOOL WAP_SetTile(WAP FAR *w, int tx, int ty, unsigned value);                                        /* 1:9dea */
BOOL WAP_DrawUnderTile(WAP FAR *w, int tx, int ty);                                                  /* 1:9ede */
void WAP_TileRect(WAP FAR *w, int x, int y, const RECT FAR *tilerect, RECT FAR *out);                /* 1:9fc6 */
BOOL WAP_HitWallRight(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx);                  /* 1:a056 */
BOOL WAP_HitWallLeft(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outx);                   /* 1:a1dc */
BOOL WAP_HitCeiling(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy);                    /* 1:a35e */
BOOL WAP_ClimbUp(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy);                       /* 1:a580 */
BOOL WAP_ClimbDown(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy);                     /* 1:a8b0 */
BOOL WAP_OnPlatform(WAP FAR *w, WAPSPRITE FAR *spr, int x, int y, int FAR *outy);                    /* 1:ab3e */
BOOL WAP_InitPal(WAP FAR *w, int arg);                                                               /* 1:ad2a */
BOOL WAP_LoadPal(WAP FAR *w, LPCSTR path);                                                           /* 1:adbc */
BOOL WAP_RealizePal(WAP FAR *w);                                                                     /* 1:aeb0 */
BOOL WAP_RestorePal(WAP FAR *w);                                                                     /* 1:af24 */
BOOL WAP_Remap16(WAP FAR *w);                                                                        /* 1:af8e */
BOOL WAP_IdentityPal(WAP FAR *w);                                                                    /* 1:b1d4 */
BOOL WAP_RemapImages(WAP FAR *w);                                                                    /* 1:b3cc */
BOOL WAP_RemapPage(WAP FAR *w, int page);                                                            /* 1:b52e */
BOOL WAP_RemapPages(WAP FAR *w);                                                                     /* 1:b6a4 */
BOOL Save_CreateFile(const char *name);                                                              /* 1:b91e */
BOOL Save_ReadFile(const char *name);                                                                /* 1:b980 */
BOOL Save_WriteFile(const char *name);                                                               /* 1:b9d2 */
int Save_AskSaveSlot(HWND hwnd, HINSTANCE inst);                                                     /* 1:ba16 */
int Save_AskRestoreSlot(HWND hwnd, HINSTANCE inst);                                                  /* 1:ba58 */
BOOL FAR PASCAL DlgSaveGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                       /* 1:bac0 */
BOOL FAR PASCAL DlgRestoreGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                    /* 1:bba0 */
BOOL Save_StoreSlot(int slot);                                                                       /* 1:bc38 */
BOOL Save_LoadSlot(int slot);                                                                        /* 1:bc9e */
void Music_Init(HINSTANCE inst, HWND hwnd);                                                          /* 1:bd72 */
void Music_Done(void);                                                                               /* 1:bda0 */
void Music_Play(const char *file);                                                                   /* 1:bdbe */
void Music_Stop(void);                                                                               /* 1:be46 */
void Music_Replay(void);                                                                             /* 1:be64 */
void Music_Pause(void);                                                                              /* 1:bee0 */
void Music_Resume(void);                                                                             /* 1:bf0a */
BOOL WAP_MergeRects(const int FAR *a, unsigned ka, const int FAR *b, unsigned kb, int dx, int dy, int FAR *out); /* 2:a220 */
BOOL WAP_LoadPageRLE(WAP FAR *w, HFILE f, const BITMAPINFOHEADER FAR *bih, int page);                /* 2:a30c */
WAP FAR *WAP_Init(HWND hwnd, int arg);                                                               /* 2:a602 */
void WAP_Done(WAP FAR *w);                                                                           /* 2:a77a */

/* the game */
int WalkerProc(WAPSPRITE FAR *spr);                                                                  /* 2:0000 */
int ShotStraightProc(WAPSPRITE FAR *spr);                                                            /* 2:0122 */
int ShotArcProc(WAPSPRITE FAR *spr);                                                                 /* 2:0230 */
int ShotBobProc(WAPSPRITE FAR *spr);                                                                 /* 2:0336 */
int ShotVectorProc(WAPSPRITE FAR *spr);                                                              /* 2:03dc */
int EnemyHurtProc(WAPSPRITE FAR *spr);                                                               /* 2:043e */
int BossHurtProc(WAPSPRITE FAR *spr);                                                                /* 2:04bc */
int PuffProc(WAPSPRITE FAR *spr);                                                                    /* 2:0540 */
int SmallPuffProc(WAPSPRITE FAR *spr);                                                               /* 2:05aa */
int EnemyDieProc(WAPSPRITE FAR *spr);                                                                /* 2:0608 */
int BossDieProc(WAPSPRITE FAR *spr);                                                                 /* 2:0740 */
int FlyerDieProc(WAPSPRITE FAR *spr);                                                                /* 2:0990 */
int FloorGunnerProc(WAPSPRITE FAR *spr);                                                             /* 2:0b0c */
int OpenerAimProc(WAPSPRITE FAR *spr);                                                               /* 2:0d26 */
int PatrolShooterProc(WAPSPRITE FAR *spr);                                                           /* 2:10d8 */
int WanderShooterProc(WAPSPRITE FAR *spr);                                                           /* 2:1352 */
int FlyerProc(WAPSPRITE FAR *spr);                                                                   /* 2:15d4 */
int HomingMissileProc(WAPSPRITE FAR *spr);                                                           /* 2:16d0 */
int JumpBossProc(WAPSPRITE FAR *spr);                                                                /* 2:1954 */
int ThrowerProc(WAPSPRITE FAR *spr);                                                                 /* 2:1c50 */
int FastWalkerProc(WAPSPRITE FAR *spr);                                                              /* 2:1e2c */
int OpenerDiagProc(WAPSPRITE FAR *spr);                                                              /* 2:1f0e */
int MagnetProc(WAPSPRITE FAR *spr);                                                                  /* 2:2126 */
int FlyInShooterProc(WAPSPRITE FAR *spr);                                                            /* 2:2240 */
int StretcherProc(WAPSPRITE FAR *spr);                                                               /* 2:24e2 */
int DrifterProc(WAPSPRITE FAR *spr);                                                                 /* 2:276e */
int PatrolBossProc(WAPSPRITE FAR *spr);                                                              /* 2:2b2e */
int VehicleProc(WAPSPRITE FAR *spr);                                                                 /* 2:2d7a */
int MirrorXYProc(WAPSPRITE FAR *spr);                                                                /* 2:2fb0 */
int MirrorXProc(WAPSPRITE FAR *spr);                                                                 /* 2:3052 */
int MirrorYProc(WAPSPRITE FAR *spr);                                                                 /* 2:30f0 */
int FAR PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow); /* 2:31a0 */
BOOL InitApplication(HINSTANCE hInstance);                                                           /* 2:32ac */
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow);                                                /* 2:330a */
LONG FAR PASCAL MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);                      /* 2:3698 */
BOOL FAR PASCAL DlgAbout(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                         /* 2:5294 */
BOOL FAR PASCAL DlgAboutMonolith(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                 /* 2:52c4 */
BOOL FAR PASCAL DlgQuickRef(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                      /* 2:53ec */
BOOL FAR PASCAL DlgSetAniSpeed(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);                   /* 2:541c */
int Sys_GetMachineInfo(void);                                                                        /* 2:5644 */
int Timer_Set(int ms);                                                                               /* 2:5796 */
int Util_AskYesNo(const char *caption, const char *text);                                            /* 2:5828 */
void Util_Wait(int seconds);                                                                         /* 2:584e */
void Util_InfoBox(const char *text);                                                                 /* 2:587e */
void Util_DebugText(const char *text);                                                               /* 2:5894 */
void Util_ErrorBox(const char *text);                                                                /* 2:58e0 */
void Util_DebugInt(const char *text, int value);                                                     /* 2:58f8 */
void Util_DebugLong(const char *text, DWORD value);                                                  /* 2:5926 */
int Util_FileExists(const char *path);                                                               /* 2:5956 */
int Util_ReplaceExt(char *name, const char *ext);                                                    /* 2:597e */
int Rand_Range(int lo, int hi);                                                                      /* 2:59fc */
int Rand_Chance(int percent);                                                                        /* 2:5a18 */
int PlatformProc(WAPSPRITE FAR *spr);                                                                /* 2:5a34 */
int PlatformStopProc(WAPSPRITE FAR *spr);                                                            /* 2:5baa */
int PlatformRideProc(WAPSPRITE FAR *spr);                                                            /* 2:5ce0 */
int PowerUpProc(WAPSPRITE FAR *spr);                                                                 /* 2:5e6a */
int PowerUpTouchProc(WAPSPRITE FAR *spr);                                                            /* 2:5eac */
int EnergyBarProc(WAPSPRITE FAR *spr);                                                               /* 2:5f54 */
int TeleporterProc(WAPSPRITE FAR *spr);                                                              /* 2:5fee */
int TeleporterTouchProc(WAPSPRITE FAR *spr);                                                         /* 2:6066 */
int EnergyItemProc(WAPSPRITE FAR *spr);                                                              /* 2:62e4 */
int EnergyItemTouchProc(WAPSPRITE FAR *spr);                                                         /* 2:633c */
int SpringboardProc(WAPSPRITE FAR *spr);                                                             /* 2:6394 */
int SaveDiskProc(WAPSPRITE FAR *spr);                                                                /* 2:65b4 */
int SaveDiskTouchProc(WAPSPRITE FAR *spr);                                                           /* 2:6602 */
int FlipTileProc(WAPSPRITE FAR *spr);                                                                /* 2:6666 */
int TileFlickerProc(WAPSPRITE FAR *spr);                                                             /* 2:67cc */
int DemoDecorProc(WAPSPRITE FAR *spr);                                                               /* 2:6866 */
int GameEndProc(WAPSPRITE FAR *spr);                                                                 /* 2:690c */
int PlayerInit(WAPSPRITE FAR *spr);                                                                  /* 2:6ab8 */
int PlayerProc(WAPSPRITE FAR *spr);                                                                  /* 2:6bc4 */
int PlayerShotProc(WAPSPRITE FAR *spr);                                                              /* 2:742e */
int PlayerHurtProc(WAPSPRITE FAR *spr);                                                              /* 2:74ba */
int PlayerDieProc(WAPSPRITE FAR *spr);                                                               /* 2:7572 */
int DemoPlayerProc(WAPSPRITE FAR *spr);                                                              /* 2:7722 */
int HomingShotProc(WAPSPRITE FAR *spr);                                                              /* 2:78f8 */
int PlayerFire(WAPSPRITE FAR *player);                                                               /* 2:7bf0 */
int PlayerShotHitProc(WAPSPRITE FAR *spr);                                                           /* 2:8056 */
void Sound_Init(HINSTANCE inst, HWND hwnd);                                                          /* 2:80de */
void Sound_Done(void);                                                                               /* 2:82f0 */
void Sound_FreeFiles(void);                                                                          /* 2:8426 */
void Sound_PlayFile(const char *path);                                                               /* 2:8476 */
void Sound_PlayFileSnd(const char *path);                                                            /* 2:850c */
void Sound_Play(int n);                                                                              /* 2:852a */
void Sound_PlayAlways(int n);                                                                        /* 2:8658 */
void Sound_Pump(void);                                                                               /* 2:8700 */
void Sound_Activate(int active);                                                                     /* 2:871c */
void Sound_Stop(void);                                                                               /* 2:8740 */
void Sound_SetWaveMix(int usewavemix);                                                               /* 2:8772 */

/* the game's globals */
extern int g_musicOn;
extern int g_midiDevice;
extern int g_musicPauseCount;
extern HINSTANCE g_musicInst;
extern HWND g_musicWnd;
extern int g_bossFallSteps[21];
extern int g_bossJumpSteps[21];
extern int g_bobShotSteps[18];
extern int g_arcShotSteps[9];
extern int g_puffFrames[30];
extern int g_shotFallSteps[30];
extern int g_stretchDelays[21];
extern int g_stretchSteps[21];
extern int g_quitting;
extern int g_busy;
extern int g_paused;
extern int g_menuOpen;
extern int g_suspended;
extern int g_skipFrames;
extern int g_skipFrameToggle;
extern int g_fancyWipes;
extern int g_cheatMode;
extern int g_remapPal;
extern int g_energyBar;
extern int g_longJump;
extern int g_soundDevice;
extern int g_titleMusicCount;
extern int g_inactive;
extern int g_dllTimerOn;
extern int g_winTimerOn;
extern unsigned g_timerMs;
extern int g_dllTimerOk;
extern int g_aboutEggCount;
extern int g_longJumpCount;
extern int g_2b2;
extern int g_2b4;
extern int g_numRuns;
extern int g_newNumRuns;
extern unsigned g_keyLeft;
extern unsigned g_keyRight;
extern unsigned g_keyUp;
extern unsigned g_keyDown;
extern unsigned g_keyJump;
extern unsigned g_keyFire;
extern unsigned g_keyFire2;
extern int g_jumpLatch;
extern int g_fireLatch;
extern int g_fireLatch2;
extern int g_stillFrames;
extern int g_debugDelay;
extern int g_2da;
extern unsigned g_vehicleImage;
extern int g_vehiclePasses;
extern int g_inGame;
extern int g_musicPokesEnding;
extern int g_demoRunning;
extern int g_titleShowing;
extern int g_noGame;
extern int g_powerUp;
extern int g_powerUpFrames;
extern int g_rasterCaps;
extern int g_paletteDevice;
extern int g_aboutProgCount;
extern int g_aboutMusicCount;
extern int g_springFrames[16];
extern int g_blockOnFrames[17];
extern int g_blockOffFrames[17];
extern int g_monolithFrames[27];
extern int g_decorFrames[12];
extern int g_endingAnim[178];
extern int g_walkSpeed;
extern int g_climbSpeed;
extern int g_playerJumpSteps[6];
extern int g_playerFallSteps[8];
extern int g_walkFrames[32];
extern int g_climbUpFrames[16];
extern int g_climbDownFrames[16];
extern int g_hurtFrames[12];
extern int g_deathFallSteps[30];
extern int g_shotDropSteps[24];
extern int g_soundOn;
extern int g_useWaveMix;
extern int g_waveMixOn;
extern int g_waveDevice;
extern int g_waveMixActive;
extern HWAVEMIX g_waveMix;
extern int g_extraWaveCount;
extern HINSTANCE g_soundInst;
extern HWND g_soundWnd;
extern MIXPLAYPARAMS g_mixPlayParams;
extern LPMIXWAVE g_effectWaves[24];
extern char g_winDirPath[128];
extern HWND g_mainWnd;
extern int g_titleCountdown;
extern char g_iniBuf[512];
extern char g_winDrive[6];
extern int g_15d2;
extern int g_15d4;
extern HDC g_wndDC;
extern UINT g_timerId;
extern char g_winDir[128];
extern char g_modulePath[128];
extern char g_exeExt[6];
extern char g_exeDir[128];
extern int g_titleStage;
extern RECT g_viewRect;
extern void FAR *g_waveData[24];
extern int g_planes;
extern int g_realMode;
extern int g_screenHeight;
extern char g_exeName[15];
extern char g_exeDrive[5];
extern char g_iniPath[128];
extern int g_1988;
extern HACCEL g_accel;
extern BYTE g_gsfImage[3862];
extern char g_waveMixIniPath[250];
extern int g_invulnFrames;
extern int g_demoCountdown;
extern int g_numColours;
extern WAP FAR *g_wap;
extern WAPSPRITE FAR *g_player;
extern int g_jumpLength;
extern int g_saveSlot;
extern int g_29be;
extern char g_musicFile[256];
extern int g_win310;
extern HGLOBAL g_waveRes[24];
extern int g_screenWidth;
extern HINSTANCE g_instance;
extern int g_2b7e;
extern int g_titlePage;
extern int g_charWidth;
extern WAPSPRITE FAR *g_endingSprite;
extern int g_moveY;
extern int g_moveX;
extern int g_textHeight;
extern int g_bitsPixel;
extern LPMIXWAVE g_extraWaves[256];

#endif
