#ifndef GFX_H
#define GFX_H

#include "types.h"

/* Screen dimensions (VBE 1024x768) */
#define SCREEN_W  1024
#define SCREEN_H  768

/* ── Windows XP Luna color palette (24-bit RGB 0x00RRGGBB) ──────────────── */
#define COL_DESKTOP      0x3A6EA5
#define COL_TASKBAR_L    0x1F5080
#define COL_TASKBAR_R    0x3A8ECA
#define COL_TASKBAR_BRD  0x0A246A
#define COL_START_L      0x1E8019
#define COL_START_R      0x6CCB36
#define COL_TITLE_L      0x0A246A
#define COL_TITLE_R      0x9BBFEA
#define COL_TITLE_I_L    0x7A96DF
#define COL_TITLE_I_R    0xC3D5F1
#define COL_WIN_BG       0xECE9D8
#define COL_WIN_BRD      0x0055E5
#define COL_WIN_BRD2     0x7F9DB9
#define COL_LGRAY        0xD4D0C8
#define COL_MGRAY        0x808080
#define COL_DGRAY        0x404040
#define COL_BLACK        0x000000
#define COL_WHITE        0xFFFFFF
#define COL_HIGHLIGHT    0x316AC5
#define COL_HIGHLIGHT_T  0xC1D2EE
#define COL_TRAY_BG      0x1A6FCA
#define COL_TRAY_BRD     0x1B5FA3
#define COL_MENU_BG      0xF5F4EE
#define COL_MENU_SEP     0xC3C3C3
#define COL_SHADOW       0x808080
#define COL_ICON_BG      0x3A6EA5
#define COL_ICON_SEL     0x316AC5
#define COL_STATUS_BG    0xECE9D8
#define COL_TERM_BG      0x000000
#define COL_TERM_FG      0xC0C0C0
#define COL_TERM_GREEN   0x00FF00
#define COL_TERM_CYAN    0x00FFFF
#define COL_TERM_RED     0xFF6060
#define COL_TERM_YELLOW  0xFFFF00
#define COL_ERROR        0xFF0000

/* gfx_init: pass framebuffer params (from Multiboot1 or legacy VBE).
 * If lfb == 0, falls back to VBE params at physical 0x9000.           */
void gfx_init(uint32_t lfb, uint32_t pitch, uint32_t bpp);

void gfx_pixel(int x, int y, uint32_t rgb);
uint32_t gfx_get_pixel(int x, int y);
void gfx_rect(int x, int y, int w, int h, uint32_t rgb);
void gfx_hline(int y, int x1, int x2, uint32_t rgb);
void gfx_vline(int x, int y1, int y2, uint32_t rgb);
void gfx_rect_border(int x, int y, int w, int h, uint32_t border, uint32_t fill);
void gfx_rect_grad_h(int x, int y, int w, int h, uint32_t left, uint32_t right);
void gfx_rect_grad_v(int x, int y, int w, int h, uint32_t top, uint32_t bottom);
void gfx_circle_fill(int cx, int cy, int r, uint32_t rgb);
void gfx_char(int x, int y, char c, uint32_t fg, uint32_t bg);
void gfx_char_trans(int x, int y, char c, uint32_t fg);
void gfx_str(int x, int y, const char *s, uint32_t fg, uint32_t bg);
void gfx_str_trans(int x, int y, const char *s, uint32_t fg);
void gfx_str_centered(int y, const char *s, uint32_t fg, uint32_t bg, int area_x, int area_w);
void gfx_desktop_bg(void);
void gfx_icon32(int x, int y, const uint32_t *bitmap, uint32_t fg, uint32_t bg_override, int use_bg);

#endif
