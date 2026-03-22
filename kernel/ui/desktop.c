#include "desktop.h"
#include "taskbar.h"
#include "wallpaper.h"
#include "doom.h"
#include "gfx.h"
#include "keyboard.h"
#include "mouse.h"
#include "rtc.h"
#include "settings.h"
#include "fs.h"
#include "icons.h"
#include "string.h"
#include "types.h"
#include "net.h"

/* ── Colour constants ─────────────────────────────────────────────────────*/
#ifndef COL_TITLE_L
#define COL_TITLE_L   0x0A246A
#endif
#ifndef COL_TITLE_R
#define COL_TITLE_R   0x3A6EBF
#endif
#ifndef COL_WIN_BG
#define COL_WIN_BG    0xECE9D8
#endif
#ifndef COL_WHITE
#define COL_WHITE     0xFFFFFF
#endif
#ifndef COL_BLACK
#define COL_BLACK     0x000000
#endif
#ifndef COL_ICON_SEL
#define COL_ICON_SEL  0x316AC5
#endif

/* ── Screen geometry ──────────────────────────────────────────────────────*/
#define SCREEN_W       1024
#define SCREEN_H_PX    768
#define DESKTOP_AREA_H 728

/* ── Desktop icon list ────────────────────────────────────────────────────*/
#define ICON_COUNT    7
#define ICON_DEF_X    16
#define ICON_SZ       48
#define ICON_BMP_SZ   32
#define ICON_LABEL_DY 52

typedef struct {
    int             def_y;
    int             str_id;
    const uint32_t *bmp;
    uint32_t        col;
} desktop_icon_t;

static const desktop_icon_t s_icons[ICON_COUNT] = {
    { 16,  STR_MY_COMPUTER, icon_computer, 0xC0C8D8 },
    { 106, STR_DOCUMENTS,   icon_folder,   0xF0C040 },
    { 196, STR_RECYCLE,     icon_recycle,  0x80B0D0 },
    { 286, STR_INTERNET,    icon_internet, 0x2080E0 },
    { 376, STR_SETTINGS,    icon_settings, 0xA0A0A0 },
    { 466, STR_TERMINAL,    icon_terminal, 0x303030 },
    { 556, STR_DOOM,        icon_doom,     0xCC0000 },
};

/* Mutable icon positions (allow dragging) */
static int s_icon_x[ICON_COUNT];
static int s_icon_y[ICON_COUNT];

/* ── Window title-bar geometry ────────────────────────────────────────────*/
#define WIN_TITLE_H  24
#define BTN_SZ       16
#define CBTN_CLOSE_OFF  20
#define CBTN_MAX_OFF    38
#define CBTN_MIN_OFF    56

/* ── Default app-window geometry ──────────────────────────────────────────*/
#define DEF_WIN_W   400
#define DEF_WIN_H   260
#define DEF_WIN_X   ((SCREEN_W   - DEF_WIN_W) / 2)
#define DEF_WIN_Y   ((DESKTOP_AREA_H - DEF_WIN_H) / 2)

/* ── Default settings-window geometry ────────────────────────────────────*/
#define SWIN_W      360
#define SWIN_H      220
#define SWIN_DEF_X  ((SCREEN_W   - SWIN_W) / 2)
#define SWIN_DEF_Y  ((DESKTOP_AREA_H - SWIN_H) / 2)

/* ── Window state flags ───────────────────────────────────────────────────*/
#define WIN_NORMAL  0
#define WIN_MAX     1
#define WIN_MIN     2

/* ── Taskbar window IDs ───────────────────────────────────────────────────*/
#define WINID_GENERIC   1
#define WINID_SETTINGS  2

/* ── State ────────────────────────────────────────────────────────────────*/
static int s_selected     = -1;
static int s_prev_left    = 0;

/* Generic app window */
static int s_win_open  = 0;
static int s_win_type  = 0;
static int s_win_state = WIN_NORMAL;
static int s_win_x     = DEF_WIN_X;
static int s_win_y     = DEF_WIN_Y;
static int s_win_w     = DEF_WIN_W;
static int s_win_h     = DEF_WIN_H;
static int s_win_rx, s_win_ry, s_win_rw, s_win_rh;

/* Settings window */
static int s_swin_open  = 0;
static int s_swin_state = WIN_NORMAL;
static int s_swin_x     = SWIN_DEF_X;
static int s_swin_y     = SWIN_DEF_Y;

/* Drag state
 *   s_drag_who: -1=none, 0=generic win, 1=settings win, 2=icon, 3=sel rect */
static int s_drag_who    = -1;
static int s_drag_ox, s_drag_oy;

/* Icon drag */
static int s_icon_press   = -1;   /* icon pressed, awaiting drag/click decision */
static int s_icon_drag_idx = -1;
static int s_press_mx, s_press_my;

/* Selection rectangle */
static int s_sel_x0, s_sel_y0, s_sel_x1, s_sel_y1;

/* Mouse cursor save buffer */
#define CUR_W 8
#define CUR_H 12
static uint32_t s_cur_save[CUR_W * CUR_H];
static int      s_cur_drawn = 0;
static int      s_cur_lx = -1, s_cur_ly = -1;

