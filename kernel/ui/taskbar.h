#ifndef TASKBAR_H
#define TASKBAR_H
#include "types.h"

#define TASKBAR_H_PX    40
#define TASKBAR_Y       (768 - TASKBAR_H_PX)   /* 728 */

/* ── Taskbar window-button list ─────────────────────────────────────────── */
#define MAX_TB_WINS  5

void taskbar_init(void);

/* START-menu item callback (called from desktop.c) */
void taskbar_set_menu_cb(int index, void (*cb)(void));

/* Open-window list management */
void taskbar_win_add(int win_id, const char *title);
void taskbar_win_remove(int win_id);
void taskbar_win_set_minimized(int win_id, int minimized);

/* Called when user clicks a window button in taskbar */
void taskbar_set_win_click_cb(void (*cb)(int win_id));

/* Draw */
void taskbar_draw(void);
void taskbar_draw_clock(void);

/* Click dispatch */
void taskbar_handle_click(int x, int y);

/* Start menu */
void startmenu_toggle(void);
void startmenu_draw(void);
void startmenu_handle_click(int x, int y);
int  startmenu_is_open(void);

#endif
