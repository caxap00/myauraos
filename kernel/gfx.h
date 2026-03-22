#ifndef GFX_H
#define GFX_H

#include "types.h"

/* ── VGA Mode 13h: 320x200, 1 byte per pixel, framebuffer at 0xA0000 ─────── */

/* ── Palette color indices (custom macOS-dark palette) ──────────────────── */
#define COL_BLACK       0    /* standard VGA black */
#define COL_DESK_DARK   16   /* desktop gradient dark  #0D1117 */
#define COL_DESK_MID    17   /* desktop gradient mid   #1A2744 */
#define COL_DESK_LIGHT  18   /* desktop gradient light #1E3A5F */
#define COL_MENUBAR     19   /* menu bar dark gray     #2C2C2E */
#define COL_MENUTEXT    20   /* menu text/white        #F5F5F5 */
#define COL_WINTITLE    21   /* window title bar       #3A3A3C */
#define COL_WINCONTENT  22   /* terminal bg            #1C1C1E */
#define COL_TRAFFIC_R   23   /* traffic light red      #FF5F57 */
#define COL_TRAFFIC_Y   24   /* traffic light yellow   #FFBD2E */
#define COL_TRAFFIC_G   25   /* traffic light green    #28C840 */
#define COL_DOCK        26   /* dock background        #1C1C1E */
#define COL_DOCK_ICON   27   /* dock icon bg           #3A3A3C */
#define COL_TERMTEXT    28   /* terminal text          #EEEEEE */
#define COL_TERMGREEN   29   /* prompt green           #50FA7B */
#define COL_ACCENT      30   /* macOS blue accent      #0A84FF */
#define COL_WHITE       31   /* pure white             #FFFFFF */
#define COL_LGRAY       32   /* light gray             #AEAEB2 */
#define COL_MGRAY       33   /* medium gray            #636366 */
#define COL_DGRAY       34   /* dark gray              #48484A */
#define COL_RED         35   /* error red              #FF3B30 */
#define COL_YELLOW      36   /* warning yellow         #FFD60A */
#define COL_GREEN       37   /* success green          #32D74B */
#define COL_WINBORDER   38   /* window border          #545456 */
#define COL_DESKHIGH    39   /* desktop highlight      #2C3E6C */
#define COL_FINDER      40   /* Finder icon blue       #1B6FCD */
#define COL_TERM_ICON   41   /* Terminal icon dark     #2D2D2F */
#define COL_SET_ICON    42   /* Settings icon gray     #636366 */
#define COL_ABOUT_ICON  43   /* About icon purple      #5E5CE6 */
#define COL_DOOM_ICON   44   /* DOOM icon red          #C62828 */
#define COL_CURSOR      45   /* Mouse cursor white     #FFFFFF */
#define COL_CURSOR_BRD  46   /* Mouse cursor border    #1C1C1E */
#define COL_MENUSEL     47   /* Menu item selected     #0A84FF */
#define COL_DOCKBORDER  48   /* Dock top border        #545456 */
#define COL_TITLEACTIVE 49   /* Active title text      #FFFFFF */

void gfx_init(void);
void gfx_pixel(int x, int y, uint8_t col);
uint8_t gfx_get_pixel(int x, int y);
void gfx_rect(int x, int y, int w, int h, uint8_t col);
void gfx_hline(int y, int x1, int x2, uint8_t col);
void gfx_vline(int x, int y1, int y2, uint8_t col);
void gfx_rect_border(int x, int y, int w, int h, uint8_t border_col, uint8_t fill_col);
void gfx_circle_fill(int cx, int cy, int r, uint8_t col);
void gfx_char(int x, int y, char c, uint8_t fg, uint8_t bg);
void gfx_str(int x, int y, const char *s, uint8_t fg, uint8_t bg);
void gfx_str_centered(int y, const char *s, uint8_t fg, uint8_t bg, int area_x, int area_w);
void gfx_desktop_gradient(void);

#endif /* GFX_H */