/* ── Forward declarations ─────────────────────────────────────────────────*/
static void draw_icon(int idx, int selected);
static void open_app(int idx);
static void draw_window(int type);
static void draw_settings_window(void);
static void close_window(void);
static void close_settings_window(void);
static void win_toggle_max(void);
static void win_minimize(void);
static void swin_minimize(void);
static void handle_settings_click(int x, int y);
static void redraw_desktop(void);
static void redraw_icons_in_region(int rx, int ry, int rw, int rh);
static void erase_window_at(int wx, int wy, int ww, int wh);
static void draw_cursor(int x, int y);
static void erase_cursor(void);

/* ── Icon renderer ────────────────────────────────────────────────────────*/
static void draw_icon_bmp(int bx, int by, const uint32_t *bmp, uint32_t col) {
    int row, cb;
    for (row = 0; row < 32; row++) {
        uint32_t bits = bmp[row];
        for (cb = 0; cb < 32; cb++)
            if (bits & (0x80000000u >> cb))
                gfx_pixel(bx + cb, by + row, col);
    }
}

static void draw_icon(int idx, int selected) {
    const desktop_icon_t *ic = &s_icons[idx];
    int ix = s_icon_x[idx];
    int iy = s_icon_y[idx];

    /* Background fill */
    uint32_t bg;
    if (selected)
        bg = COL_ICON_SEL;
    else {
        /* match wallpaper gradient tone: upper vs lower half */
        bg = (iy < DESKTOP_AREA_H / 2) ? 0x4A80D8u : 0x3060B8u;
    }
    gfx_rect(ix-2, iy-2, ICON_SZ+4, ICON_SZ+4+16, bg);

    gfx_rect(ix, iy, ICON_SZ, ICON_SZ, ic->col);
    draw_icon_bmp(ix+(ICON_SZ-ICON_BMP_SZ)/2, iy+(ICON_SZ-ICON_BMP_SZ)/2,
                  ic->bmp, COL_BLACK);

    const char *label = str(ic->str_id);
    int llen = k_strlen(label);
    int lx = ix + (ICON_SZ - llen * 8) / 2;
    if (lx < 0) lx = 0;
    int ly = iy + ICON_LABEL_DY;
    gfx_str(lx+1, ly+1, label, COL_BLACK, 0x80000000u);
    gfx_str(lx,   ly,   label, COL_WHITE, 0x80000000u);
}

/* ── Helpers: partial redraws ─────────────────────────────────────────────*/
static void redraw_icons_in_region(int rx, int ry, int rw, int rh) {
    int i;
    for (i = 0; i < ICON_COUNT; i++) {
        int ix = s_icon_x[i] - 2;
        int iy = s_icon_y[i] - 2;
        int iw = ICON_SZ + 4;
        int ih = ICON_SZ + 4 + 16;
        if (ix + iw > rx && ix < rx + rw &&
            iy + ih > ry && iy < ry + rh)
            draw_icon(i, i == s_selected);
    }
}

/* Repaint the area that was covered by a window (or icon) — no full redraw */
static void erase_window_at(int wx, int wy, int ww, int wh) {
    /* +6 to also cover the drop shadow */
    wallpaper_draw_region(wx - 4, wy - 4, ww + 10, wh + 10);
    redraw_icons_in_region(wx - 4, wy - 4, ww + 10, wh + 10);
}

/* ── Background / full desktop redraw ────────────────────────────────────*/
static void redraw_desktop(void) {
    wallpaper_draw();
    int i;
    for (i = 0; i < ICON_COUNT; i++) draw_icon(i, i == s_selected);
}

/* ── Selection rectangle ──────────────────────────────────────────────────*/
static void draw_selection_rect(void) {
    int x0 = s_sel_x0 < s_sel_x1 ? s_sel_x0 : s_sel_x1;
    int y0 = s_sel_y0 < s_sel_y1 ? s_sel_y0 : s_sel_y1;
    int x1 = s_sel_x0 > s_sel_x1 ? s_sel_x0 : s_sel_x1;
    int y1 = s_sel_y0 > s_sel_y1 ? s_sel_y0 : s_sel_y1;
    if (x1 - x0 < 2 || y1 - y0 < 2) return;
    gfx_hline(y0, x0, x1, 0x316AC5);
    gfx_hline(y1, x0, x1, 0x316AC5);
    gfx_vline(x0, y0, y1, 0x316AC5);
    gfx_vline(x1, y0, y1, 0x316AC5);
    /* Interior: dim blue tint — draw every other row as a thin line */
    int yy;
    for (yy = y0 + 2; yy < y1 - 1; yy += 3)
        gfx_hline(yy, x0 + 1, x1 - 1, 0x204070);
}

/* Erase old selection rect by repainting wallpaper + icons in that bounding box */
static void erase_selection_rect(void) {
    int x0 = s_sel_x0 < s_sel_x1 ? s_sel_x0 : s_sel_x1;
    int y0 = s_sel_y0 < s_sel_y1 ? s_sel_y0 : s_sel_y1;
    int x1 = s_sel_x0 > s_sel_x1 ? s_sel_x0 : s_sel_x1;
    int y1 = s_sel_y0 > s_sel_y1 ? s_sel_y0 : s_sel_y1;
    if (x1 <= x0 || y1 <= y0) return;
    wallpaper_draw_region(x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2);
    redraw_icons_in_region(x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2);
    /* Redraw visible windows that overlap this rect */
    if (s_win_open && s_win_state != WIN_MIN) {
        if (s_win_x < x1 && s_win_x + s_win_w > x0 &&
            s_win_y < y1 && s_win_y + s_win_h > y0)
            draw_window(s_win_type);
    }
    if (s_swin_open && s_swin_state != WIN_MIN) {
        if (s_swin_x < x1 && s_swin_x + SWIN_W > x0 &&
            s_swin_y < y1 && s_swin_y + SWIN_H > y0)
            draw_settings_window();
    }
}

