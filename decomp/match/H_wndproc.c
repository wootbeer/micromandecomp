/* H_wndproc.c: the window procedure and the dialogs (matching build). See src/game/H_wndproc.c. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* These five flags are unsigned in the original, not int as mm16.h has them: MSC 8 shares a zero
 * register (and keeps the source order of constant stores) only between globals of the same type,
 * and MainWndProc's runs of stores (New Game, Restart, the demo's start and end, the title's
 * restart) only come out right with these types. The names are swapped out of mm16.h's way.
 * (I_player's stores to the same flags match only as int: the real cause is still open.) */
#define g_demoRunning g_demoRunning_int
#define g_titleShowing g_titleShowing_int
#define g_noGame g_noGame_int
#define g_musicPokesEnding g_musicPokesEnding_int
#define g_inGame g_inGame_int
#include "mm16.h"
#undef g_demoRunning
#undef g_titleShowing
#undef g_noGame
#undef g_musicPokesEnding
#undef g_inGame
extern unsigned g_demoRunning;
extern unsigned g_titleShowing;
extern unsigned g_noGame;
extern unsigned g_musicPokesEnding;
extern unsigned g_inGame;
#include <mmsystem.h>

#define IDM_ABOUTMUSIC 105
#define IDM_MIXEFFECTS 106
#define IDM_QUICKREF 304
#define IDM_END 417
#define IDM_NEW 505
#define IDM_EXIT 510
#define IDM_ABOUTWAP 512
#define IDM_DBG_SLOWER 802
#define IDM_DBG_FASTER 803
#define IDM_DBG_NORMAL 804
#define IDM_DBG_FASTEST 805
#define IDM_PAUSE 806
#define IDM_SKIPFRAMES 810
#define IDM_SOUNDS 823
#define IDM_RESTART 827
#define IDM_REFRESH 829
#define IDM_FANCYWIPES 830
#define IDM_ABOUTMICROMAN 831
#define IDM_ABOUTPROGRAMMER 832
#define IDM_CHEAT1 833
#define IDM_CHEAT3 834
#define IDM_CHEAT4 835
#define IDM_CHEAT5 836
#define IDM_CHEAT2 837
#define IDM_GAMESTARTED 838
#define IDM_GAMESTOPPED 839
#define IDM_ENERGYBAR 840
#define IDM_ENGINE 841
#define IDM_REGISTER 842
#define IDM_NOTHING 843
#define IDM_GAMEEND 844
#define IDM_STORY 845
#define IDM_CHEAT6 846
#define IDM_MUSIC 942
#define IDM_SETSPEED 943
#define IDM_SAVEPICKUP 1311
#define IDM_RESTORE 1312
#define IDM_SAVE 1313
#define IDM_NEWFEATURES 1314
#define IDM_MONOLITH 1490
#define IDC_FASTEST 805
#define IDC_FASTER 803
#define IDC_FAST 1300
#define IDC_MEDIUM 1304
#define IDC_SLOW 1301
#define IDC_SLOWER 802
#define IDC_SLOWEST 1305
#define IDC_DEFAULT 1306
#define IDC_MONOLITHTEXT 401
#define IDM_828 828


