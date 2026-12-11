/* H_wndproc.c: MicroMan's main window procedure and its dialog procedures (2:3698 to 2:5644).
 *
 * MainWndProc drives everything: WM_CREATE starts WAP and loads the game, WM_TIMER is the game's
 * clock (the title pages, the ending, and one frame of play per tick), WM_COMMAND is the menu and
 * the accelerators, WM_CLOSE writes the settings.
 */
#include <stdio.h>
#include <string.h>

#include "game.h"

#define SC_MINIMIZE 0xF020
#define SC_MAXIMIZE 0xF030

/* 2:3698 */
LRESULT MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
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
        g_13c6 = hwnd;
        sub_2_80de(g_2b7c, hwnd);           /* sound effects */
        sub_1_bd72(g_2b7c, hwnd);           /* music */
        if (g_2b8 <= 0) {                   /* the first run of this version */
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "NEWFEATURES", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
        }
        if (g_2b8 > 40) {                   /* the shareware nag */
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "REGISTRATION", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
        }
        SetFocus(hwnd);
        GetCursorPos(&pt);
        ms_srand((unsigned)GetTickCount());
        ms_srand((uint16_t)pt.x);
        ms_srand((uint16_t)pt.y);
        ShowWindow(hwnd, SW_SHOWNORMAL);
        g_198e = LoadAccelerators(g_2b7c, "MainAcc");

        /* the view: 512 x 320 at (15, 15) in the window */
        g_186c.left = 15;
        g_186c.top = 15;
        g_186c.right = 526;
        g_186c.bottom = 334;
        g_165a = GetDC(hwnd);

        g_29b2 = WAP_Init(hwnd, 0);
        if (g_29b2 == NULL)
            MessageBox(NULL, "WAP_Init() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitImages(g_29b2, 0))
            MessageBox(NULL, "WAP_InitImages() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPages(g_29b2, g_186c, g_165a, 0))
            MessageBox(NULL, "WAP_InitPages() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPats(g_29b2, 0))
            MessageBox(NULL, "WAP_InitPats() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitRooms(g_29b2, 0))
            MessageBox(NULL, "WAP_InitRooms() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitSprites(g_29b2, 3, 1, 6, 15, 6, 5, 2, 0))
            MessageBox(NULL, "WAP_InitSprites() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_InitPal(g_29b2, 0))
            MessageBox(NULL, "WAP_InitPal() failed...", "MicroMan", MB_ICONASTERISK);
        sub_1_adbc(g_29b2, "micro1.img");   /* the palette */
        if (!WAP_LoadPage(g_29b2, "micro1.pg1", 2))
            MessageBox(NULL, "WAP_LoadPage() failed...", "MicroMan", MB_ICONASTERISK);
        if (g_29b0 == 256 && g_302 != 0)
            sub_1_0a48(g_29b2, 2, g_28e ? 99 : 0);
        if (!WAP_LoadPage(g_29b2, "micro1.pg2", 1))
            MessageBox(NULL, "WAP_LoadPage() failed...", "MicroMan", MB_ICONASTERISK);
        if (!WAP_LoadImage(g_29b2, "micro1.img"))
            MessageBox(NULL, "WAP_LoadImage() failed...", "MicroMan", MB_ICONASTERISK);
        if (g_29b0 == 256 && g_302 != 0 && g_292 != 0) {    /* RemapPal */
            sub_1_b1d4(g_29b2);
            sub_1_b3cc(g_29b2);
            sub_1_b6a4(g_29b2);
            sub_1_aeb0(g_29b2);
            sub_1_0346(g_29b2, 2);
        } else {
            sub_1_af8e(g_29b2);
            sub_1_b3cc(g_29b2);
            sub_1_b6a4(g_29b2);
            sub_1_0a48(g_29b2, 2, g_28e ? 99 : 0);
        }
        if (!WAP_LoadRooms(g_29b2, "micro1.rmp"))
            MessageBox(NULL, "WAP_LoadRooms() failed...", "MicroMan", MB_ICONASTERISK);
        g_29b2->f4bba = 0;

        /* the behaviour of each kind of sprite the rooms can place */
        WAP_SetObjectProc(g_29b2, sub_2_0000, 1);
        WAP_SetObjectProc(g_29b2, sub_2_2fb0, 2);
        WAP_SetObjectProc(g_29b2, sub_2_5a34, 3);
        WAP_SetObjectProc(g_29b2, sub_2_3052, 4);
        WAP_SetObjectProc(g_29b2, sub_2_30f0, 5);
        WAP_SetObjectProc(g_29b2, sub_2_6666, 6);
        WAP_SetObjectProc(g_29b2, sub_2_0b0c, 7);
        WAP_SetObjectProc(g_29b2, sub_2_0d26, 8);
        WAP_SetObjectProc(g_29b2, sub_2_10d8, 9);
        WAP_SetObjectProc(g_29b2, sub_2_1352, 10);
        WAP_SetObjectProc(g_29b2, sub_2_15d4, 11);
        WAP_SetObjectProc(g_29b2, sub_2_1954, 12);
        WAP_SetObjectProc(g_29b2, sub_2_5e6a, 13);
        WAP_SetObjectProc(g_29b2, sub_2_5fee, 14);
        WAP_SetObjectProc(g_29b2, sub_2_5baa, 15);
        WAP_SetObjectProc(g_29b2, sub_2_5ce0, 16);
        WAP_SetObjectProc(g_29b2, sub_2_1c50, 17);
        WAP_SetObjectProc(g_29b2, sub_2_1e2c, 18);
        WAP_SetObjectProc(g_29b2, sub_2_1f0e, 19);
        WAP_SetObjectProc(g_29b2, sub_2_2126, 20);
        WAP_SetObjectProc(g_29b2, sub_2_2240, 21);
        WAP_SetObjectProc(g_29b2, sub_2_24e2, 22);
        WAP_SetObjectProc(g_29b2, sub_2_62e4, 23);
        WAP_SetObjectProc(g_29b2, sub_2_276e, 24);
        WAP_SetObjectProc(g_29b2, sub_2_6394, 25);
        WAP_SetObjectProc(g_29b2, sub_2_2b2e, 26);
        WAP_SetObjectProc(g_29b2, sub_2_65b4, 27);

        /* the timer: MICRO1.DLL's when it can tick at 25 ms or less, else a 55 ms SetTimer */
        if (TIMER_EXIST() && (int16_t)TIMER_GETMIN() <= 25)
            g_2a8 = 1;
        else
            g_2a8 = 0;
        if (!g_2a8) {
            menu = GetMenu(hwnd);
            if (menu) {
                EnableMenuItem(menu, IDM_SETSPEED, MF_GRAYED);
                DrawMenuBar(hwnd);
            }
        }
        speed = g_2a6;
        ok = FALSE;
        if (g_2a8 && speed != 55) {
            if (g_2a2) {
                KillTimer(g_13c6, g_16dc);
                g_2a2 = 0;
            }
            if (g_2a0)
                TIMER_DONE();
            ok = TIMER_INIT(speed, 3, g_13c6);
            g_2a0 = 1;
        }
        if (!ok) {
            if (g_2a0) {
                TIMER_DONE();
                g_2a0 = 0;
            }
            if (!g_2a2) {
                g_16dc = SetTimer(g_13c6, 1, 55, NULL);
                g_2a2 = 1;
            }
        }
        g_2a6 = speed;

        if (g_2b8 <= 0)
            SendMessage(hwnd, WM_COMMAND, IDM_SETSPEED, 0);

        /* the title: page 2 first, shown for longer the faster the timer */
        g_186a = 1;
        g_13c8 = 35;
        if (g_2a6 < 55)
            g_13c8 = 55;
        if (g_2a6 < 45)
            g_13c8 += 20;
        if (g_2a6 < 35)
            g_13c8 += 20;
        g_2b8c = 2;
        g_2e6 = 1;
        if (!sub_1_b980("micro1.gsf"))      /* no saved games file yet: make one */
            sub_1_b91e("micro1.gsf");
        SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
        GetAsyncKeyState(VK_SPACE);
        g_29a = 0;
        g_2b6++;
        g_2b8++;
        break;

    case WM_DESTROY:
        g_280 = 1;
        PostQuitMessage(0);
        break;

    case WM_ACTIVATE:
        if (g_29b2 == NULL)
            break;
        if (wParam == 0) {                  /* deactivated: silence */
            g_29e = 1;
            sub_2_871c(0);
            sub_1_bee0();
        } else if (g_29e) {
            g_29e = 0;
            sub_2_871c(1);
            SetFocus(hwnd);
            sub_1_bf0a();
        }
        break;

    case WM_PAINT:
        g_282 = 1;
        g_165a = BeginPaint(hwnd, &ps);     /* the paint DC is kept, after EndPaint: as the original */
        EndPaint(hwnd, &ps);
        if (g_29b2 == NULL || g_280)
            break;                          /* leaves g_282 set, as the original */
        sub_1_aeb0(g_29b2);
        if (g_2e6) {                        /* the title */
            sub_1_0a48(g_29b2, g_2b8c, g_28e ? 99 : 0);
        } else {
            WAP_SetRoom(g_29b2, g_29b2->f4bba);
            WAP_DrawSprites(g_29b2);
            sub_1_0602(g_29b2);
        }
        g_282 = 0;
        break;

    case WM_CLOSE:
        g_288 = 1;
        g_280 = 1;
        if (g_2a2)
            KillTimer(g_13c6, g_16dc);
        if (g_2a0)
            TIMER_DONE();
        sub_1_af24(g_29b2);
        sub_2_a77a(g_29b2);
        ReleaseDC(g_13c6, g_165a);
        g_29b2 = NULL;
        sub_2_82f0();
        sub_1_bda0();
        sprintf(g_13cc, "%i", g_28a);
        WritePrivateProfileString("Speed", "SkipFrames", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_2a6);
        WritePrivateProfileString("Speed", "Timer", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_d4c);
        WritePrivateProfileString("Sound", "SoundOn", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_3e);
        WritePrivateProfileString("Sound", "Music", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_d4e);
        WritePrivateProfileString("Sound", "UseWaveMix", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_28e);
        WritePrivateProfileString("Display", "FancyWipes", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_294);
        WritePrivateProfileString("Display", "EnergyBar", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_292);
        WritePrivateProfileString("Display", "RemapPal", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_2b6);
        WritePrivateProfileString("Use", "NumRuns", g_13cc, g_1900);
        sprintf(g_13cc, "%i", g_2b8);
        WritePrivateProfileString("Use", "NewNumRuns", g_13cc, g_1900);
        WritePrivateProfileString(NULL, NULL, NULL, g_1900);   /* flush */
        DestroyWindow(g_13c6);
        break;

    case WM_QUERYOPEN:
        g_288 = 0;
        sub_2_871c(1);
        sub_1_bf0a();
        g_2d6 = 0;
        g_282 = 1;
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
            if (g_2ae > 6)
                goto monolith;
            g_288 = 1;
            sub_2_871c(0);
            if (g_306++ > 0)
                sub_2_8658(23);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "ABOUTMUSIC", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            sub_2_871c(1);
            g_2ae++;
            g_288 = 0;
            break;

        case IDM_MIXEFFECTS:
            if (!g_298)
                break;
            sub_2_8772(g_d4e == 0);
            CheckMenuItem(GetMenu(hwnd), IDM_MIXEFFECTS, g_d4e ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_QUICKREF:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgQuickRef, g_2b7c);
            DialogBox(g_2b7c, "QUICKREF", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_END:
            if (g_2e8)
                break;
            g_284 = 1;
            ok = MessageBox(g_13c6, "End current game, are you sure?", "End Game",
                            MB_YESNO | MB_ICONQUESTION) == IDYES;
            if (!ok) {
                g_284 = 0;
                break;
            }
            g_284 = 0;
            g_29b6->fa2 = sub_2_7572;       /* the player's next behaviour: game over */
            SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
            break;

        case IDM_NEW:
            g_284 = 1;
            if (!g_2e8) {
                ok = MessageBox(g_13c6, "End current game, are you sure?", "New Game",
                                MB_YESNO | MB_ICONQUESTION) == IDYES;
                if (!ok) {
                    g_284 = 0;
                    break;
                }
            }
            sub_1_be46();
            g_284 = 0;
            sub_2_8426();
            sub_2_852a(1);
            WAP_DelSprites(g_29b2, 99);
            WAP_DelSprites(g_29b2, 7);
            sub_1_aeb0(g_29b2);
            if (!WAP_LoadRooms(g_29b2, "micro1.rmp"))
                MessageBox(NULL, "WAP_LoadRooms() failed...", "MicroMan", MB_ICONASTERISK);
            sub_2_8700();
            WAP_SetRoom(g_29b2, 1);
            sub_2_8700();
            WAP_SpawnRoomObjects(g_29b2);
            if (WAP_AddSprite(g_29b2, sub_2_6bc4, 4, 1) == NULL)
                MessageBox(NULL, "WAP_AddSprite(Player) failed...", "MicroMan", MB_ICONASTERISK);
            WAP_AddSprite(g_29b2, sub_2_5f54, 1, 7);
            if (g_28e)
                sub_1_11a6(g_29b2, 99);
            sub_2_8700();
            SendMessage(hwnd, WM_COMMAND, IDM_GAMESTARTED, 0);
            sub_2_8700();
            g_2e0 = 1;
            g_2e4 = 0;
            g_2e6 = 0;
            g_2e8 = 0;
            g_29a = 2;
            g_282 = 0;
            break;

        case IDM_EXIT:
            g_288 = 1;
            ok = MessageBox(g_13c6, "Exit MicroMan, are you sure?", "Exit",
                            MB_YESNO | MB_ICONQUESTION) == IDYES;
            if (!ok) {
                g_288 = 0;
                break;
            }
            g_288 = 0;
            g_280 = 1;
            PostMessage(g_13c6, WM_CLOSE, 0, 0);
            break;

        case IDM_ABOUTWAP:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "ABOUTWAP", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_DBG_SLOWER:
            if (g_2d8 < 500)
                g_2d8++;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_FASTER:
            if (g_2d8 > 1)
                g_2d8--;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_NORMAL:
            g_2d8 = 1;
            PostMessage(hwnd, WM_COMMAND, IDM_NOTHING, 0);
            break;

        case IDM_DBG_FASTEST:
            g_2d8 = 0;
            g_2da = 1;
            g_2b2 = g_2b4;
            break;

        case IDM_PAUSE:
            if (g_2e8)
                break;
            g_2d6 = 0;
            g_284 ^= 1;
            CheckMenuItem(GetMenu(hwnd), IDM_PAUSE, g_284 ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_SKIPFRAMES:
            g_28a ^= 1;
            CheckMenuItem(GetMenu(hwnd), IDM_SKIPFRAMES, g_28a ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_SOUNDS:
            if (!g_298)
                break;
            g_d4c ^= 1;
            CheckMenuItem(GetMenu(hwnd), IDM_SOUNDS, g_d4c ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_RESTART:
            if (g_2e8)
                break;
            g_284 = 1;
            ok = MessageBox(g_13c6, "Restart MicroMan, are you sure?", "Restart MicroMan",
                            MB_YESNO | MB_ICONQUESTION) == IDYES;
            if (!ok) {
                g_284 = 0;
                break;
            }
            sub_1_be46();
            g_2e0 = 0;
            g_2e4 = 0;
            g_2e6 = 1;
            g_2e8 = 1;
            g_186a = -1;                    /* the next tick restarts the title */
            g_284 = 0;
            g_282 = 0;
            g_2de = 0;
            break;

        case IDM_REFRESH:
            g_284 = 1;
            InvalidateRect(hwnd, NULL, TRUE);
            SendMessage(hwnd, WM_PAINT, 0, 0);
            g_2d6 = 0;
            g_284 = 0;
            break;

        case IDM_FANCYWIPES:
            g_28e ^= 1;
            CheckMenuItem(GetMenu(hwnd), IDM_FANCYWIPES, g_28e ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_ABOUTMICROMAN:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "ABOUTMICROMAN", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_ABOUTPROGRAMMER:
            if (g_2ae > 6)
                goto monolith;
            g_288 = 1;
            sub_2_871c(0);
            if (g_304++ > 0)
                sub_2_8658(17);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "ABOUTPROGRAMMER", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            sub_2_871c(1);                  /* no sndPlaySound(NULL) here, unlike About Music */
            g_2ae++;
            g_288 = 0;
            break;

        monolith:
            /* About Music or About Programmer chosen more than 6 times */
            SendMessage(hwnd, WM_COMMAND, IDM_MONOLITH, 0);
            break;

        /* the cheat keys: only with the cheat mode on (g_290) and in a game */
        case IDM_CHEAT1:
            if (!g_290 || g_2e8)
                break;
            g_2ea = 1;
            g_2ec = 950;
            sub_2_852a(5);
            break;

        case IDM_CHEAT3:
            if (!g_290 || g_2e8)
                break;
            g_2ea = 3;
            g_2ec = 950;
            sub_2_852a(7);
            break;

        case IDM_CHEAT4:
            if (!g_290 || g_2e8)
                break;
            g_2ec = 950;
            g_2ea = 4;
            sub_2_852a(8);
            break;

        case IDM_CHEAT5:
            if (!g_290 || g_2e8)
                break;
            g_2ea = 5;
            g_2ec = 950;
            g_29b6->f1c |= 0x10;
            g_29b6->f1e |= 0x80;
            g_29a6 = g_2ec;
            sub_2_852a(9);
            break;

        case IDM_CHEAT2:
            if (!g_290 || g_2e8)
                break;
            g_2ec = 950;
            g_2ea = 2;
            g_29ba = 0x26;
            sub_2_852a(6);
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
            g_2d6 = 0;
            sub_1_bdbe("micro1.m02");       /* the game music */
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
            g_2d6 = 0;
            if (!g_2e6)
                sub_1_be46();
            break;

        case IDM_ENERGYBAR:
            g_294 ^= 1;
            CheckMenuItem(GetMenu(hwnd), IDM_ENERGYBAR, g_294 ? MF_CHECKED : MF_UNCHECKED);
            break;

        case IDM_ENGINE:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "SOURCECODE", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_REGISTER:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "REGISTRATION", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_GAMEEND:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "GAMEEND", hwnd, (DLGPROC)proc);
            FreeProcInstance(proc);
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "REGISTRATION", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_29a = 2;
            g_288 = 0;
            break;

        case IDM_STORY:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "STORY", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            g_288 = 0;
            break;

        case IDM_CHEAT6:
            if (!g_290 || g_2e8)
                break;
            g_29b6->f50 = 10;
            sub_2_852a(13);
            break;

        case IDM_MUSIC:
            /* Ctrl+M is also Enter: Enter itself does not toggle the music */
            if ((uint16_t)GetAsyncKeyState(VK_RETURN) & 0x8001)
                break;
            g_3e ^= 1;
            if (g_3e) {
                CheckMenuItem(GetMenu(hwnd), IDM_MUSIC, MF_CHECKED);
                if (!g_2e8)
                    sub_1_bdbe("micro1.m02");
            } else {
                CheckMenuItem(GetMenu(hwnd), IDM_MUSIC, MF_UNCHECKED);
                sub_1_be46();
            }
            break;

        case IDM_SETSPEED:
            if (!g_2a8)
                break;
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgSetAniSpeed, g_2b7c);
            DialogBox(g_2b7c, "SETANISPEED", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_SAVEPICKUP:
            if (!g_2e0)
                break;
            g_288 = 1;
            slot = sub_1_ba16(hwnd, g_2b7c);            /* pick a slot */
            if (slot > 0 && sub_1_bc38(slot))
                sub_1_b9d2("micro1.gsf");
            g_288 = 0;
            break;

        case IDM_RESTORE:
            g_288 = 1;
            slot = sub_1_ba58(hwnd, g_2b7c);            /* pick a slot */
            if (slot > 0) {
                if (g_2e8) {                /* from the title: start a game first */
                    WAP_DelSprites(g_29b2, 99);
                    WAP_DelSprites(g_29b2, 7);
                    sub_1_aeb0(g_29b2);
                    WAP_LoadRooms(g_29b2, "micro1.rmp");
                    g_29b6 = WAP_AddSprite(g_29b2, sub_2_6bc4, 4, 1);
                    if (g_29b6 == NULL)
                        MessageBox(NULL, "WAP_AddSprite(Player) failed...", "MicroMan",
                                   MB_ICONASTERISK);
                    WAP_AddSprite(g_29b2, sub_2_5f54, 1, 7);
                    sub_2_6bc4(g_29b6);
                    SendMessage(hwnd, WM_COMMAND, IDM_GAMESTARTED, 0);
                    g_2e0 = 1;
                    g_2e4 = 0;
                    g_2e6 = 0;
                    g_2e8 = 0;
                    g_282 = 0;
                } else {
                    WAP_LoadRooms(g_29b2, "micro1.rmp");
                }
                sub_1_bc9e(slot);
            }
            g_288 = 0;
            break;

        case IDM_SAVE:
            MessageBox(g_13c6, "To save your game, MicroMan needs to pickup a 'save-game-disk' icon.",
                       "Save Game", MB_OK);
            break;

        case IDM_NEWFEATURES:
            g_288 = 1;
            proc = MakeProcInstance((FARPROC)DlgAbout, g_2b7c);
            DialogBox(g_2b7c, "NEWFEATURES", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            g_288 = 0;
            break;

        case IDM_MONOLITH:
            g_288 = 1;
            sub_2_871c(0);
            proc = MakeProcInstance((FARPROC)DlgAboutMonolith, g_2b7c);
            DialogBox(g_2b7c, "ABOUTMONOLITH", g_13c6, (DLGPROC)proc);
            FreeProcInstance(proc);
            sndPlaySound(NULL, 0);
            sub_2_871c(1);
            if (g_2ae++ > 20)
                g_2ae = 0;
            g_288 = 0;
            break;
        }
        /* every command, handled or not, then goes to DefWindowProc */
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_SYSCOMMAND:
        if (wParam == SC_MINIMIZE) {
            g_288 = 1;                      /* stays set until the window is restored */
            sub_2_871c(0);
            sub_1_bee0();
        } else if (wParam == SC_MAXIMIZE) {
            SetFocus(hwnd);
        }
        return DefWindowProc(hwnd, msg, wParam, lParam);

    case WM_TIMER:
        sub_2_8700();                       /* WaveMixPump */
        if (g_29b2 == NULL || g_288 || g_286 || g_29e || g_282 || g_284)
            break;

        if (g_2e6) {
            /* the title: pages 2 and 1 in turn, then the demo */
            if (g_186a == -1) {             /* (re)start the title */
                GetAsyncKeyState(VK_SPACE);
                WAP_DelSprites(g_29b2, 99);
                WAP_DelSprites(g_29b2, 7);
                g_2d6 = 0;
                g_29b2->f4bba = 0;
                SendMessage(hwnd, WM_COMMAND, IDM_GAMESTOPPED, 0);
                g_29ba = 7;
                g_2ea = 0;
                g_2e2 = 0;
                g_186a = 1;
                g_13c8 = 80;
                if (g_2a6 < 55)
                    g_13c8 = 100;
                if (g_2a6 < 45)
                    g_13c8 += 20;
                if (g_2a6 < 35)
                    g_13c8 += 20;
                g_2b8c = 2;
                WAP_LoadPage(g_29b2, "micro1.pg1", 2);
                sub_1_b52e(g_29b2, 2);
                sub_2_8426();
                sub_1_0a48(g_29b2, 2, g_28e ? 99 : 0);
                sub_2_8700();
                WAP_LoadPage(g_29b2, "micro1.pg2", 1);
                sub_1_b52e(g_29b2, 1);
                if (g_29a == 2) {           /* the title music every third time */
                    sub_1_bdbe("micro1.m01");
                    g_29a = 0;
                } else {
                    g_29a++;
                }
                sub_2_8476("micro1.wav");
            }
            if (--g_13c8 > 0)
                break;
            if (++g_186a > 3) {
                /* the demo (the ending room with its creatures) */
                g_2e4 = 1;
                g_2e6 = 0;
                g_29b2->f4bba = 0;
                WAP_DelSprites(g_29b2, 99);
                WAP_DelSprites(g_29b2, 7);
                sub_1_aeb0(g_29b2);
                WAP_SetRoom(g_29b2, 75);
                WAP_AddSprite(g_29b2, sub_2_7722, 4, 1);
                WAP_AddSprite(g_29b2, sub_2_2d7a, 4, 3);
                WAP_AddSprite(g_29b2, sub_2_6866, 4, 3);
                if (g_28e)
                    sub_1_11a6(g_29b2, 99);
                sub_1_0602(g_29b2);
                g_29a8 = 624;
                g_2de = 0;
                break;
            }
            g_2b8c = (g_2b8c == 1) ? 2 : 1;
            sub_1_0a48(g_29b2, g_2b8c, g_28e ? 99 : 0);
            g_13c8 = 60;
            if (g_2a6 < 55)
                g_13c8 = 80;
            if (g_2a6 < 45)
                g_13c8 += 20;
            if (g_2a6 < 35)
                g_13c8 += 20;
            if (g_2b8c == 1)
                g_13c8 += 100;
            break;
        }

        if (g_2e4) {
            /* the demo: runs until something sets g_2de, then back to the title */
            if (g_282)
                break;
            g_282 = 1;
            g_29a8--;
            if (g_2de >= 1) {
                g_29b2->f4bba = 0;
                g_2e4 = 0;
                g_2e2 = 0;
                g_2e6 = 1;
                g_186a = -1;
                g_282 = 0;
                break;
            }
        } else {
            /* play: read the keys. Bit 0 (pressed since the last call) is dropped from the arrows;
             * jump, fire and Z must be let go before they work again */
            g_282 = 1;
            g_2c2 = (uint16_t)GetAsyncKeyState(VK_LEFT) & 0xfffe;
            g_2c4 = (uint16_t)GetAsyncKeyState(VK_RIGHT) & 0xfffe;
            g_2c6 = (uint16_t)GetAsyncKeyState(VK_UP) & 0xfffe;
            g_2c8 = (uint16_t)GetAsyncKeyState(VK_DOWN) & 0xfffe;
            g_2ca = (uint16_t)GetAsyncKeyState(VK_SPACE) & 0x8000;
            if (g_2d0 && !g_2ca)
                g_2d0 = 0;
            if (g_2d0 && g_2ca)
                g_2ca = 0;
            g_2cc = (uint16_t)GetAsyncKeyState(VK_INSERT);
            if (g_2d2 && !g_2cc)
                g_2d2 = 0;
            if (g_2d2 && g_2cc)
                g_2cc = 0;
            g_2ce = (uint16_t)GetAsyncKeyState('Z');
            if (g_2d4 && !g_2ce)
                g_2d4 = 0;
            if (g_2d4 && g_2ce)
                g_2ce = 0;
        }
        /* one frame: move the sprites, draw (every other frame with Skip Frames), the room */
        WAP_MoveSprites(g_29b2);
        sub_1_12b4(g_29b2);
        if (!g_28a || (g_28c ^= 1) == 0) {
            WAP_DrawSprites(g_29b2);
            sub_1_0602(g_29b2);
        }
        WAP_CheckCollisions(g_29b2);
        g_282 = 0;
        break;

    case WM_MENUSELECT:
        if (LOWORD(lParam) == 0xffff && HIWORD(lParam) == 0)
            g_286 = 0;                      /* the menu closed */
        else
            g_286 = 1;
        break;

    case WM_PALETTECHANGED:
        if (!g_280 && (HWND)(uintptr_t)wParam != hwnd)
            sub_1_aeb0(g_29b2);
        break;

    case MM_MCINOTIFY:
        /* the music came to its end */
        if (g_3e && wParam == MCI_NOTIFY_SUCCESSFUL) {
            if (g_2e2 && g_2b92 != NULL)
                g_2b92->f2a = 10;
            else if (g_2e4)
                g_29a8 = 10;
            else if (g_2e0)
                sub_1_be64();               /* play it again */
        }
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

/* 2:5294: DLGABOUT, for every dialog with just OK (and Cancel) */
BOOL DlgAbout(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;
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

/* 2:52c4: DLGABOUTMONOLITH, the easter egg: a random line and MICRO1.M04 */
BOOL DlgAboutMonolith(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    char text[128];

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        switch (ms_rand() % 10) {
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
        default:                            /* cannot happen */
            strcpy(text, "The most creative group of people of our time...");
            break;
        }
        sub_1_be46();
        mciSendString("open MICRO1.M04 type sequencer alias midi", NULL, 0, NULL);
        mciSendString("play midi from 0", NULL, 0, NULL);
        SetDlgItemText(hDlg, IDC_MONOLITHTEXT, text);
        return TRUE;

    case WM_COMMAND:
        if (wParam != IDOK && wParam != IDCANCEL)
            break;
        /* fall through */
    case WM_LBUTTONDOWN:
        sub_1_be46();
        /* Music off and on again: the game's music back (the "midi" alias is never closed) */
        SendMessage(g_13c6, WM_COMMAND, IDM_MUSIC, 0);
        SendMessage(g_13c6, WM_COMMAND, IDM_MUSIC, 0);
        EndDialog(hDlg, 0);
        return TRUE;
    }
    return FALSE;
}

/* 2:53ec: DLGQUICKREF, the same as DlgAbout */
BOOL DlgQuickRef(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;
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

/* 2:541c: DLGSETANISPEED, the timer's rate in ms (g_2a6) */
BOOL DlgSetAniSpeed(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    UINT speed;
    BOOL ok;

    (void)lParam;
    switch (msg) {
    case WM_INITDIALOG:
        speed = g_2a6;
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
            /* as in WM_CREATE: MICRO1.DLL's timer for any rate but 55 ms, else SetTimer */
            ok = FALSE;
            if (g_2a8 && speed != 55) {
                if (g_2a2) {
                    KillTimer(g_13c6, g_16dc);
                    g_2a2 = 0;
                }
                if (g_2a0)
                    TIMER_DONE();
                ok = TIMER_INIT(speed, 3, g_13c6);
                g_2a0 = 1;
            }
            if (!ok) {
                if (g_2a0) {
                    TIMER_DONE();
                    g_2a0 = 0;
                }
                if (!g_2a2) {
                    g_16dc = SetTimer(g_13c6, 1, 55, NULL);
                    g_2a2 = 1;
                }
            }
            g_2a6 = speed;
            EndDialog(hDlg, 0);
            return TRUE;
        }
        if (wParam == IDCANCEL) {
            EndDialog(hDlg, 0);
            return TRUE;
        }
        if (wParam == IDC_DEFAULT) {
            g_2a6 = 55;
            if (g_2a0) {
                TIMER_DONE();
                g_2a0 = 0;
            }
            if (!g_2a2) {
                g_16dc = SetTimer(g_13c6, 1, 55, NULL);
                g_2a2 = 1;
            }
            EndDialog(hDlg, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}