/* ── Window chrome helpers ────────────────────────────────────────────────*/
static int draw_modal(int wx, int wy, int ww, int wh,
                      const char *title, int state, int full_btns) {
    gfx_rect(wx+4, wy+4, ww, wh, 0x404040);
    gfx_rect(wx-1, wy-1, ww+2, wh+2, 0x0A246A);
    gfx_rect_grad_h(wx, wy, ww, WIN_TITLE_H, COL_TITLE_L, COL_TITLE_R);
    gfx_str(wx+8, wy+(WIN_TITLE_H-8)/2, title, COL_WHITE, 0x80000000u);

    int bx = wx + ww - CBTN_CLOSE_OFF;
    gfx_rect(bx, wy+4, BTN_SZ, BTN_SZ, 0xC04040);
    gfx_str (bx+4, wy+4+4, "X", COL_WHITE, 0x80000000u);

    if (full_btns) {
        int mx_bx = wx + ww - CBTN_MAX_OFF;
        uint32_t mc = (state == WIN_MAX) ? 0x2060C0 : 0x808080;
        gfx_rect(mx_bx, wy+4, BTN_SZ, BTN_SZ, mc);
        gfx_str (mx_bx+3, wy+4+4, "[]", COL_WHITE, 0x80000000u);

        int mn_bx = wx + ww - CBTN_MIN_OFF;
        gfx_rect(mn_bx, wy+4, BTN_SZ, BTN_SZ, 0x808080);
        gfx_str (mn_bx+4, wy+4+6, "_", COL_WHITE, 0x80000000u);
    }

    gfx_rect(wx, wy+WIN_TITLE_H, ww, wh-WIN_TITLE_H, COL_WIN_BG);
    return wy + WIN_TITLE_H;
}

static int titlebar_hit(int wx, int wy, int ww,
                        int mx, int my, int full_btns) {
    if (my < wy || my >= wy+WIN_TITLE_H) return 0;
    if (mx < wx || mx >= wx+ww)          return 0;
    if (mx >= wx+ww-CBTN_CLOSE_OFF && mx < wx+ww-4) return 3;
    if (full_btns) {
        if (mx >= wx+ww-CBTN_MAX_OFF && mx < wx+ww-CBTN_CLOSE_OFF-2) return 2;
        if (mx >= wx+ww-CBTN_MIN_OFF && mx < wx+ww-CBTN_MAX_OFF-2)   return 1;
    }
    return 4;
}