/* 2:3698 */
LONG FAR PASCAL MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    FARPROC proc;
    POINT pt;
    PAINTSTRUCT ps;
    HMENU menu;
    UINT speed;
    BOOL ok;
    int slot;

    switch (msg) {
    case WM_CREATE:
        g_mainWnd = hwnd;
        Sound_Init(g_instance, hwnd);           /* sound effects */
        Music_Init(g_instance, hwnd);           /* music */
        if (g_newNumRuns <= 0) {                   /* the first run of this version */
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "NEWFEATURES", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
        }
        if (g_newNumRuns > 40) {                   /* the shareware nag */
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "REGISTRATION", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
        }
        SetFocus(hwnd);
        GetCursorPos(&pt);
        srand((unsigned)GetTickCount());
        srand(pt.x);
        srand(pt.y);
        ShowWindow(hwnd, SW_SHOWNORMAL);
        g_accel = LoadAccelerators(g_instance, "MainAcc");

        /* the view: 512 x 320 at (15, 15) in the window */
        g_viewRect.right = 526;
        g_viewRect.left = 15;
        g_viewRect.top = 15;
        g_viewRect.bottom = 334;
        g_wndDC = GetDC(hwnd);

        g_wap = WAP_Init(hwnd, 0);
        if (g_wap == NULL)
            MessageBox(0, "WAP_Init() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitImages(g_wap, 0))
            MessageBox(0, "WAP_InitImages() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPages(g_wap, g_viewRect, g_wndDC, 0))
            MessageBox(0, "WAP_InitPages() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPats(g_wap, 0))
            MessageBox(0, "WAP_InitPats() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitRooms(g_wap, 0))
            MessageBox(0, "WAP_InitRooms() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitSprites(g_wap, 3, 1, 6, 15, 6, 5, 2, 0))
            MessageBox(0, "WAP_InitSprites() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPal(g_wap, 0))
            MessageBox(0, "WAP_InitPal() failed...", "MicroMan", MB_ICONASTERISK);
        WAP_LoadPal(g_wap, "micro1.img");   /* the palette */
        if (!WAP_LoadPage(g_wap, "micro1.pg1", 2))
            MessageBox(0, "WAP_LoadPage() failed...", "MicroMan", MB_ICONASTERISK);
        if (g_numColours == 256 && g_paletteDevice != 0) {
            if (g_fancyWipes)
                WAP_WipePage(g_wap, 2, 99);
            else
                WAP_WipePage(g_wap, 2, 0);
        }
        if (!WAP_LoadPage(g_wap, "micro1.pg2", 1))
            MessageBox(0, "WAP_LoadPage() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_LoadImage(g_wap, "micro1.img"))
            MessageBox(0, "WAP_LoadImage() failed...", "MicroMan", MB_ICONASTERISK);
        if (g_numColours == 256 && g_paletteDevice != 0 && g_remapPal != 0) {    /* RemapPal */
            WAP_IdentityPal(g_wap);
            WAP_RemapImages(g_wap);
            WAP_RemapPages(g_wap);
            WAP_RealizePal(g_wap);
            WAP_ShowPage(g_wap, 2);
        } else {
            WAP_Remap16(g_wap);
            WAP_RemapImages(g_wap);
            WAP_RemapPages(g_wap);
            if (g_fancyWipes)
                WAP_WipePage(g_wap, 2, 99);
            else
                WAP_WipePage(g_wap, 2, 0);
        }
        if (!WAP_LoadRooms(g_wap, "micro1.rmp"))
            MessageBox(0, "WAP_LoadRooms() failed...", "MicroMan", MB_ICONASTERISK);
        g_wap->room = 0;

        /* the behaviour of each kind of sprite the rooms can place */
        WAP_SetObjectProc(g_wap, WalkerProc, 1);
        WAP_SetObjectProc(g_wap, MirrorXYProc, 2);
        WAP_SetObjectProc(g_wap, PlatformProc, 3);
        WAP_SetObjectProc(g_wap, MirrorXProc, 4);
        WAP_SetObjectProc(g_wap, MirrorYProc, 5);
        WAP_SetObjectProc(g_wap, FlipTileProc, 6);
        WAP_SetObjectProc(g_wap, FloorGunnerProc, 7);
        WAP_SetObjectProc(g_wap, OpenerAimProc, 8);
        WAP_SetObjectProc(g_wap, PatrolShooterProc, 9);
        WAP_SetObjectProc(g_wap, WanderShooterProc, 10);
        WAP_SetObjectProc(g_wap, FlyerProc, 11);
        WAP_SetObjectProc(g_wap, JumpBossProc, 12);
        WAP_SetObjectProc(g_wap, PowerUpProc, 13);
        WAP_SetObjectProc(g_wap, TeleporterProc, 14);
        WAP_SetObjectProc(g_wap, PlatformStopProc, 15);
        WAP_SetObjectProc(g_wap, PlatformRideProc, 16);
        WAP_SetObjectProc(g_wap, ThrowerProc, 17);
        WAP_SetObjectProc(g_wap, FastWalkerProc, 18);
        WAP_SetObjectProc(g_wap, OpenerDiagProc, 19);
        WAP_SetObjectProc(g_wap, MagnetProc, 20);
        WAP_SetObjectProc(g_wap, FlyInShooterProc, 21);
        WAP_SetObjectProc(g_wap, StretcherProc, 22);
        WAP_SetObjectProc(g_wap, EnergyItemProc, 23);
        WAP_SetObjectProc(g_wap, DrifterProc, 24);
        WAP_SetObjectProc(g_wap, SpringboardProc, 25);
        WAP_SetObjectProc(g_wap, PatrolBossProc, 26);
        WAP_SetObjectProc(g_wap, SaveDiskProc, 27);

        /* the timer: MICRO1.DLL's when it can tick at 25 ms or less, else a 55 ms SetTimer */
        if (TIMER_EXIST() && (int)TIMER_GETMIN() <= 25)
            g_dllTimerOk = 1;
        else
            g_dllTimerOk = 0;
        if (!g_dllTimerOk) {
            menu = GetMenu(hwnd);
            if (menu) {
                EnableMenuItem(menu, IDM_SETSPEED, MF_GRAYED);
                DrawMenuBar(hwnd);
            }
        }
        speed = g_timerMs;
        if (g_dllTimerOk && speed != 55) {
            if (g_winTimerOn) {
                KillTimer(g_mainWnd, g_timerId);
                g_winTimerOn = 0;
            }
            if (g_dllTimerOn)
                TIMER_DONE();
            ok = TIMER_INIT(speed, 3, g_mainWnd);
            g_dllTimerOn = 1;
            if (ok)
                goto timer_set;
        }
        if (g_dllTimerOn) {
            TIMER_DONE();
            g_dllTimerOn = 0;
        }
        if (!g_winTimerOn) {
            g_timerId = SetTimer(g_mainWnd, 1, 55, NULL);
            g_winTimerOn = 1;
        }
    timer_set:
        g_timerMs = speed;

        if (g_newNumRuns <= 0)
            SendMessage(hwnd, WM_COMMAND, IDM_SETSPEED, 0);

        /* the title: page 2 first, shown for longer the faster the timer */
        g_titleStage = 1;
        g_titleCountdown = 35;
        if (g_timerMs < 55)
            g_titleCountdown = 55;
        if (g_timerMs < 45)
            g_titleCountdown += 20;
        if (g_timerMs < 35)
            g_titleCountdown += 20;
        g_titlePage = 2;
        g_titleShowing = 1;
        if (!Save_ReadFile("micro1.gsf"))      /* no saved games file yet: make one */
            Save_CreateFile("micro1.gsf");
        SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
        GetAsyncKeyState(VK_SPACE);
        g_titleMusicCount = 0;
        g_numRuns++;
        g_newNumRuns++;
        break;

    case WM_DESTROY:
        g_quitting = 1;
        PostQuitMessage(0);
        break;

    case WM_ACTIVATE:
        if (g_wap == NULL)
            break;
        if (wParam == 0) {                  /* deactivated: silence */
            g_inactive = 1;
            Sound_Activate(0);
            Music_Pause();
        } else if (g_inactive) {
            g_inactive = 0;
            Sound_Activate(1);
            SetFocus(hwnd);
            Music_Resume();
        }
        break;

    case WM_PAINT:
        g_busy = 1;
        g_wndDC = BeginPaint(hwnd, &ps);     /* the paint DC is kept, after EndPaint: as the original */
        EndPaint(hwnd, &ps);
        if (g_wap == NULL || g_quitting)
            break;                          /* leaves g_busy set, as the original */
        WAP_RealizePal(g_wap);
        /* Still differs (15 bytes): the original keeps the second WAP_WipePage call and jumps into
         * it from the first ("push 99; jmp; push 0; push page..."), as in WM_CREATE; here the two
         * tails both end in the jump to frame_done and the compiler keeps the first. No source form
         * tried (ternary, goto, labels, do/while, return/break mixes) gives the original. */
        if (g_titleShowing) {                        /* the title */
            if (g_fancyWipes)
                WAP_WipePage(g_wap, g_titlePage, 99);
            else
                WAP_WipePage(g_wap, g_titlePage, 0);
        } else {
            WAP_SetRoom(g_wap, g_wap->room);
            WAP_DrawSprites(g_wap);
            WAP_ShowFrame(g_wap);
        }
        goto frame_done;                    /* the end of WM_TIMER: the original jumps there */

    case WM_CLOSE:
        g_suspended = 1;
        g_quitting = 1;
        if (g_winTimerOn)
            KillTimer(g_mainWnd, g_timerId);
        if (g_dllTimerOn)
            TIMER_DONE();
        WAP_RestorePal(g_wap);
        WAP_Done(g_wap);
        ReleaseDC(g_mainWnd, g_wndDC);
        g_wap = NULL;
        Sound_Done();
        Music_Done();
        sprintf(g_iniBuf, "%i", g_skipFrames);
        WritePrivateProfileString("Speed", "SkipFrames", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_timerMs);
        WritePrivateProfileString("Speed", "Timer", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_soundOn);
        WritePrivateProfileString("Sound", "SoundOn", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_musicOn);
        WritePrivateProfileString("Sound", "Music", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_useWaveMix);
        WritePrivateProfileString("Sound", "UseWaveMix", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_fancyWipes);
        WritePrivateProfileString("Display", "FancyWipes", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_energyBar);
        WritePrivateProfileString("Display", "EnergyBar", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_remapPal);
        WritePrivateProfileString("Display", "RemapPal", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_numRuns);
        WritePrivateProfileString("Use", "NumRuns", g_iniBuf, g_iniPath);
        sprintf(g_iniBuf, "%i", g_newNumRuns);
        WritePrivateProfileString("Use", "NewNumRuns", g_iniBuf, g_iniPath);
        WritePrivateProfileString(NULL, NULL, NULL, g_iniPath);   /* flush */
        DestroyWindow(g_mainWnd);
        break;

    case WM_QUERYOPEN:
        g_suspended = 0;
        Sound_Activate(1);
        Music_Resume();
        g_stillFrames = 0;
        g_busy = 1;
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {          /* the boss key */
            SendMessage(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
            break;
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_COMMAND:
        switch (wParam) {
        case IDM_ABOUTMUSIC:
            if (g_aboutEggCount > 6) {
                SendMessage(hwnd, WM_COMMAND, IDM_MONOLITH, 0);
                break;
            }
            g_suspended = 1;
            Sound_Activate(0);
            if (g_aboutMusicCount++ > 0)
                Sound_PlayAlways(23);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "ABOUTMUSIC", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            Sound_Activate(1);
            g_aboutEggCount++;
            g_suspended = 0;
            break;

        case IDM_MIXEFFECTS:
            if (!g_soundDevice)
                break;
            Sound_SetWaveMix(g_useWaveMix == 0);
            if (g_useWaveMix)
                CheckMenuItem(GetMenu(hwnd), IDM_MIXEFFECTS, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_MIXEFFECTS, MF_UNCHECKED);
            break;

        case IDM_QUICKREF:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgQuickRef, g_instance);
            DialogBox(g_instance, "QUICKREF", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_END:
            if (g_noGame)
                break;
            g_paused = 1;
            if (MessageBox(g_mainWnd, "End current game, are you sure?", "End Game",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                ok = FALSE;
            else
                ok = TRUE;
            if (!ok) {
                g_paused = 0;
                break;
            }
            g_paused = 0;
            g_player->proc = PlayerDieProc;       /* the player's next behaviour: game over */
            SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
            break;

        case IDM_NEW:
            g_paused = 1;
            if (!g_noGame) {
                if (MessageBox(g_mainWnd, "End current game, are you sure?", "New Game",
                                MB_YESNO | MB_ICONQUESTION) != IDYES)
                ok = FALSE;
            else
                ok = TRUE;
                if (!ok) {
                    g_paused = 0;
                    break;
                }
            }
            Music_Stop();
            g_paused = 0;
            Sound_FreeFiles();
            Sound_Play(1);
            WAP_DelSprites(g_wap, 99);
            WAP_DelSprites(g_wap, 7);
            WAP_RealizePal(g_wap);
            if (!WAP_LoadRooms(g_wap, "micro1.rmp"))
                MessageBox(0, "WAP_LoadRooms() failed...", "MicroMan", MB_ICONASTERISK);
            Sound_Pump();
            WAP_SetRoom(g_wap, 1);
            Sound_Pump();
            WAP_SpawnRoomObjects(g_wap);
            if (WAP_AddSprite(g_wap, PlayerProc, 4, 1) == NULL)
                MessageBox(0, "WAP_AddSprite(Player) failed...", "MicroMan", MB_ICONASTERISK);
            WAP_AddSprite(g_wap, EnergyBarProc, 1, 7);
            if (g_fancyWipes)
                WAP_SetWipe(g_wap, 99);
            Sound_Pump();
            SendMessage(hwnd, WM_COMMAND, IDM_GAMESTARTED, 0);
            Sound_Pump();
            g_inGame = 1;
            g_demoRunning = 0;
            g_titleShowing = 0;
            g_noGame = 0;
            g_titleMusicCount = 2;
            g_busy = 0;
            break;

        case IDM_EXIT:
            g_suspended = 1;
            if (MessageBox(g_mainWnd, "Exit MicroMan, are you sure?", "Exit",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                ok = FALSE;
            else
                ok = TRUE;
            if (!ok) {
                g_suspended = 0;
                break;
            }
            g_suspended = 0;
            g_quitting = 1;
            PostMessage(g_mainWnd, WM_CLOSE, 0, 0);
            break;

        case IDM_ABOUTWAP:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "ABOUTWAP", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_DBG_SLOWER:
            if (g_debugDelay < 500)
                g_debugDelay++;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_FASTER:
            if (g_debugDelay > 1)
                g_debugDelay--;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_NORMAL:
            g_debugDelay = 1;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_FASTEST:
            g_debugDelay = 0;
            g_2da = 1;
            g_2b2 = g_2b4;
            break;

        case IDM_PAUSE:
            if (g_noGame)
                break;
            g_stillFrames = 0;
            g_paused ^= 1;
            if (g_paused)
                CheckMenuItem(GetMenu(hwnd), IDM_PAUSE, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_PAUSE, MF_UNCHECKED);
            break;

        case IDM_SKIPFRAMES:
            g_skipFrames ^= 1;
            if (g_skipFrames)
                CheckMenuItem(GetMenu(hwnd), IDM_SKIPFRAMES, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_SKIPFRAMES, MF_UNCHECKED);
            break;

        case IDM_SOUNDS:
            if (!g_soundDevice)
                break;
            g_soundOn ^= 1;
            if (g_soundOn)
                CheckMenuItem(GetMenu(hwnd), IDM_SOUNDS, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_SOUNDS, MF_UNCHECKED);
            break;

        case IDM_RESTART:
            if (g_noGame)
                break;
            g_paused = 1;
            if (MessageBox(g_mainWnd, "Restart MicroMan, are you sure?", "Restart MicroMan",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                ok = FALSE;
            else
                ok = TRUE;
            if (!ok) {
                g_paused = 0;
                break;
            }
            Music_Stop();
            g_inGame = 0;
            g_demoRunning = 0;
            g_titleShowing = 1;
            g_noGame = 1;
            g_titleStage = -1;                    /* the next tick restarts the title */
            g_paused = 0;
            g_busy = 0;
            g_vehiclePasses = 0;
            break;

        case IDM_REFRESH:
            g_paused = 1;
            InvalidateRect(hwnd, NULL, TRUE);
            SendMessage(hwnd, WM_PAINT, 0, 0);
            g_stillFrames = 0;
            g_paused = 0;
            break;

        case IDM_FANCYWIPES:
            g_fancyWipes ^= 1;
            if (g_fancyWipes)
                CheckMenuItem(GetMenu(hwnd), IDM_FANCYWIPES, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_FANCYWIPES, MF_UNCHECKED);
            break;

        case IDM_ABOUTMICROMAN:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "ABOUTMICROMAN", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_ABOUTPROGRAMMER:
            if (g_aboutEggCount > 6) {
                /* About Music or About Programmer chosen more than 6 times */
                SendMessage(hwnd, WM_COMMAND, IDM_MONOLITH, 0);
                break;
            }
            g_suspended = 1;
            Sound_Activate(0);
            if (g_aboutProgCount++ > 0)
                Sound_PlayAlways(17);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "ABOUTPROGRAMMER", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            Sound_Activate(1);                  /* no sndPlaySound(NULL) here, unlike About Music */
            g_aboutEggCount++;
            g_suspended = 0;
            break;

        /* the cheat keys: only with the cheat mode on (g_cheatMode) and in a game */
        case IDM_CHEAT1:
            if (!g_cheatMode || g_noGame)
                break;
            g_powerUp = 1;
            g_powerUpFrames = 950;
            Sound_Play(5);
            break;

        case IDM_CHEAT3:
            if (!g_cheatMode || g_noGame)
                break;
            g_powerUp = 3;
            g_powerUpFrames = 950;
            Sound_Play(7);
            break;

        case IDM_CHEAT4:
            if (!g_cheatMode || g_noGame)
                break;
            g_powerUpFrames = 950;
            g_powerUp = 4;
            Sound_Play(8);
            break;

        case IDM_CHEAT5:
            if (!g_cheatMode || g_noGame)
                break;
            g_powerUp = 5;
            g_powerUpFrames = 950;
            g_player->flags |= 0x10;
            g_player->draw_flags |= 0x80;
            g_invulnFrames = g_powerUpFrames;
            Sound_Play(9);
            break;

        case IDM_CHEAT2:
            if (!g_cheatMode || g_noGame)
                break;
            g_powerUpFrames = 950;
            g_powerUp = 2;
            g_jumpLength = 0x26;
            Sound_Play(6);
            break;

        case IDM_GAMESTARTED:
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_SLOWER, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_FASTER, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_NORMAL, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_FASTEST, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_PAUSE, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_END, MF_ENABLED);
            EnableMenuItem(GetMenu(hwnd), IDM_RESTART, MF_ENABLED);
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            g_stillFrames = 0;
            Music_Play("micro1.m02");       /* the game music */
            break;

        case IDM_GAMESTOPPED:
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_SLOWER, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_FASTER, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_NORMAL, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_DBG_FASTEST, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_PAUSE, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_END, MF_GRAYED);
            EnableMenuItem(GetMenu(hwnd), IDM_RESTART, MF_GRAYED);
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            g_stillFrames = 0;
            if (!g_titleShowing)
                Music_Stop();
            break;

        case IDM_ENERGYBAR:
            g_energyBar ^= 1;
            if (g_energyBar)
                CheckMenuItem(GetMenu(hwnd), IDM_ENERGYBAR, MF_CHECKED);
            else
                CheckMenuItem(GetMenu(hwnd), IDM_ENERGYBAR, MF_UNCHECKED);
            break;

        case IDM_ENGINE:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "SOURCECODE", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_REGISTER:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "REGISTRATION", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_GAMEEND:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "GAMEEND", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "REGISTRATION", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_titleMusicCount = 2;
            g_suspended = 0;
            break;

        case IDM_STORY:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "STORY", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            g_suspended = 0;
            break;

        case IDM_CHEAT6:
            if (!g_cheatMode || g_noGame)
                break;
            g_player->energy = 10;
            Sound_Play(13);
            break;

        case IDM_MUSIC:
            /* Ctrl+M is also Enter: Enter itself does not toggle the music */
            if ((unsigned)GetAsyncKeyState(VK_RETURN) & 0x8001)
                break;
            g_musicOn ^= 1;
            if (g_musicOn) {
                CheckMenuItem(GetMenu(hwnd), IDM_MUSIC, MF_CHECKED);
                if (!g_noGame)
                    Music_Play("micro1.m02");
            } else {
                CheckMenuItem(GetMenu(hwnd), IDM_MUSIC, MF_UNCHECKED);
                Music_Stop();
            }
            break;

        case IDM_SETSPEED:
            if (!g_dllTimerOk)
                break;
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgSetAniSpeed, g_instance);
            DialogBox(g_instance, "SETANISPEED", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_SAVEPICKUP:
            if (!g_inGame)
                break;
            g_suspended = 1;
            slot = Save_AskSaveSlot(hwnd, g_instance);            /* pick a slot */
            if (slot > 0 && Save_StoreSlot(slot))
                Save_WriteFile("micro1.gsf");
            g_suspended = 0;
            break;

        case IDM_RESTORE:
            g_suspended = 1;
            slot = Save_AskRestoreSlot(hwnd, g_instance);            /* pick a slot */
            if (slot > 0) {
                if (g_noGame) {                /* from the title: start a game first */
                    WAP_DelSprites(g_wap, 99);
                    WAP_DelSprites(g_wap, 7);
                    WAP_RealizePal(g_wap);
                    WAP_LoadRooms(g_wap, "micro1.rmp");
                    g_player = WAP_AddSprite(g_wap, PlayerProc, 4, 1);
                    if (g_player == NULL)
                        MessageBox(0, "WAP_AddSprite(Player) failed...", "MicroMan",
                                   MB_ICONASTERISK);
                    WAP_AddSprite(g_wap, EnergyBarProc, 1, 7);
                    PlayerProc(g_player);
                    SendMessage(hwnd, WM_COMMAND, IDM_GAMESTARTED, 0);
                    g_inGame = 1;
                    g_demoRunning = 0;
                    g_titleShowing = 0;
                    g_noGame = 0;
                    g_busy = 0;
                } else {
                    WAP_LoadRooms(g_wap, "micro1.rmp");
                }
                Save_LoadSlot(slot);
            }
            g_suspended = 0;
            break;

        case IDM_SAVE:
            MessageBox(g_mainWnd, "To save your game, MicroMan needs to pickup a 'save-game-disk' icon.",
                       "Save Game", MB_OK);
            break;

        case IDM_NEWFEATURES:
            g_suspended = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_instance);
            DialogBox(g_instance, "NEWFEATURES", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_suspended = 0;
            break;

        case IDM_MONOLITH:
            g_suspended = 1;
            Sound_Activate(0);
            proc = MakeProcInstance((FARPROC)DlgAboutMonolith, g_instance);
            DialogBox(g_instance, "ABOUTMONOLITH", g_mainWnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            Sound_Activate(1);
            if (g_aboutEggCount++ > 20)
                g_aboutEggCount = 0;
            g_suspended = 0;
            break;
        }
        /* every command, handled or not, then goes to DefWindowProc */
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_SYSCOMMAND:
        if (wParam == SC_MINIMIZE) {
            g_suspended = 1;                      /* stays set until the window is restored */
            Sound_Activate(0);
            Music_Pause();
        } else if (wParam == SC_MAXIMIZE) {
            SetFocus(hwnd);
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_TIMER:
        Sound_Pump();                       /* WaveMixPump */
        if (g_wap == NULL || g_suspended || g_menuOpen || g_inactive || g_busy || g_paused)
            break;

        if (g_titleShowing) {
            /* the title: pages 2 and 1 in turn, then the demo */
            if (g_titleStage == -1) {             /* (re)start the title */
                GetAsyncKeyState(VK_SPACE);
                WAP_DelSprites(g_wap, 99);
                WAP_DelSprites(g_wap, 7);
                g_stillFrames = 0;
                g_wap->room = 0;
                SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
                g_jumpLength = 7;
                g_powerUp = 0;
                g_musicPokesEnding = 0;
                g_titleStage = 1;
                g_titleCountdown = 80;
                if (g_timerMs < 55)
                    g_titleCountdown = 100;
                if (g_timerMs < 45)
                    g_titleCountdown += 20;
                if (g_timerMs < 35)
                    g_titleCountdown += 20;
                g_titlePage = 2;
                WAP_LoadPage(g_wap, "micro1.pg1", 2);
                WAP_RemapPage(g_wap, 2);
                Sound_FreeFiles();
                if (g_fancyWipes)
                    WAP_WipePage(g_wap, 2, 99);
                else
                    WAP_WipePage(g_wap, 2, 0);
                Sound_Pump();
                WAP_LoadPage(g_wap, "micro1.pg2", 1);
                WAP_RemapPage(g_wap, 1);
                if (g_titleMusicCount == 2) {           /* the title music every third time */
                    Music_Play("micro1.m01");
                    g_titleMusicCount = 0;
                } else {
                    g_titleMusicCount++;
                }
                Sound_PlayFile("micro1.wav");
            }
            if (--g_titleCountdown > 0)
                break;
            if (++g_titleStage > 3) {
                /* the demo (the ending room with its creatures) */
                g_demoRunning = 1;
                g_titleShowing = 0;
                g_wap->room = 0;
                WAP_DelSprites(g_wap, 99);
                WAP_DelSprites(g_wap, 7);
                WAP_RealizePal(g_wap);
                WAP_SetRoom(g_wap, 75);
                WAP_AddSprite(g_wap, DemoPlayerProc, 4, 1);
                WAP_AddSprite(g_wap, VehicleProc, 4, 3);
                WAP_AddSprite(g_wap, DemoDecorProc, 4, 3);
                if (g_fancyWipes)
                    WAP_SetWipe(g_wap, 99);
                WAP_ShowFrame(g_wap);
                g_demoCountdown = 624;
                g_vehiclePasses = 0;
                break;
            }
            g_titlePage = (g_titlePage == 1) ? 2 : 1;
            if (g_fancyWipes)
                WAP_WipePage(g_wap, g_titlePage, 99);
            else
                WAP_WipePage(g_wap, g_titlePage, 0);
            g_titleCountdown = 60;
            if (g_timerMs < 55)
                g_titleCountdown = 80;
            if (g_timerMs < 45)
                g_titleCountdown += 20;
            if (g_timerMs < 35)
                g_titleCountdown += 20;
            if (g_titlePage == 1)
                g_titleCountdown += 100;
            break;
        }

        if (g_demoRunning) {
            /* the demo: runs until something sets g_vehiclePasses, then back to the title */
            if (g_busy)
                break;
            g_busy = 1;
            g_demoCountdown--;
            if (g_vehiclePasses >= 1) {
                g_wap->room = 0;
                g_demoRunning = 0;
                g_musicPokesEnding = 0;
                g_titleShowing = 1;
                g_titleStage = -1;
                goto frame_done;
            }
        } else {
            /* play: read the keys. Bit 0 (pressed since the last call) is dropped from the arrows;
             * jump, fire and Z must be let go before they work again */
            g_busy = 1;
            g_keyLeft = (unsigned)GetAsyncKeyState(VK_LEFT) & 0xfffe;
            g_keyRight = (unsigned)GetAsyncKeyState(VK_RIGHT) & 0xfffe;
            g_keyUp = (unsigned)GetAsyncKeyState(VK_UP) & 0xfffe;
            g_keyDown = (unsigned)GetAsyncKeyState(VK_DOWN) & 0xfffe;
            g_keyJump = (unsigned)GetAsyncKeyState(VK_SPACE) & 0x8000;
            if (g_jumpLatch && !g_keyJump)
                g_jumpLatch = 0;
            if (g_jumpLatch && g_keyJump)
                g_keyJump = 0;
            g_keyFire = (unsigned)GetAsyncKeyState(VK_INSERT);
            if (g_fireLatch && !g_keyFire)
                g_fireLatch = 0;
            if (g_fireLatch && g_keyFire)
                g_keyFire = 0;
            g_keyFire2 = (unsigned)GetAsyncKeyState('Z');
            if (g_fireLatch2 && !g_keyFire2)
                g_fireLatch2 = 0;
            if (g_fireLatch2 && g_keyFire2)
                g_keyFire2 = 0;
        }
        /* one frame: move the sprites, draw (every other frame with Skip Frames), the room */
        WAP_MoveSprites(g_wap);
        WAP_DrawPats(g_wap);
        if (!g_skipFrames || (g_skipFrameToggle ^= 1) == 0) {
            WAP_DrawSprites(g_wap);
            WAP_ShowFrame(g_wap);
        }
        WAP_CheckCollisions(g_wap);
    frame_done:
        g_busy = 0;
        break;

    case WM_MENUSELECT:
        if (LOWORD(lParam) == 0xffff && HIWORD(lParam) == 0)
            g_menuOpen = 0;                      /* the menu closed */
        else
            g_menuOpen = 1;
        break;

    case WM_PALETTECHANGED:
        if (!g_quitting && (HWND)wParam != hwnd)
            WAP_RealizePal(g_wap);
        break;

    case MM_MCINOTIFY:
        /* the music came to its end */
        if (g_musicOn && wParam == MCI_NOTIFY_SUCCESSFUL) {
            if (g_musicPokesEnding && g_endingSprite != NULL)
                g_endingSprite->f2a = 10;
            else if (g_demoRunning)
                g_demoCountdown = 10;
            else if (g_inGame)
                Music_Replay();               /* play it again */
        }
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

/* 2:5294 */
BOOL FAR PASCAL DlgAbout(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        return TRUE;
    case WM_COMMAND:
        if (wParam == IDOK || wParam == IDCANCEL) {
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}


/* 2:52c4 */
BOOL FAR PASCAL DlgAboutMonolith(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[128];

    switch (msg) {
    case WM_INITDIALOG:
        switch (rand() % 10) {
        case 0:
        case 1:
            strcpy(text, "The most creative group of people of our time...");
            break;
        case 2:
        case 3:
            strcpy(text, "They touched it");
            break;
        case 4:
        case 5:
            strcpy(text, "A collective intelligence");
            break;
        case 6:
        case 7:
            strcpy(text, "The only individuals to survive contact...");
            break;
        case 8:
        case 9:
            strcpy(text, "I wonder what it was like...");
            break;
        default:
            strcpy(text, "The most creative group of people of our time...");
            break;
        }
        Music_Stop();
        mciSendString("open MICRO1.M04 type sequencer alias midi", NULL, 0, 0);
        mciSendString("play midi from 0", NULL, 0, 0);
        SetDlgItemText(hDlg, IDC_MONOLITHTEXT, text);
        return TRUE;

    case WM_COMMAND:
        if (wParam == IDOK || wParam == IDCANCEL) {
            Music_Stop();
            SendMessage(g_mainWnd, WM_COMMAND, IDM_MUSIC, 0);
            SendMessage(g_mainWnd, WM_COMMAND, IDM_MUSIC, 0);
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        Music_Stop();
        SendMessage(g_mainWnd, WM_COMMAND, IDM_MUSIC, 0);
        SendMessage(g_mainWnd, WM_COMMAND, IDM_MUSIC, 0);
        EndDialog(hDlg, 0);
        return TRUE;
    }
    return FALSE;
}

/* 2:53ec */
BOOL FAR PASCAL DlgQuickRef(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        return TRUE;
    case WM_COMMAND:
        if (wParam == IDOK || wParam == IDCANCEL) {
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* 2:541c */
/* Still differs: the original keeps speed in si and ok in di throughout; here the compiler gives si
 * to ok and moves speed to the stack after the sixth button (enter 2,0 instead of push bp). The same
 * code in WM_CREATE does match. Not found: declaration order, register, int/UINT, block-scoped
 * locals, a separate local for WM_INITDIALOG, a goto form of the timer code. */
BOOL FAR PASCAL DlgSetAniSpeed(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UINT speed;
    BOOL ok;

    switch (msg) {
    case WM_INITDIALOG:
        speed = g_timerMs;
        CheckDlgButton(hDlg, IDC_FASTEST, speed == 25);
        CheckDlgButton(hDlg, IDC_FASTER, speed == 35);
        CheckDlgButton(hDlg, IDC_FAST, speed == 45);
        CheckDlgButton(hDlg, IDC_MEDIUM, speed == 55);
        CheckDlgButton(hDlg, IDC_SLOW, speed == 65);
        CheckDlgButton(hDlg, IDC_SLOWER, speed == 75);
        CheckDlgButton(hDlg, IDC_SLOWEST, speed == 85);
        return TRUE;

    case WM_COMMAND:
        if (wParam == IDOK) {
            speed = 55;
            if (IsDlgButtonChecked(hDlg, IDC_FASTEST))
                speed = 25;
            if (IsDlgButtonChecked(hDlg, IDC_FASTER))
                speed = 35;
            if (IsDlgButtonChecked(hDlg, IDC_FAST))
                speed = 45;
            if (IsDlgButtonChecked(hDlg, IDC_MEDIUM))
                speed = 55;
            if (IsDlgButtonChecked(hDlg, IDC_SLOW))
                speed = 65;
            if (IsDlgButtonChecked(hDlg, IDC_SLOWER))
                speed = 75;
            if (IsDlgButtonChecked(hDlg, IDC_SLOWEST))
                speed = 85;
            if (g_dllTimerOk && speed != 55) {
                if (g_winTimerOn) {
                    KillTimer(g_mainWnd, g_timerId);
                    g_winTimerOn = 0;
                }
                if (g_dllTimerOn)
                    TIMER_DONE();
                ok = TIMER_INIT(speed, 3, g_mainWnd);
                g_dllTimerOn = 1;
                if (ok) goto done;
            }
            {
                if (g_dllTimerOn) {
                    TIMER_DONE();
                    g_dllTimerOn = 0;
                }
                if (!g_winTimerOn) {
                    g_timerId = SetTimer(g_mainWnd, 1, 55, NULL);
                    g_winTimerOn = 1;
                }
            }
        done:
            g_timerMs = speed;
            EndDialog(hDlg, 0);
            return TRUE;
        }
        if (wParam == IDCANCEL) {
            EndDialog(hDlg, 0);
            return TRUE;
        }
        if (wParam == IDC_DEFAULT) {
            g_timerMs = 55;
            if (g_dllTimerOn) {
                TIMER_DONE();
                g_dllTimerOn = 0;
            }
            if (!g_winTimerOn) {
                g_timerId = SetTimer(g_mainWnd, 1, 55, NULL);
                g_winTimerOn = 1;
            }
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}
