/* The first functions written for the matching build: 16-bit C for Microsoft C 8.00c (Visual
 * C++ 1.52), compiled with  cl /c /AM /G2s /Oxs /Zp1 /W3.  Check with
 *     python decomp/tools/match.py cmp decomp/match/first.c
 * The comment before each function is its address in MICRO1.EXE. */
#include <windows.h>
#include <stdlib.h>

/* 2:59fc */
int Rand_Range(int lo, int hi)
{
    return rand() % (hi - lo + 1) + lo;
}

/* not matching yet: the original jumps to one shared epilogue (mov ax,1 / jmp / xor ax,ax /
 * leave), this gives each return its own; the source's shape is still to be found */
/* 2:5a18 */
int Rand_Chance(int pct)
{
    return rand() % 100 < pct;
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