/* ── Generic window content ───────────────────────────────────────────────*/
static void draw_window(int type) {
    if (s_win_state == WIN_MIN) return;
    int wx = s_win_x, wy = s_win_y, ww = s_win_w, wh = s_win_h;
    int cy = draw_modal(wx, wy, ww, wh,
                        str(s_icons[type].str_id), s_win_state, 1);

    switch (type) {
    case 0:
        gfx_str(wx+12, cy+16, "Local Disk (C:)  [AuraFS]", COL_BLACK, 0x80000000u);
        gfx_str(wx+12, cy+36, "Size: unknown", COL_BLACK, 0x80000000u);
        if (g_fs_ready) {
            gfx_str(wx+12, cy+56, "Filesystem: ready", 0x006600, 0x80000000u);
            char nbuf[12]; k_itoa((uint32_t)g_fs_dir.num_files, nbuf);
            char line[40]; k_strcpy(line, "Files: "); k_cat(line, nbuf);
            gfx_str(wx+12, cy+76, line, COL_BLACK, 0x80000000u);
        } else {
            gfx_str(wx+12, cy+56, "Filesystem: not available", 0xAA0000, 0x80000000u);
        }
        break;
    case 1:
        gfx_str(wx+12, cy+16, "Documents folder", COL_BLACK, 0x80000000u);
        if (g_fs_ready && g_fs_dir.num_files > 0) {
            int fy = cy+36, i;
            for (i = 0; i < g_fs_dir.num_files && i < 8; i++) {
                gfx_str(wx+28, fy, g_fs_dir.entries[i].name, COL_BLACK, 0x80000000u);
                fy += 18;
            }
        } else {
            gfx_str(wx+12, cy+36, "(empty)", 0x888888, 0x80000000u);
        }
        break;
    case 2:
        gfx_str(wx+12, cy+40, "Recycle Bin is empty.", COL_BLACK, 0x80000000u);
        break;
    case 3: {
        /* ── Network Center ─────────────────────────────────────────────── */
        char nbuf[48];
        int row = cy + 8;

        /* Title */
        gfx_str(wx+12, row, "Network and Sharing Center", 0x0A246A, 0x80000000u);
        row += 18;
        gfx_hline(row, wx+8, wx+ww-8, 0xA0A8C0);
        row += 6;

        /* ── Wired (Ethernet) ─────────────────────────────────────────── */
        gfx_str(wx+12, row, "Wired (Ethernet):", COL_BLACK, 0x80000000u);
        row += 14;

        if (g_net_wired_up) {
            uint32_t status_col = g_net_dhcp_ok ? 0x006600 : 0xAA6600;
            const char *status_str = g_net_dhcp_ok ? "Connected" : "Adapter found (no IP)";
            gfx_str(wx+24, row, status_str, status_col, 0x80000000u);
            row += 13;

            gfx_str(wx+24, row, "MAC: ", COL_BLACK, 0x80000000u);
            net_mac_str(g_net_mac, nbuf);
            gfx_str(wx+24+40, row, nbuf, 0x444444, 0x80000000u);
            row += 13;

            if (g_net_dhcp_ok) {
                gfx_str(wx+24, row, "IP:  ", COL_BLACK, 0x80000000u);
                net_ip_str(g_net_ip, nbuf);
                gfx_str(wx+24+40, row, nbuf, 0x0000BB, 0x80000000u);
                row += 13;

                gfx_str(wx+24, row, "Mask:", COL_BLACK, 0x80000000u);
                net_ip_str(g_net_mask, nbuf);
                gfx_str(wx+24+40, row, nbuf, 0x444444, 0x80000000u);
                row += 13;

                gfx_str(wx+24, row, "GW:  ", COL_BLACK, 0x80000000u);
                net_ip_str(g_net_gw, nbuf);
                gfx_str(wx+24+40, row, nbuf, 0x444444, 0x80000000u);
                row += 13;
            }
        } else {
            gfx_str(wx+24, row, "Not connected (no RTL8139 found)", 0xAA0000, 0x80000000u);
            row += 13;
        }

        row += 4;
        gfx_hline(row, wx+8, wx+ww-8, 0xA0A8C0);
        row += 6;

        /* ── Wireless ─────────────────────────────────────────────────── */
        gfx_str(wx+12, row, "Wireless:", COL_BLACK, 0x80000000u);
        row += 14;

        if (g_net_wifi_present) {
            gfx_str(wx+24, row, wifi_card_name()[0] ? wifi_card_name()
                                                   : "WiFi adapter found",
                    0x006600, 0x80000000u);
            row += 13;

            /* Network list */
            int wi;
            for (wi = 0; wi < g_wifi_count && row + 13 < cy + wh - 20; wi++) {
                uint32_t nc = g_wifi_networks[wi].connected ? 0x006600 : COL_BLACK;
                /* signal bar width (max 40px) */
                int bar_w = (g_wifi_networks[wi].signal * 40) / 100;
                gfx_rect(wx+24, row+2, 40, 8, 0xC0C8E0);
                gfx_rect(wx+24, row+2, bar_w, 8,
                         g_wifi_networks[wi].signal > 60 ? 0x00AA00 : 0xCC8800);

                const char *sec = "";
                switch (g_wifi_networks[wi].security) {
                    case WIFI_SEC_OPEN: sec = "[open]"; break;
                    case WIFI_SEC_WEP:  sec = "[WEP]";  break;
                    case WIFI_SEC_WPA:  sec = "[WPA]";  break;
                    case WIFI_SEC_WPA2: sec = "[WPA2]"; break;
                }
                /* SSID */
                gfx_str(wx+70, row+2, g_wifi_networks[wi].ssid, nc, 0x80000000u);
                gfx_str(wx+70 + (k_strlen(g_wifi_networks[wi].ssid)*8) + 4,
                        row+2, sec, 0x888888, 0x80000000u);
                if (g_wifi_networks[wi].connected)
                    gfx_str(wx+ww-60, row+2, "Connected", 0x006600, 0x80000000u);
                row += 13;
            }
        } else {
            gfx_str(wx+24, row, "No wireless adapter found", 0x888888, 0x80000000u);
            row += 13;
        }
        break;
    }
    default:
        gfx_str(wx+12, cy+40, "No content available.", COL_BLACK, 0x80000000u);
        break;
    }
}

