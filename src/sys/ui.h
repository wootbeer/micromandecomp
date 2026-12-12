/* ui.h: the port's own drawing of the game's menu bar, dialogs and message boxes, over the game,
 * from the EXE's MENU and DIALOG resources. */
#ifndef PORT_UI_H
#define PORT_UI_H

#include "win16.h"

/* the overlay canvas the UI draws on (scaled to the window by the platform) */
#define UI_W 640
#define UI_H 480

HMENU ui_load_menu(LPCSTR name);
int ui_message_box(LPCSTR text, LPCSTR caption, UINT type);
void ui_status_text(LPCSTR text);

int ui_active(void);            /* a menu, dialog or message box is up */
int ui_modal(void);             /* one of the game's dialogs or message boxes is up */
int ui_is_dialog(HWND h);       /* h is a dialog or one of its controls */
LRESULT ui_dialog_message(HWND h, UINT msg, WPARAM wp, LPARAM lp);
void ui_focus(HWND h);           /* SetFocus on a dialog's control */
int ui_key_char(int vk);        /* the character a key types, for WM_CHAR, or 0 */

/* from the platform */
void ui_open_menu(void);
void ui_open_settings(void);    /* the port's settings panel (also in the Display menu) */
int ui_key(int vk, int down);   /* returns 1 if the UI took the key */
void ui_text(const char *utf8);
int ui_mouse(int x, int y, int button, int down);   /* canvas coordinates */
/* draws the UI into argb (UI_W x UI_H, 0 = transparent) and returns 1, or returns 0 if none */
int ui_render(uint32_t *argb);

/* the port's settings, for the panel (platform.c): rows of a name and a value that left and right
 * change */
int plat_setting_count(void);
int plat_page_count(void);
const char *plat_page_name(int page);
int plat_setting_page(int i);
const char *plat_setting_name(int i);
void plat_setting_value(int i, char *buf, size_t size);
int plat_setting_editable(int i);
void plat_setting_change(int i, int dir);      /* dir -1 or +1; applied at once */
/* key and button rows: two of them each; bind waits for the next key or button pressed */
int plat_setting_slots(int i);                 /* 0 for an ordinary row */
void plat_setting_slot_value(int i, int slot, char *buf, size_t size);
void plat_setting_bind(int i, int slot);
void plat_setting_clear(int i, int slot);
int plat_setting_capturing(int i);             /* the slot waiting for a key, or -1 */
void plat_settings_save(void);
void plat_text_input(int on);    /* the on-screen keyboard (where there is one) */

/* from w16_user.c */
void w16_pump_once(void);
int w16_close_wanted(void);
int w16_game_ready(void);
void w16_key(int vk, int down);
int w16_key_is_down(int vk);
void w16_keys_release_all(void);

#endif
