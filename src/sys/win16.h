/* win16.h: the part of Windows 3.1 that MicroMan uses, for the port.
 *
 * The game and the WAP engine call these by their Windows names, as the original did; the names are
 * macros for w16_ functions (src/sys/win16.c) so they never clash with a real Windows SDK. Handles are
 * opaque pointers. Far and huge pointers are plain pointers.
 */
#ifndef WIN16_H
#define WIN16_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The game's WinMain under another name: on Windows, WinMain is where a program starts, and the
 * game's would start before the port (SDL's WinMain runs the port's main, which calls the game's). */
#define WinMain game_WinMain

/* --- types ------------------------------------------------------------------------------------- */

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef unsigned int UINT;      /* 16 bits on Windows 3.1: values the game puts in it fit */
typedef UINT WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
typedef int HFILE;              /* _lopen and friends; HFILE_ERROR on failure */
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef void *LPVOID;

typedef struct w16_object *HANDLE;
typedef HANDLE HWND, HDC, HGLOBAL, HLOCAL, HPALETTE, HMENU, HINSTANCE, HICON, HCURSOR, HACCEL,
    HRSRC, HGDIOBJ, HBRUSH;

typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (*DLGPROC)(HWND, UINT, WPARAM, LPARAM);
typedef void (*TIMERPROC)(HWND, UINT, UINT, DWORD);
typedef void *FARPROC;

#define TRUE 1
#define FALSE 0
#define NULL_HANDLE ((HANDLE)0)
#define HFILE_ERROR (-1)

#define LOWORD(l) ((WORD)(DWORD)(l))
#define HIWORD(l) ((WORD)((DWORD)(l) >> 16))
#define LOBYTE(w) ((BYTE)(w))
#define HIBYTE(w) ((BYTE)((WORD)(w) >> 8))
#define MAKELONG(lo, hi) ((LONG)(((WORD)(lo)) | ((DWORD)((WORD)(hi))) << 16))
#define MAKEINTRESOURCE(i) ((LPCSTR)(uintptr_t)(WORD)(i))

typedef struct { int16_t x, y; } POINT;
typedef struct { int16_t left, top, right, bottom; } RECT;