/* ── Settings window ──────────────────────────────────────────────────────*/
static void draw_settings_window(void) {
    if (s_swin_state == WIN_MIN) return;
    int wx = s_swin_x, wy = s_swin_y;
    int cy = draw_modal(wx, wy, SWIN_W, SWIN_H, str(STR_SETTINGS), WIN_NORMAL, 0);

    /* Language */
    gfx_str(wx+12, cy+16, str(STR_LANGUAGE), COL_BLACK, 0x80000000u);
    uint32_t en_c = (g_settings.lang==LANG_EN) ? 0x316AC5 : 0xC0C0C0;
    gfx_rect(wx+100, cy+12, 64, 20, en_c);
    gfx_str (wx+104, cy+16, "English", COL_WHITE, 0x80000000u);
    uint32_t ru_c = (g_settings.lang==LANG_RU) ? 0x316AC5 : 0xC0C0C0;
    gfx_rect(wx+172, cy+12, 56, 20, ru_c);
    gfx_str (wx+176, cy+16, "RU",      COL_WHITE, 0x80000000u);

    /* Timezone */
    gfx_str(wx+12, cy+52, str(STR_TIMEZONE), COL_BLACK, 0x80000000u);
    gfx_rect(wx+130, cy+48, 20, 20, 0xC0C0C0);
    gfx_str (wx+136, cy+52, "-", COL_BLACK, 0x80000000u);
    {
        char tzstr[8]; int tz = g_settings.tz_offset, pos = 0;
        if (tz >= 0) tzstr[pos++] = '+'; else { tzstr[pos++] = '-'; tz = -tz; }
        if (tz >= 10) tzstr[pos++] = '0' + tz/10;
        tzstr[pos++] = '0' + tz%10; tzstr[pos] = '\0';
        gfx_str(wx+156, cy+52, tzstr, COL_BLACK, 0x80000000u);
    }
    gfx_rect(wx+176, cy+48, 20, 20, 0xC0C0C0);
    gfx_str (wx+181, cy+52, "+", COL_BLACK, 0x80000000u);

    /* Volume */
    gfx_str(wx+12,  cy+88, str(STR_VOLUME), COL_BLACK, 0x80000000u);
    gfx_rect(wx+100, cy+84, 20, 20, 0xC0C0C0);
    gfx_str (wx+106, cy+88, "-", COL_BLACK, 0x80000000u);
    gfx_rect(wx+124, cy+88, 100, 12, 0xA0A0A0);
    gfx_rect(wx+124, cy+88, g_settings.volume, 12, 0x2060C0);
    gfx_rect(wx+228, cy+84, 20, 20, 0xC0C0C0);
    gfx_str (wx+233, cy+88, "+", COL_BLACK, 0x80000000u);

    /* Wallpaper selector */
    gfx_str(wx+12, cy+120, str(STR_WALLPAPER), COL_BLACK, 0x80000000u);
    gfx_rect(wx+108, cy+116, 20, 20, 0xC0C0C0);
    gfx_str (wx+114, cy+120, "<", COL_BLACK, 0x80000000u);
    {
        char wbuf[8];
        int wi = g_settings.wallpaper + 1;   /* show as 1-based */
        wbuf[0] = '0' + (char)wi;
        wbuf[1] = '/';
        wbuf[2] = '0' + (char)WP_COUNT;
        wbuf[3] = '\0';
        gfx_str(wx+132, cy+120, wbuf, COL_BLACK, 0x80000000u);
    }
    gfx_rect(wx+160, cy+116, 20, 20, 0xC0C0C0);
    gfx_str (wx+165, cy+120, ">", COL_BLACK, 0x80000000u);

    /* OK / Cancel / Apply */
    int btn_y = cy + SWIN_H - WIN_TITLE_H - 36;
    gfx_rect(wx+36,  btn_y, 60, 24, 0xC0C8E0);
    gfx_str (wx+52,  btn_y+8, str(STR_OK),     COL_BLACK, 0x80000000u);
    gfx_rect(wx+106, btn_y, 72, 24, 0xC0C8E0);
    gfx_str (wx+118, btn_y+8, str(STR_CANCEL), COL_BLACK, 0x80000000u);
    gfx_rect(wx+188, btn_y, 72, 24, 0xC0C8E0);
    gfx_str (wx+200, btn_y+8, str(STR_APPLY),  COL_BLACK, 0x80000000u);
}

/* ── Window open / close / min / max ─────────────────────────────────────*/
static void open_app(int idx) {
    if (idx == 4) {   /* Settings */
        s_swin_open  = 1;
        s_swin_state = WIN_NORMAL;
        s_swin_x = SWIN_DEF_X;
        s_swin_y = SWIN_DEF_Y;
        taskbar_win_add(WINID_SETTINGS, str(STR_SETTINGS));
        draw_settings_window();
        taskbar_draw();
        return;
    }
    if (idx == 5) {   /* Terminal */
        extern void shell_run_window(int, int, int, int);
        shell_run_window(DEF_WIN_X - 50, DEF_WIN_Y - 20, 500, 340);
        desktop_draw();
        return;
    }
    if (idx == 6) {   /* DOOM */
        doom_run();
        desktop_draw();
        return;
    }
    s_win_open  = 1;
    s_win_type  = idx;
    s_win_state = WIN_NORMAL;
    /* Network Center gets a larger window */
    if (idx == 3) {
        s_win_w = 480;
        s_win_h = 340;
        s_win_x = (SCREEN_W   - s_win_w) / 2;
        s_win_y = (DESKTOP_AREA_H - s_win_h) / 2;
    } else {
        s_win_x = DEF_WIN_X;
        s_win_y = DEF_WIN_Y;
        s_win_w = DEF_WIN_W;
        s_win_h = DEF_WIN_H;
    }
    taskbar_win_add(WINID_GENERIC, str(s_icons[idx].str_id));
    draw_window(idx);
    taskbar_draw();
}

static void close_window(void) {
    s_win_open  = 0;
    s_win_state = WIN_NORMAL;
    s_drag_who  = -1;
    taskbar_win_remove(WINID_GENERIC);
    redraw_desktop();
    taskbar_draw();
}

static void close_settings_window(void) {
    s_swin_open  = 0;
    s_swin_state = WIN_NORMAL;
    s_drag_who   = -1;
    taskbar_win_remove(WINID_SETTINGS);
    redraw_desktop();
    if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
    taskbar_draw();
}

static void win_toggle_max(void) {
    if (s_win_state == WIN_MAX) {
        s_win_x = s_win_rx; s_win_y = s_win_ry;
        s_win_w = s_win_rw; s_win_h = s_win_rh;
        s_win_state = WIN_NORMAL;
    } else {
        s_win_rx = s_win_x; s_win_ry = s_win_y;
        s_win_rw = s_win_w; s_win_rh = s_win_h;
        s_win_x = 0; s_win_y = 0;
        s_win_w = SCREEN_W; s_win_h = DESKTOP_AREA_H;
        s_win_state = WIN_MAX;
    }
    redraw_desktop();
    if (s_swin_open && s_swin_state != WIN_MIN) draw_settings_window();
    draw_window(s_win_type);
    taskbar_draw();
}

static void win_minimize(void) {
    s_win_state = WIN_MIN;
    s_drag_who  = -1;
    taskbar_win_set_minimized(WINID_GENERIC, 1);
    redraw_desktop();
    if (s_swin_open && s_swin_state != WIN_MIN) draw_settings_window();
    taskbar_draw();
}

