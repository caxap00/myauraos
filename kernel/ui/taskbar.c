#include "taskbar.h"
#include "gfx.h"
#include "keyboard.h"
#include "mouse.h"
#include "rtc.h"
#include "settings.h"
#include "string.h"
#include "types.h"

/* ── Colors ─────────────────────────────────────────────────────────────── */
#ifndef COL_TASKBAR_L
#define COL_TASKBAR_L   0x1F5BA8
#endif
#ifndef COL_TASKBAR_R
#define COL_TASKBAR_R   0x3A82C8
#endif
#ifndef COL_TASKBAR_BRD
#define COL_TASKBAR_BRD 0x0A3D7A
#endif
#ifndef COL_START_L
#define COL_START_L     0x2E8B1A
#endif
#ifndef COL_START_R
#define COL_START_R     0x5CBF3A
#endif
#ifndef COL_TRAY_L
#define COL_TRAY_L      0x1040A0
#endif
#ifndef COL_TRAY_R
#define COL_TRAY_R      0x1A5CC0
#endif
#ifndef COL_WHITE
#define COL_WHITE       0xFFFFFF
#endif
#ifndef COL_BLACK
#define COL_BLACK       0x000000
#endif
#ifndef COL_MENU_L
#define COL_MENU_L      0x1A3F82
#endif
#ifndef COL_MENU_SEP
#define COL_MENU_SEP    0xA0B8D8
#endif
#ifndef COL_TITLE_L
#define COL_TITLE_L     0x0A246A
#endif
#ifndef COL_TITLE_R
#define COL_TITLE_R     0x3A6EBF
#endif

/* ── Geometry ────────────────────────────────────────────────────────────── */
#define TB_X        0
#define TB_Y        TASKBAR_Y          /* 728 */
#define TB_W        1024
#define TB_H        TASKBAR_H_PX       /* 40  */

#define BTN_START_X  2
#define BTN_START_Y  (TB_Y + 3)
#define BTN_START_W  88
#define BTN_START_H  34

/* Window-button area: x=96 … 840 */
#define WIN_BTN_AREA_X  96
#define WIN_BTN_AREA_W  744
#define WIN_BTN_W       148
#define WIN_BTN_GAP     4
#define WIN_BTN_Y       (TB_Y + 3)
#define WIN_BTN_H       34

#define TRAY_X       850
#define TRAY_Y       (TB_Y + 1)
#define TRAY_W       174
#define TRAY_H       38

#define CLOCK_X      920
#define CLOCK_Y      (TB_Y + 13)

#define LANG_X       870
#define LANG_Y       (TB_Y + 14)

/* ── Start-menu geometry ─────────────────────────────────────────────────── */
#define SM_X         0
#define SM_Y         340
#define SM_W         280
#define SM_H         388
#define SM_LEFT_W    55
#define SM_RIGHT_W   (SM_W - SM_LEFT_W)
#define SM_ITEM_H    24
#define SM_ICON_SZ   16

/* ── Internal state ─────────────────────────────────────────────────────── */
static int s_menu_open = 0;

typedef struct {
    int  str_id;
    uint32_t icon_col;
} menu_item_t;

#define MENU_ITEM_COUNT 7
static const menu_item_t s_menu_items[MENU_ITEM_COUNT] = {
    { STR_TERMINAL,  0x00AA00 },
    { STR_INTERNET,  0x0066CC },
    { STR_SETTINGS,  0xAA6600 },
    { STR_DOOM,      0xCC0000 },
    { STR_LANGUAGE,  0x226688 },
    { STR_SHUTDOWN,  0x880000 },
    { STR_RESTART,   0x886600 },
};

static void (*s_menu_cb[MENU_ITEM_COUNT])(void);

/* ── Window-button list ──────────────────────────────────────────────────── */
typedef struct {
    int  active;
    int  win_id;
    int  minimized;
    char title[20];
} tb_win_t;

static tb_win_t s_tb_wins[MAX_TB_WINS];
static void (*s_win_click_cb)(int win_id);