typedef struct {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG;

typedef struct {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
} PAINTSTRUCT;

typedef struct {
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra, cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
} WNDCLASS;

typedef struct {
    int16_t tmHeight, tmAscent, tmDescent, tmInternalLeading, tmExternalLeading;
    int16_t tmAveCharWidth, tmMaxCharWidth, tmWeight;
    BYTE tmItalic, tmUnderlined, tmStruckOut, tmFirstChar, tmLastChar, tmDefaultChar, tmBreakChar;
    BYTE tmPitchAndFamily, tmCharSet;
    int16_t tmOverhang, tmDigitizedAspectX, tmDigitizedAspectY;
} TEXTMETRIC;

#pragma pack(push, 1)
typedef struct { BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved; } RGBQUAD;
typedef struct { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct {
    WORD palVersion;            /* 0x300 */
    WORD palNumEntries;
    PALETTEENTRY palPalEntry[256];
} LOGPALETTE;

typedef struct {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
} BITMAPINFOHEADER;
typedef struct {
    WORD bfType;                /* 'BM' */
    DWORD bfSize;
    WORD bfReserved1, bfReserved2;
    DWORD bfOffBits;
} BITMAPFILEHEADER;
/* MicroMan only draws 8-bit DIBs with DIB_PAL_COLORS: a header then 256 palette indices */
typedef struct {
    BITMAPINFOHEADER bmiHeader;
    WORD bmiColors[512];        /* 1024 bytes, as the original: room for 256 RGBQUADs */
} BITMAPINFO_PAL;
#pragma pack(pop)

/* --- constants --------------------------------------------------------------------------------- */

/* window messages */
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_ACTIVATE 0x0006
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUERYENDSESSION 0x0011
#define WM_QUIT 0x0012
#define WM_QUERYOPEN 0x0013
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001C
#define WM_GETMINMAXINFO 0x0024
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_INITDIALOG 0x0110
#define WM_COMMAND 0x0111
#define WM_SYSCOMMAND 0x0112
#define WM_TIMER 0x0113
#define WM_INITMENU 0x0116
#define WM_INITMENUPOPUP 0x0117
#define WM_MENUSELECT 0x011F
#define WM_ENTERIDLE 0x0121
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_QUERYNEWPALETTE 0x030F
#define WM_PALETTEISCHANGING 0x0310
#define WM_PALETTECHANGED 0x0311
#define WM_USER 0x0400
#define MM_MCINOTIFY 0x03B9
#define MCI_NOTIFY_SUCCESSFUL 0x0001

/* virtual keys */
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_CLEAR 0x0C
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
/* letters and digits are their ASCII codes: 'Z', '0' */

/* MessageBox */
#define MB_OK 0x0000
#define MB_OKCANCEL 0x0001
#define MB_YESNOCANCEL 0x0003
#define MB_YESNO 0x0004
#define MB_ICONHAND 0x0010
#define MB_ICONQUESTION 0x0020
#define MB_ICONEXCLAMATION 0x0030
#define MB_ICONASTERISK 0x0040
#define MB_DEFBUTTON2 0x0100
#define MB_SYSTEMMODAL 0x1000
#define MB_TASKMODAL 0x2000
#define IDOK 1
#define IDCANCEL 2
#define IDABORT 3
#define IDRETRY 4
#define IDIGNORE 5
#define IDYES 6
#define IDNO 7

/* menus */
#define MF_BYCOMMAND 0x0000
#define MF_BYPOSITION 0x0400
#define MF_ENABLED 0x0000
#define MF_GRAYED 0x0001
#define MF_DISABLED 0x0002
#define MF_UNCHECKED 0x0000
#define MF_CHECKED 0x0008

/* ShowWindow */
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOWMINIMIZED 2
#define SW_SHOWMAXIMIZED 3
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_SHOWMINNOACTIVE 7
#define SW_RESTORE 9

/* window styles */
#define WS_OVERLAPPED 0x00000000L
#define WS_POPUP 0x80000000L
#define WS_CHILD 0x40000000L
#define WS_MINIMIZE 0x20000000L
#define WS_VISIBLE 0x10000000L
#define WS_CAPTION 0x00C00000L
#define WS_BORDER 0x00800000L
#define WS_SYSMENU 0x00080000L
#define WS_THICKFRAME 0x00040000L
#define WS_MINIMIZEBOX 0x00020000L
#define WS_MAXIMIZEBOX 0x00010000L
#define WS_OVERLAPPEDWINDOW 0x00CF0000L
#define CW_USEDEFAULT ((int16_t)0x8000)
#define CS_VREDRAW 0x0001
#define CS_HREDRAW 0x0002
#define CS_BYTEALIGNCLIENT 0x1000
#define CS_BYTEALIGNWINDOW 0x2000
#define CS_DBLCLKS 0x0008
#define CS_OWNDC 0x0020
#define COLOR_APPWORKSPACE 12
#define HWND_BROADCAST ((HWND)(uintptr_t)0xffff)

/* GetDeviceCaps, GetSystemMetrics */
#define HORZRES 8
#define VERTRES 10
#define BITSPIXEL 12
#define PLANES 14
#define NUMCOLORS 24
#define RASTERCAPS 38
#define SIZEPALETTE 104
#define NUMRESERVED 106
#define COLORRES 108
#define RC_PALETTE 0x0100
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CXFRAME 32
#define SM_CYFRAME 33
#define SM_CYCAPTION 4
#define SM_CYMENU 15
#define MM_TEXT 1
#define SYSPAL_STATIC 1
#define SYSPAL_NOSTATIC 2
#define PC_RESERVED 0x01
#define PC_EXPLICIT 0x02
#define PC_NOCOLLAPSE 0x04
#define DIB_RGB_COLORS 0
#define DIB_PAL_COLORS 1
#define BI_RGB 0
#define BI_RLE8 1
#define DT_LEFT 0x0000
#define DT_CENTER 0x0001
#define DT_VCENTER 0x0004
#define DT_WORDBREAK 0x0010
#define DT_SINGLELINE 0x0020

/* GetWinFlags */
#define WF_PMODE 0x0001
#define WF_CPU286 0x0002
#define WF_CPU386 0x0004
#define WF_CPU486 0x0008
#define WF_STANDARD 0x0010
#define WF_ENHANCED 0x0020
#define WF_80x87 0x0400

/* memory */
#define GMEM_FIXED 0x0000
#define GMEM_MOVEABLE 0x0002
#define GMEM_ZEROINIT 0x0040
#define GMEM_DISCARDABLE 0x0100
#define GHND (GMEM_MOVEABLE | GMEM_ZEROINIT)
#define LMEM_FIXED 0x0000
#define LMEM_MOVEABLE 0x0002
#define LMEM_ZEROINIT 0x0040

/* files */
#define OF_READ 0x0000
#define OF_WRITE 0x0001
#define OF_READWRITE 0x0002
#define OF_SHARE_DENY_WRITE 0x0020
#define SEEK_SET_W16 0
#define SEEK_CUR_W16 1
#define SEEK_END_W16 2

/* sndPlaySound */
#define SND_SYNC 0x0000
#define SND_ASYNC 0x0001
#define SND_NODEFAULT 0x0002
#define SND_MEMORY 0x0004
#define SND_LOOP 0x0008
#define SND_NOSTOP 0x0010

/* dialogs */
#define BST_UNCHECKED 0
#define BST_CHECKED 1
#define BM_SETCHECK 0x0401
#define EM_LIMITTEXT 0x0415
#define EM_SETSEL 0x0401
#define LB_ADDSTRING 0x0401
#define LB_GETCURSEL 0x0409

/* --- functions --------------------------------------------------------------------------------- */

#define FatalExit w16_FatalExit
#define FatalAppExit w16_FatalAppExit
#define GetVersion w16_GetVersion
#define GetWinFlags w16_GetWinFlags
#define GetDOSEnvironment w16_GetDOSEnvironment
#define GetWindowsDirectory w16_GetWindowsDirectory
#define GetModuleFileName w16_GetModuleFileName
#define WaitEvent w16_WaitEvent
#define LocalAlloc w16_LocalAlloc
#define LocalReAlloc w16_LocalReAlloc
#define LocalFree w16_LocalFree
#define LocalSize w16_LocalSize
#define GlobalAlloc w16_GlobalAlloc
#define GlobalReAlloc w16_GlobalReAlloc
#define GlobalFree w16_GlobalFree
#define GlobalLock w16_GlobalLock
#define GlobalUnlock w16_GlobalUnlock
#define GlobalSize w16_GlobalSize
#define LockSegment w16_LockSegment
#define UnlockSegment w16_UnlockSegment
#define MakeProcInstance w16_MakeProcInstance
#define FreeProcInstance w16_FreeProcInstance
#define FindResource w16_FindResource
#define LoadResource w16_LoadResource
#define LockResource w16_LockResource
#define FreeResource w16_FreeResource
#define _lopen w16_lopen
#define _lcreat w16_lcreat
#define _lclose w16_lclose
#define _lread w16_lread
#define _lwrite w16_lwrite
#define _llseek w16_llseek
#define lstrcpy w16_lstrcpy
#define GetPrivateProfileInt w16_GetPrivateProfileInt
#define WritePrivateProfileString w16_WritePrivateProfileString

void FatalExit(int code);
void FatalAppExit(UINT action, LPCSTR msg);
DWORD GetVersion(void);
DWORD GetWinFlags(void);
LPSTR GetDOSEnvironment(void);
UINT GetWindowsDirectory(LPSTR buf, UINT size);
int GetModuleFileName(HINSTANCE inst, LPSTR buf, int size);
BOOL WaitEvent(HANDLE task);
HLOCAL LocalAlloc(UINT flags, UINT bytes);
HLOCAL LocalReAlloc(HLOCAL mem, UINT bytes, UINT flags);
HLOCAL LocalFree(HLOCAL mem);
UINT LocalSize(HLOCAL mem);
HGLOBAL GlobalAlloc(UINT flags, DWORD bytes);
HGLOBAL GlobalReAlloc(HGLOBAL mem, DWORD bytes, UINT flags);
HGLOBAL GlobalFree(HGLOBAL mem);
void *GlobalLock(HGLOBAL mem);
BOOL GlobalUnlock(HGLOBAL mem);
DWORD GlobalSize(HGLOBAL mem);
HANDLE LockSegment(UINT seg);
void UnlockSegment(UINT seg);
FARPROC MakeProcInstance(FARPROC proc, HINSTANCE inst);
void FreeProcInstance(FARPROC proc);
HRSRC FindResource(HINSTANCE inst, LPCSTR name, LPCSTR type);
HGLOBAL LoadResource(HINSTANCE inst, HRSRC res);
void *LockResource(HGLOBAL res);
BOOL FreeResource(HGLOBAL res);
HFILE _lopen(LPCSTR path, int mode);
HFILE _lcreat(LPCSTR path, int attr);
HFILE _lclose(HFILE f);
UINT _lread(HFILE f, void *buf, UINT bytes);
UINT _lwrite(HFILE f, const void *buf, UINT bytes);
LONG _llseek(HFILE f, LONG offset, int origin);
LPSTR lstrcpy(LPSTR dst, LPCSTR src);
UINT GetPrivateProfileInt(LPCSTR section, LPCSTR key, int def, LPCSTR file);
BOOL WritePrivateProfileString(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR file);

#define SetMapMode w16_SetMapMode
#define DeleteObject w16_DeleteObject
#define GetDeviceCaps w16_GetDeviceCaps
#define GetTextMetrics w16_GetTextMetrics
#define CreatePalette w16_CreatePalette
#define GetPaletteEntries w16_GetPaletteEntries
#define GetNearestPaletteIndex w16_GetNearestPaletteIndex
#define GetSystemPaletteUse w16_GetSystemPaletteUse
#define GetSystemPaletteEntries w16_GetSystemPaletteEntries
#define SetDIBitsToDevice w16_SetDIBitsToDevice

int SetMapMode(HDC dc, int mode);
BOOL DeleteObject(HGDIOBJ obj);
int GetDeviceCaps(HDC dc, int index);
BOOL GetTextMetrics(HDC dc, TEXTMETRIC *tm);
HPALETTE CreatePalette(const LOGPALETTE *lp);
UINT GetPaletteEntries(HPALETTE pal, UINT start, UINT count, PALETTEENTRY *out);
UINT GetNearestPaletteIndex(HPALETTE pal, DWORD rgb);
UINT GetSystemPaletteUse(HDC dc);
UINT GetSystemPaletteEntries(HDC dc, UINT start, UINT count, PALETTEENTRY *out);
/* bits: bottom-up rows of 8-bit pixels, each row padded to 4 bytes; info->bmiColors are palette
 * indices (DIB_PAL_COLORS) */
int SetDIBitsToDevice(HDC dc, int x, int y, int w, int h, int srcx, int srcy, UINT startscan,
                      UINT numscans, const void *bits, const void *info, UINT usage);

#define MessageBox w16_MessageBox
#define InitApp w16_InitApp
#define PostQuitMessage w16_PostQuitMessage
#define SetTimer w16_SetTimer
#define KillTimer w16_KillTimer
#define GetTickCount w16_GetTickCount
#define GetCursorPos w16_GetCursorPos
#define SetFocus w16_SetFocus
#define GetFocus w16_GetFocus
#define BeginPaint w16_BeginPaint
#define EndPaint w16_EndPaint
#define CreateWindow w16_CreateWindow
#define ShowWindow w16_ShowWindow
#define FindWindow w16_FindWindow
#define DestroyWindow w16_DestroyWindow
#define RegisterClass w16_RegisterClass
#define SetActiveWindow w16_SetActiveWindow
#define GetDC w16_GetDC
#define ReleaseDC w16_ReleaseDC
#define SetRect w16_SetRect
#define DrawText w16_DrawText
#define DialogBox w16_DialogBox
#define EndDialog w16_EndDialog
#define GetDlgItem w16_GetDlgItem
#define SetDlgItemText w16_SetDlgItemText
#define GetDlgItemText w16_GetDlgItemText
#define CheckDlgButton w16_CheckDlgButton
#define IsDlgButtonChecked w16_IsDlgButtonChecked
#define DefWindowProc w16_DefWindowProc
#define GetMessage w16_GetMessage
#define PostMessage w16_PostMessage
#define SendMessage w16_SendMessage
#define TranslateMessage w16_TranslateMessage
#define DispatchMessage w16_DispatchMessage
#define InvalidateRect w16_InvalidateRect
#define CheckMenuItem w16_CheckMenuItem
#define EnableMenuItem w16_EnableMenuItem
#define GetMenu w16_GetMenu
#define DrawMenuBar w16_DrawMenuBar
#define LoadCursor w16_LoadCursor
#define LoadIcon w16_LoadIcon
#define LoadAccelerators w16_LoadAccelerators
#define TranslateAccelerator w16_TranslateAccelerator
#define GetSystemMetrics w16_GetSystemMetrics
#define GetAsyncKeyState w16_GetAsyncKeyState
#define SelectPalette w16_SelectPalette
#define RealizePalette w16_RealizePalette
#define GetDesktopWindow w16_GetDesktopWindow

int MessageBox(HWND owner, LPCSTR text, LPCSTR caption, UINT type);
BOOL InitApp(HINSTANCE inst);
void PostQuitMessage(int code);
UINT SetTimer(HWND w, UINT id, UINT ms, TIMERPROC proc);
BOOL KillTimer(HWND w, UINT id);
DWORD GetTickCount(void);
void GetCursorPos(POINT *pt);
HWND SetFocus(HWND w);
HWND GetFocus(void);
HDC BeginPaint(HWND w, PAINTSTRUCT *ps);
void EndPaint(HWND w, const PAINTSTRUCT *ps);
HWND CreateWindow(LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h, HWND parent,
                  HMENU menu, HINSTANCE inst, void *param);
BOOL ShowWindow(HWND w, int cmd);
HWND FindWindow(LPCSTR cls, LPCSTR title);
BOOL DestroyWindow(HWND w);
BOOL RegisterClass(const WNDCLASS *wc);
HWND SetActiveWindow(HWND w);
HDC GetDC(HWND w);
int ReleaseDC(HWND w, HDC dc);
void SetRect(RECT *r, int left, int top, int right, int bottom);
int DrawText(HDC dc, LPCSTR text, int len, RECT *r, UINT fmt);
int DialogBox(HINSTANCE inst, LPCSTR name, HWND owner, DLGPROC proc);
void EndDialog(HWND dlg, int result);
HWND GetDlgItem(HWND dlg, int id);
void SetDlgItemText(HWND dlg, int id, LPCSTR text);
int GetDlgItemText(HWND dlg, int id, LPSTR buf, int size);
BOOL CheckDlgButton(HWND dlg, int id, UINT check);
UINT IsDlgButtonChecked(HWND dlg, int id);
LRESULT DefWindowProc(HWND w, UINT msg, WPARAM wp, LPARAM lp);
BOOL GetMessage(MSG *msg, HWND w, UINT first, UINT last);
BOOL PostMessage(HWND w, UINT msg, WPARAM wp, LPARAM lp);
LRESULT SendMessage(HWND w, UINT msg, WPARAM wp, LPARAM lp);
BOOL TranslateMessage(const MSG *msg);
LONG DispatchMessage(const MSG *msg);
void InvalidateRect(HWND w, const RECT *r, BOOL erase);
BOOL CheckMenuItem(HMENU menu, UINT id, UINT flags);
BOOL EnableMenuItem(HMENU menu, UINT id, UINT flags);
HMENU GetMenu(HWND w);
void DrawMenuBar(HWND w);
HCURSOR LoadCursor(HINSTANCE inst, LPCSTR name);
HICON LoadIcon(HINSTANCE inst, LPCSTR name);
HACCEL LoadAccelerators(HINSTANCE inst, LPCSTR name);
int TranslateAccelerator(HWND w, HACCEL acc, MSG *msg);
int GetSystemMetrics(int index);
int16_t GetAsyncKeyState(int vk);   /* bit 15: down now; bit 0: pressed since the last call */
HPALETTE SelectPalette(HDC dc, HPALETTE pal, BOOL background);
UINT RealizePalette(HDC dc);
HWND GetDesktopWindow(void);

#define IDC_ARROW MAKEINTRESOURCE(32512)
#define IDI_APPLICATION MAKEINTRESOURCE(32512)

/* MMSYSTEM */
#define sndPlaySound w16_sndPlaySound
#define mciSendString w16_mciSendString
#define midiOutGetNumDevs w16_midiOutGetNumDevs
#define waveOutGetNumDevs w16_waveOutGetNumDevs
BOOL sndPlaySound(LPCSTR sound, UINT flags);   /* with SND_MEMORY, sound points at a RIFF image */
DWORD mciSendString(LPCSTR cmd, LPSTR ret, UINT retsize, HWND notify);
UINT midiOutGetNumDevs(void);
UINT waveOutGetNumDevs(void);

/* WAVEMIX.DLL */
typedef HANDLE HWAVEMIX;
typedef struct MIXWAVE MIXWAVE, *LPMIXWAVE;
typedef struct {
    WORD wSize;
    HWAVEMIX hMixSession;
    int iChannel;
    LPMIXWAVE lpMixWave;
    HWND hWndNotify;
    DWORD dwFlags;
    WORD wLoops;                /* 0xffff loops forever */
} MIXPLAYPARAMS;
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
#define WaveMixInit w16_WaveMixInit
#define WaveMixConfigureInit w16_WaveMixConfigureInit
#define WaveMixActivate w16_WaveMixActivate
#define WaveMixOpenWave w16_WaveMixOpenWave
#define WaveMixOpenChannel w16_WaveMixOpenChannel
#define WaveMixPlay w16_WaveMixPlay
#define WaveMixFlushChannel w16_WaveMixFlushChannel
#define WaveMixCloseChannel w16_WaveMixCloseChannel
#define WaveMixFreeWave w16_WaveMixFreeWave
#define WaveMixCloseSession w16_WaveMixCloseSession
#define WaveMixPump w16_WaveMixPump
HWAVEMIX WaveMixInit(void);
HWAVEMIX WaveMixConfigureInit(void *config);
UINT WaveMixActivate(HWAVEMIX mix, BOOL activate);
LPMIXWAVE WaveMixOpenWave(HWAVEMIX mix, LPCSTR name, HINSTANCE inst, DWORD flags);
UINT WaveMixOpenChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT WaveMixPlay(MIXPLAYPARAMS *params);
UINT WaveMixFlushChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT WaveMixCloseChannel(HWAVEMIX mix, int channel, DWORD flags);
UINT WaveMixFreeWave(HWAVEMIX mix, LPMIXWAVE wave);
UINT WaveMixCloseSession(HWAVEMIX mix);
void WaveMixPump(void);

/* MICRO1.DLL (GTIMER): a multimedia timer that posts WM_TIMER at a set rate */
#define TIMER_EXIST w16_TIMER_EXIST
#define TIMER_INIT w16_TIMER_INIT
#define TIMER_DONE w16_TIMER_DONE
#define TIMER_GETMIN w16_TIMER_GETMIN
#define TIMER_GETMAX w16_TIMER_GETMAX
BOOL TIMER_EXIST(void);
/* posts WM_TIMER (wParam 0) to w every ms milliseconds; resolution is the timer accuracy asked for */
BOOL TIMER_INIT(UINT ms, UINT resolution, HWND w);
void TIMER_DONE(void);
UINT TIMER_GETMIN(void);
UINT TIMER_GETMAX(void);

/* the Microsoft C run-time's rand(): the game's randomness depends on it */
void ms_srand(unsigned seed);
int ms_rand(void);

#ifdef __cplusplus
}
#endif
#endif