static void swin_minimize(void) {
    s_swin_state = WIN_MIN;
    s_drag_who   = -1;
    taskbar_win_set_minimized(WINID_SETTINGS, 1);
    redraw_desktop();
    if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
    taskbar_draw();
}

static void on_taskbar_win_click(int win_id) {
    if (win_id == WINID_GENERIC && s_win_open) {
        if (s_win_state == WIN_MIN) {
            s_win_state = WIN_NORMAL;
            taskbar_win_set_minimized(WINID_GENERIC, 0);
            redraw_desktop();
            if (s_swin_open && s_swin_state != WIN_MIN) draw_settings_window();
            draw_window(s_win_type);
            taskbar_draw();
        } else {
            win_minimize();
        }
        return;
    }
    if (win_id == WINID_SETTINGS && s_swin_open) {
        if (s_swin_state == WIN_MIN) {
            s_swin_state = WIN_NORMAL;
            taskbar_win_set_minimized(WINID_SETTINGS, 0);
            redraw_desktop();
            if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
            draw_settings_window();
            taskbar_draw();
        } else {
            swin_minimize();
        }
    }
}

/* ── Settings click handler ───────────────────────────────────────────────*/
static void handle_settings_click(int x, int y) {
    int wx = s_swin_x, wy = s_swin_y;
    int cy = wy + WIN_TITLE_H;

    /* Language */
    if (x >= wx+100 && x < wx+164 && y >= cy+12 && y < cy+32) {
        g_settings.lang = LANG_EN;
        draw_settings_window(); taskbar_draw(); return;
    }
    if (x >= wx+172 && x < wx+228 && y >= cy+12 && y < cy+32) {
        g_settings.lang = LANG_RU;
        draw_settings_window(); taskbar_draw(); return;
    }
    /* Timezone */
    if (x >= wx+130 && x < wx+150 && y >= cy+48 && y < cy+68) {
        if (g_settings.tz_offset > -12) g_settings.tz_offset--;
        draw_settings_window(); return;
    }
    if (x >= wx+176 && x < wx+196 && y >= cy+48 && y < cy+68) {
        if (g_settings.tz_offset < 14) g_settings.tz_offset++;
        draw_settings_window(); return;
    }
    /* Volume */
    if (x >= wx+100 && x < wx+120 && y >= cy+84 && y < cy+104) {
        if (g_settings.volume >= 5) g_settings.volume -= 5;
        draw_settings_window(); return;
    }
    if (x >= wx+228 && x < wx+248 && y >= cy+84 && y < cy+104) {
        if (g_settings.volume <= 95) g_settings.volume += 5;
        draw_settings_window(); return;
    }
    /* Wallpaper < */
    if (x >= wx+108 && x < wx+128 && y >= cy+116 && y < cy+136) {
        int nw = g_settings.wallpaper - 1;
        if (nw < 0) nw = WP_COUNT - 1;
        g_settings.wallpaper = nw;
        wallpaper_set(nw);
        redraw_desktop();
        if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
        draw_settings_window();
        taskbar_draw(); return;
    }
    /* Wallpaper > */
    if (x >= wx+160 && x < wx+180 && y >= cy+116 && y < cy+136) {
        int nw = g_settings.wallpaper + 1;
        if (nw >= WP_COUNT) nw = 0;
        g_settings.wallpaper = nw;
        wallpaper_set(nw);
        redraw_desktop();
        if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
        draw_settings_window();
        taskbar_draw(); return;
    }
    /* Bottom buttons */
    int btn_y = cy + SWIN_H - WIN_TITLE_H - 36;
    if (y >= btn_y && y < btn_y+24) {
        if (x >= wx+36  && x < wx+96)  { close_settings_window(); return; }
        if (x >= wx+106 && x < wx+178) { close_settings_window(); return; }
        if (x >= wx+188 && x < wx+260) { taskbar_draw_clock(); draw_settings_window(); return; }
    }
}

/* ── Public: desktop_handle_click ─────────────────────────────────────────*/
void desktop_handle_click(int x, int y) {
    /* Settings window */
    if (s_swin_open && s_swin_state != WIN_MIN) {
        int hit = titlebar_hit(s_swin_x, s_swin_y, SWIN_W, x, y, 0);
        if (hit == 3) { close_settings_window(); return; }
        if (hit == 1) { swin_minimize(); return; }
        if (hit == 4) {
            s_drag_who = 1;
            s_drag_ox = x - s_swin_x;
            s_drag_oy = y - s_swin_y;
            return;
        }
        if (x >= s_swin_x && x < s_swin_x+SWIN_W &&
            y >= s_swin_y && y < s_swin_y+SWIN_H) {
            handle_settings_click(x, y);
            return;
        }
    }

    /* Generic window */
    if (s_win_open && s_win_state != WIN_MIN) {
        int hit = titlebar_hit(s_win_x, s_win_y, s_win_w, x, y, 1);
        if (hit == 3) { close_window(); return; }
        if (hit == 2) { win_toggle_max(); return; }
        if (hit == 1) { win_minimize(); return; }
        if (hit == 4 && s_win_state != WIN_MAX) {
            s_drag_who = 0;
            s_drag_ox = x - s_win_x;
            s_drag_oy = y - s_win_y;
            return;
        }
        if (x >= s_win_x && x < s_win_x+s_win_w &&
            y >= s_win_y && y < s_win_y+s_win_h)
            return;
    }

    /* Desktop icons — record press; drag/open decided on move/release */
    {
        int i;
        for (i = 0; i < ICON_COUNT; i++) {
            int ix = s_icon_x[i], iy = s_icon_y[i];
            if (x >= ix && x < ix+ICON_SZ && y >= iy && y < iy+ICON_SZ+14) {
                if (s_selected != i && s_selected >= 0)
                    draw_icon(s_selected, 0);
                s_selected  = i;
                draw_icon(i, 1);
                s_icon_press = i;
                s_press_mx   = x;
                s_press_my   = y;
                return;
            }
        }
    }

    /* Click on empty desktop → start selection rectangle */
    if (s_selected >= 0) { draw_icon(s_selected, 0); s_selected = -1; }
    s_drag_who = 3;
    s_sel_x0 = s_sel_x1 = x;
    s_sel_y0 = s_sel_y1 = y;
}