/* ── Helpers ─────────────────────────────────────────────────────────────── */
static void draw_dd(int x, int y, int val, uint32_t fg, uint32_t bg) {
    char buf[3];
    buf[0] = '0' + (val / 10);
    buf[1] = '0' + (val % 10);
    buf[2] = '\0';
    gfx_str(x, y, buf, fg, bg);
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void taskbar_init(void) {
    int i;
    s_menu_open = 0;
    for (i = 0; i < MENU_ITEM_COUNT; i++) s_menu_cb[i] = (void *)0;
    for (i = 0; i < MAX_TB_WINS; i++) s_tb_wins[i].active = 0;
    s_win_click_cb = (void *)0;
}

void taskbar_set_menu_cb(int index, void (*cb)(void)) {
    if (index >= 0 && index < MENU_ITEM_COUNT) s_menu_cb[index] = cb;
}

void taskbar_set_win_click_cb(void (*cb)(int win_id)) {
    s_win_click_cb = cb;
}

void taskbar_win_add(int win_id, const char *title) {
    int i;
    /* Update if already exists */
    for (i = 0; i < MAX_TB_WINS; i++) {
        if (s_tb_wins[i].active && s_tb_wins[i].win_id == win_id) {
            s_tb_wins[i].minimized = 0;
            return;
        }
    }
    /* Find empty slot */
    for (i = 0; i < MAX_TB_WINS; i++) {
        if (!s_tb_wins[i].active) {
            s_tb_wins[i].active    = 1;
            s_tb_wins[i].win_id    = win_id;
            s_tb_wins[i].minimized = 0;
            /* Copy title (max 19 chars) */
            int j;
            for (j = 0; j < 19 && title[j]; j++)
                s_tb_wins[i].title[j] = title[j];
            s_tb_wins[i].title[j] = '\0';
            return;
        }
    }
}

void taskbar_win_remove(int win_id) {
    int i;
    for (i = 0; i < MAX_TB_WINS; i++)
        if (s_tb_wins[i].active && s_tb_wins[i].win_id == win_id)
            s_tb_wins[i].active = 0;
}

void taskbar_win_set_minimized(int win_id, int minimized) {
    int i;
    for (i = 0; i < MAX_TB_WINS; i++)
        if (s_tb_wins[i].active && s_tb_wins[i].win_id == win_id)
            s_tb_wins[i].minimized = minimized;
}

/* ── Draw ────────────────────────────────────────────────────────────────── */

void taskbar_draw(void) {
    /* Main taskbar gradient */
    gfx_rect_grad_h(TB_X, TB_Y, TB_W, TB_H, COL_TASKBAR_L, COL_TASKBAR_R);
    gfx_hline(TB_Y, TB_X, TB_X + TB_W - 1, COL_TASKBAR_BRD);

    /* Start button */
    gfx_rect_grad_h(BTN_START_X, BTN_START_Y, BTN_START_W, BTN_START_H,
                    COL_START_L, COL_START_R);
    gfx_hline(BTN_START_Y, BTN_START_X, BTN_START_X+BTN_START_W-1, 0x80FF80);
    gfx_hline(BTN_START_Y+BTN_START_H-1, BTN_START_X, BTN_START_X+BTN_START_W-1, 0x204A10);
    gfx_vline(BTN_START_X, BTN_START_Y, BTN_START_Y+BTN_START_H-1, 0x80FF80);
    gfx_vline(BTN_START_X+BTN_START_W-1, BTN_START_Y, BTN_START_Y+BTN_START_H-1, 0x204A10);
    {
        const char *label = str(STR_START);
        int len = k_strlen(label);
        int tx = BTN_START_X + (BTN_START_W - len * 8) / 2;
        int ty = BTN_START_Y + (BTN_START_H - 8) / 2;
        gfx_str(tx+1, ty+1, label, COL_BLACK, 0x80000000u);
        gfx_str(tx,   ty,   label, COL_WHITE, 0x80000000u);
    }

    /* ── Window buttons ── */
    {
        int i, bx = WIN_BTN_AREA_X;
        for (i = 0; i < MAX_TB_WINS; i++) {
            if (!s_tb_wins[i].active) continue;
            /* Minimized = darker, active = normal blue */
            uint32_t c1 = s_tb_wins[i].minimized ? 0x1A3A70 : 0x2A5498;
            uint32_t c2 = s_tb_wins[i].minimized ? 0x2A5090 : 0x4070C0;
            gfx_rect_grad_h(bx, WIN_BTN_Y, WIN_BTN_W, WIN_BTN_H, c1, c2);
            /* Border */
            gfx_rect_border(bx, WIN_BTN_Y, WIN_BTN_W, WIN_BTN_H,
                            0x0A246A, 0x00000000u);
            /* Label (truncated to fit ~16 chars in 148px) */
            gfx_str(bx + 6, WIN_BTN_Y + (WIN_BTN_H - 8) / 2,
                    s_tb_wins[i].title, COL_WHITE, 0x80000000u);
            bx += WIN_BTN_W + WIN_BTN_GAP;
        }
    }

    /* System tray */
    gfx_rect_grad_h(TRAY_X, TRAY_Y, TRAY_W, TRAY_H, COL_TRAY_L, COL_TRAY_R);
    gfx_vline(TRAY_X, TRAY_Y, TRAY_Y+TRAY_H-1, COL_TASKBAR_BRD);

    /* Language indicator (read-only — change in Settings) */
    {
        const char *ls = (g_settings.lang == LANG_RU) ? "RU" : "EN";
        uint32_t lc = (g_settings.lang == LANG_RU) ? 0xFF4444 : 0x4488FF;
        gfx_str(LANG_X, LANG_Y, ls, lc, 0x80000000u);
    }

    taskbar_draw_clock();
}

void taskbar_draw_clock(void) {
    uint8_t rh, rm, rs;
    rtc_get(&rh, &rm, &rs);
    int hour = (int)rh + g_settings.tz_offset;
    if (hour >= 24) hour -= 24;
    if (hour < 0)   hour += 24;
    gfx_rect_grad_h(CLOCK_X, TRAY_Y, 48, TRAY_H, COL_TRAY_L, COL_TRAY_R);
    draw_dd(CLOCK_X,     CLOCK_Y, hour,    COL_WHITE, 0x80000000u);
    gfx_char(CLOCK_X+16, CLOCK_Y, ':', COL_WHITE, 0x80000000u);
    draw_dd(CLOCK_X+24,  CLOCK_Y, (int)rm, COL_WHITE, 0x80000000u);
}

/* ── Click handling ─────────────────────────────────────────────────────── */

void taskbar_handle_click(int x, int y) {
    /* Start button */
    if (x >= BTN_START_X && x < BTN_START_X+BTN_START_W &&
        y >= BTN_START_Y && y < BTN_START_Y+BTN_START_H) {
        startmenu_toggle();
        return;
    }

    /* Window buttons */
    {
        int i, bx = WIN_BTN_AREA_X;
        for (i = 0; i < MAX_TB_WINS; i++) {
            if (!s_tb_wins[i].active) { bx += WIN_BTN_W + WIN_BTN_GAP; continue; }
            if (x >= bx && x < bx+WIN_BTN_W &&
                y >= WIN_BTN_Y && y < WIN_BTN_Y+WIN_BTN_H) {
                if (s_win_click_cb) s_win_click_cb(s_tb_wins[i].win_id);
                return;
            }
            bx += WIN_BTN_W + WIN_BTN_GAP;
        }
    }
}

/* ── Start menu ─────────────────────────────────────────────────────────── */

int startmenu_is_open(void) { return s_menu_open; }

void startmenu_toggle(void) {
    s_menu_open = !s_menu_open;
    if (s_menu_open) startmenu_draw();
    else gfx_rect(SM_X, SM_Y, SM_W, SM_H, 0x3A6BC8);
}

void startmenu_draw(void) {
    if (!s_menu_open) return;

    gfx_rect(SM_X-1, SM_Y-1, SM_W+2, SM_H+2, COL_BLACK);
    gfx_rect_grad_h(SM_X, SM_Y, SM_LEFT_W, SM_H, 0x0A246A, 0x1A3F82);
    gfx_str(SM_X+4, SM_Y+SM_H-90, "AuraOS", COL_WHITE, 0x80000000u);
    gfx_rect(SM_X+SM_LEFT_W, SM_Y, SM_RIGHT_W, SM_H, 0xEEF4FF);

    /* User banner */
    gfx_rect_grad_h(SM_X+SM_LEFT_W, SM_Y, SM_RIGHT_W, 44, 0x1040A0, 0x3A82C8);
    gfx_str(SM_X+SM_LEFT_W+8, SM_Y+14, "User", COL_WHITE, 0x80000000u);
    gfx_hline(SM_Y+44, SM_X+SM_LEFT_W, SM_X+SM_W-1, COL_MENU_SEP);

    /* Menu items */
    int item_y = SM_Y + 48, i;
    for (i = 0; i < MENU_ITEM_COUNT; i++) {
        if (i == 5) gfx_hline(item_y-2, SM_X+SM_LEFT_W+4, SM_X+SM_W-12, COL_MENU_SEP);
        gfx_rect(SM_X+SM_LEFT_W, item_y, SM_RIGHT_W, SM_ITEM_H, 0xEEF4FF);
        gfx_rect(SM_X+SM_LEFT_W+4, item_y+4, SM_ICON_SZ, SM_ICON_SZ,
                 s_menu_items[i].icon_col);
        gfx_str(SM_X+SM_LEFT_W+4+SM_ICON_SZ+4, item_y+8,
                str(s_menu_items[i].str_id), COL_BLACK, 0x80000000u);
        item_y += SM_ITEM_H;
    }

    /* Bottom strip */
    int bot_y = SM_Y + SM_H - 34;
    gfx_hline(bot_y, SM_X+SM_LEFT_W, SM_X+SM_W-1, COL_MENU_SEP);
    gfx_rect_grad_h(SM_X+SM_LEFT_W, bot_y+1, SM_RIGHT_W, 33, 0xD0DCF0, 0xB8CCE8);
    gfx_rect(SM_X+SM_LEFT_W+4,   bot_y+6, 90, 22, 0xC0C8E0);
    gfx_str (SM_X+SM_LEFT_W+8,   bot_y+11, str(STR_SHUTDOWN), COL_BLACK, 0x80000000u);
    gfx_rect(SM_X+SM_LEFT_W+102, bot_y+6, 80, 22, 0xC0C8E0);
    gfx_str (SM_X+SM_LEFT_W+106, bot_y+11, str(STR_RESTART),  COL_BLACK, 0x80000000u);
}

void startmenu_handle_click(int x, int y) {
    if (!s_menu_open) return;

    /* Click outside menu → close */
    if (x < SM_X || x >= SM_X+SM_W || y < SM_Y || y >= SM_Y+SM_H) {
        s_menu_open = 0;
        gfx_rect(SM_X, SM_Y, SM_W, SM_H, 0x3A6BC8);
        return;
    }

    if (x >= SM_X+SM_LEFT_W && x < SM_X+SM_W) {
        int rel_y = y - (SM_Y + 48);
        if (rel_y < 0) return;

        int bot_y = SM_Y + SM_H - 34;
        if (y >= bot_y + 1) {
            if (x >= SM_X+SM_LEFT_W+4   && x < SM_X+SM_LEFT_W+94) {
                s_menu_open = 0;
                __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));
            }
            if (x >= SM_X+SM_LEFT_W+102 && x < SM_X+SM_LEFT_W+182) {
                s_menu_open = 0;
                __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));
            }
            return;
        }

        int idx = rel_y / SM_ITEM_H;
        if (idx >= 0 && idx < MENU_ITEM_COUNT) {
            s_menu_open = 0;
            gfx_rect(SM_X, SM_Y, SM_W, SM_H, 0x3A6BC8);
            if (s_menu_cb[idx]) s_menu_cb[idx]();
        }
    }
}