/* ── Mouse cursor ─────────────────────────────────────────────────────────*/
static const uint8_t s_cursor_shape[CUR_H] = {
    0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE,
    0xF8, 0xD8, 0x8C, 0x0C, 0x06, 0x00
};

static void draw_cursor(int x, int y) {
    int r, c;
    for (r = 0; r < CUR_H; r++) {
        int py = y + r;
        if (py < 0 || py >= SCREEN_H_PX) continue;
        for (c = 0; c < CUR_W; c++) {
            int px = x + c;
            if (px < 0 || px >= SCREEN_W) continue;
            if (s_cursor_shape[r] & (0x80u >> c)) {
                s_cur_save[r*CUR_W+c] = gfx_get_pixel(px, py);
                uint32_t col = 0xFFFFFF;
                uint8_t mask = s_cursor_shape[r];
                int is_edge = 0;
                if (c > 0        && !(mask & (0x80u>>(c-1)))) is_edge = 1;
                if (c < 7        && !(mask & (0x80u>>(c+1)))) is_edge = 1;
                if (r > 0        && !(s_cursor_shape[r-1] & (0x80u>>c))) is_edge = 1;
                if (r < CUR_H-1  && !(s_cursor_shape[r+1] & (0x80u>>c))) is_edge = 1;
                if (is_edge) col = 0x000000;
                gfx_pixel(px, py, col);
            }
        }
    }
    s_cur_drawn = 1; s_cur_lx = x; s_cur_ly = y;
}

static void erase_cursor(void) {
    if (!s_cur_drawn) return;
    int r, c;
    for (r = 0; r < CUR_H; r++) {
        int py = s_cur_ly + r;
        if (py < 0 || py >= SCREEN_H_PX) continue;
        for (c = 0; c < CUR_W; c++) {
            int px = s_cur_lx + c;
            if (px < 0 || px >= SCREEN_W) continue;
            if (s_cursor_shape[r] & (0x80u >> c))
                gfx_pixel(px, py, s_cur_save[r*CUR_W+c]);
        }
    }
    s_cur_drawn = 0;
}

/* ── START-menu callbacks ─────────────────────────────────────────────────*/
static void smcb_terminal(void) { open_app(5); }
static void smcb_internet(void) { desktop_draw(); open_app(3); }
static void smcb_settings(void) { desktop_draw(); open_app(4); }
static void smcb_doom(void)     { desktop_draw(); open_app(6); }
static void smcb_language(void) { desktop_draw(); open_app(4); }

/* ── Public: desktop_init ─────────────────────────────────────────────────*/
void desktop_init(void) {
    int i;
    s_selected   = -1;
    s_win_open   = 0;
    s_swin_open  = 0;
    s_win_state  = WIN_NORMAL;
    s_swin_state = WIN_NORMAL;
    s_drag_who   = -1;
    s_icon_press  = -1;
    s_icon_drag_idx = -1;
    s_cur_drawn  = 0;
    s_win_x = DEF_WIN_X; s_win_y = DEF_WIN_Y;
    s_win_w = DEF_WIN_W; s_win_h = DEF_WIN_H;
    s_swin_x = SWIN_DEF_X; s_swin_y = SWIN_DEF_Y;

    for (i = 0; i < ICON_COUNT; i++) {
        s_icon_x[i] = ICON_DEF_X;
        s_icon_y[i] = s_icons[i].def_y;
    }

    taskbar_init();
    taskbar_set_menu_cb(0, smcb_terminal);
    taskbar_set_menu_cb(1, smcb_internet);
    taskbar_set_menu_cb(2, smcb_settings);
    taskbar_set_menu_cb(3, smcb_doom);
    taskbar_set_menu_cb(4, smcb_language);
    taskbar_set_win_click_cb(on_taskbar_win_click);

    wallpaper_load_all();
    wallpaper_set(g_settings.wallpaper);
}

/* ── Public: desktop_draw ─────────────────────────────────────────────────*/
void desktop_draw(void) {
    redraw_desktop();
    if (s_win_open  && s_win_state  != WIN_MIN) draw_window(s_win_type);
    if (s_swin_open && s_swin_state != WIN_MIN) draw_settings_window();
    taskbar_draw();
}

/* ── Public: desktop_run ──────────────────────────────────────────────────*/
void desktop_run(void) {
    desktop_draw();

    uint32_t clock_tick = 0;

    for (;;) {
        clock_tick++;
        if (clock_tick >= 200000) {
            clock_tick = 0;
            erase_cursor();
            taskbar_draw_clock();
            draw_cursor(mouse_state.x, mouse_state.y);
        }

        int mx = mouse_state.x;
        int my = mouse_state.y;

        if (mx != s_cur_lx || my != s_cur_ly) {
            erase_cursor();
            draw_cursor(mx, my);
        }

        int cur_left = mouse_state.left;

        /* ── Button HELD ── */
        if (cur_left && s_prev_left) {

            /* ── Check if icon press should become a drag ── */
            if (s_icon_press >= 0 && s_drag_who == -1) {
                int dx = mx - s_press_mx;
                int dy = my - s_press_my;
                if (dx*dx + dy*dy > 16) {
                    s_drag_who       = 2;
                    s_icon_drag_idx  = s_icon_press;
                    s_icon_press     = -1;
                    s_drag_ox = mx - s_icon_x[s_icon_drag_idx];
                    s_drag_oy = my - s_icon_y[s_icon_drag_idx];
                }
            }

            /* ── Window drag ── */
            if (s_drag_who == 0 && s_win_open && s_win_state == WIN_NORMAL) {
                int nx = mx - s_drag_ox;
                int ny = my - s_drag_oy;
                if (nx < 0) nx = 0;
                if (ny < 0) ny = 0;
                if (nx + s_win_w > SCREEN_W)       nx = SCREEN_W       - s_win_w;
                if (ny + s_win_h > DESKTOP_AREA_H) ny = DESKTOP_AREA_H - s_win_h;
                if (nx != s_win_x || ny != s_win_y) {
                    erase_cursor();
                    /* Fast partial erase: only repaint old window area */
                    erase_window_at(s_win_x, s_win_y, s_win_w, s_win_h);
                    s_win_x = nx; s_win_y = ny;
                    if (s_swin_open && s_swin_state != WIN_MIN) draw_settings_window();
                    draw_window(s_win_type);
                    taskbar_draw();
                    draw_cursor(mx, my);
                }
            }

            /* ── Settings window drag ── */
            else if (s_drag_who == 1 && s_swin_open && s_swin_state == WIN_NORMAL) {
                int nx = mx - s_drag_ox;
                int ny = my - s_drag_oy;
                if (nx < 0) nx = 0;
                if (ny < 0) ny = 0;
                if (nx + SWIN_W > SCREEN_W)       nx = SCREEN_W       - SWIN_W;
                if (ny + SWIN_H > DESKTOP_AREA_H) ny = DESKTOP_AREA_H - SWIN_H;
                if (nx != s_swin_x || ny != s_swin_y) {
                    erase_cursor();
                    erase_window_at(s_swin_x, s_swin_y, SWIN_W, SWIN_H);
                    s_swin_x = nx; s_swin_y = ny;
                    if (s_win_open && s_win_state != WIN_MIN) draw_window(s_win_type);
                    draw_settings_window();
                    taskbar_draw();
                    draw_cursor(mx, my);
                }
            }

            /* ── Icon drag ── */
            else if (s_drag_who == 2) {
                int nx = mx - s_drag_ox;
                int ny = my - s_drag_oy;
                if (nx < 0) nx = 0;
                if (ny < 0) ny = 0;
                if (nx + ICON_SZ > SCREEN_W)       nx = SCREEN_W       - ICON_SZ;
                if (ny + ICON_SZ > DESKTOP_AREA_H) ny = DESKTOP_AREA_H - ICON_SZ;
                int idx = s_icon_drag_idx;
                if (nx != s_icon_x[idx] || ny != s_icon_y[idx]) {
                    erase_cursor();
                    erase_window_at(s_icon_x[idx] - 2, s_icon_y[idx] - 2,
                                    ICON_SZ + 4, ICON_SZ + 4 + 16);
                    s_icon_x[idx] = nx;
                    s_icon_y[idx] = ny;
                    draw_icon(idx, 1);
                    draw_cursor(mx, my);
                }
            }

            /* ── Selection rectangle ── */
            else if (s_drag_who == 3) {
                if (mx != s_sel_x1 || my != s_sel_y1) {
                    erase_cursor();
                    erase_selection_rect();
                    s_sel_x1 = mx; s_sel_y1 = my;
                    draw_selection_rect();
                    draw_cursor(mx, my);
                }
            }
        }

        /* ── Button PRESS (0→1) ── */
        if (cur_left && !s_prev_left) {
            s_prev_left = 1;
            erase_cursor();

            if (startmenu_is_open()) {
                startmenu_handle_click(mx, my);
            } else if (my >= TASKBAR_Y) {
                taskbar_handle_click(mx, my);
            } else {
                desktop_handle_click(mx, my);
            }

            if (startmenu_is_open()) startmenu_draw();
            draw_cursor(mx, my);

        } else if (!cur_left) {
            /* ── Button RELEASE ── */
            if (s_prev_left) {
                /* Icon click (no drag): open the app */
                if (s_icon_press >= 0) {
                    int idx = s_icon_press;
                    s_icon_press = -1;
                    open_app(idx);
                }
                /* End selection rectangle */
                if (s_drag_who == 3) {
                    erase_cursor();
                    erase_selection_rect();
                    draw_cursor(mx, my);
                }
                s_drag_who      = -1;
                s_icon_drag_idx = -1;
            }
            s_prev_left = 0;
        }

        /* ── Keyboard ── */
        int key = kb_getkey_nowait();
        if (key) {
            if (key == KEY_ESC) {
                if (startmenu_is_open()) {
                    startmenu_toggle();
                    desktop_draw();
                } else if (s_swin_open) {
                    close_settings_window();
                } else if (s_win_open) {
                    close_window();
                }
            }
        }
    }
}
