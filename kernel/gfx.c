#include "gfx.h"
#include "font.h"
#include "types.h"

#define SCREEN_W   320
#define SCREEN_H   200
#define FB_ADDR    0xA0000

static volatile uint8_t *const fb = (volatile uint8_t *)FB_ADDR;

/* ── VGA DAC palette setup ────────────────────────────────────────────────────
   Each entry: R,G,B in range 0-63 (6-bit VGA values)
   These entries are loaded starting at DAC index 16.                        */
static const struct { uint8_t r, g, b; } custom_palette[] = {
    /* 16 */ { 3,  4,  5},   /* COL_DESK_DARK   #0D1117 */
    /* 17 */ { 6, 10, 17},   /* COL_DESK_MID    #1A2744 */
    /* 18 */ { 7, 14, 23},   /* COL_DESK_LIGHT  #1E3A5F */
    /* 19 */ {11, 11, 11},   /* COL_MENUBAR     #2C2C2E */
    /* 20 */ {61, 61, 61},   /* COL_MENUTEXT    #F5F5F5 */
    /* 21 */ {14, 14, 15},   /* COL_WINTITLE    #3A3A3C */
    /* 22 */ { 7,  7,  7},   /* COL_WINCONTENT  #1C1C1E */
    /* 23 */ {63, 23, 21},   /* COL_TRAFFIC_R   #FF5F57 */
    /* 24 */ {63, 47, 11},   /* COL_TRAFFIC_Y   #FFBD2E */
    /* 25 */ {10, 50, 16},   /* COL_TRAFFIC_G   #28C840 */
    /* 26 */ { 7,  7,  7},   /* COL_DOCK        #1C1C1E */
    /* 27 */ {14, 14, 15},   /* COL_DOCK_ICON   #3A3A3C */
    /* 28 */ {59, 59, 59},   /* COL_TERMTEXT    #EEEEEE */
    /* 29 */ {20, 62, 30},   /* COL_TERMGREEN   #50FA7B */
    /* 30 */ { 2, 33, 63},   /* COL_ACCENT      #0A84FF */
    /* 31 */ {63, 63, 63},   /* COL_WHITE       #FFFFFF */
    /* 32 */ {43, 43, 44},   /* COL_LGRAY       #AEAEB2 */
    /* 33 */ {24, 24, 25},   /* COL_MGRAY       #636366 */
    /* 34 */ {18, 18, 18},   /* COL_DGRAY       #48484A */
    /* 35 */ {63, 14, 12},   /* COL_RED         #FF3B30 */
    /* 36 */ {63, 53,  2},   /* COL_YELLOW      #FFD60A */
    /* 37 */ {12, 53, 18},   /* COL_GREEN       #32D74B */
    /* 38 */ {21, 21, 21},   /* COL_WINBORDER   #545456 */
    /* 39 */ {11, 15, 27},   /* COL_DESKHIGH    #2C3E6C */
    /* 40 */ { 6, 27, 51},   /* COL_FINDER      #1B6FCD */
    /* 41 */ {11, 11, 11},   /* COL_TERM_ICON   #2D2D2F */
    /* 42 */ {24, 24, 25},   /* COL_SET_ICON    #636366 */
    /* 43 */ {23, 23, 57},   /* COL_ABOUT_ICON  #5E5CE6 */
    /* 44 */ {49, 10, 10},   /* COL_DOOM_ICON   #C62828 */
    /* 45 */ {63, 63, 63},   /* COL_CURSOR      #FFFFFF */
    /* 46 */ { 7,  7,  7},   /* COL_CURSOR_BRD  #1C1C1E */
    /* 47 */ { 2, 33, 63},   /* COL_MENUSEL     #0A84FF */
    /* 48 */ {21, 21, 21},   /* COL_DOCKBORDER  #545456 */
    /* 49 */ {63, 63, 63},   /* COL_TITLEACTIVE #FFFFFF */
};

#define PALETTE_ENTRIES (sizeof(custom_palette)/sizeof(custom_palette[0]))

/* Program the VGA DAC for custom macOS-dark palette entries 16..16+N-1 */
static void set_palette(void) {
    outb(0x3C8, 16);
    for (size_t i = 0; i < PALETTE_ENTRIES; i++) {
        outb(0x3C9, custom_palette[i].r);
        outb(0x3C9, custom_palette[i].g);
        outb(0x3C9, custom_palette[i].b);
    }
}

void gfx_init(void) {
    set_palette();
    /* Clear screen to desktop dark */
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
        fb[i] = COL_DESK_DARK;
}

void gfx_pixel(int x, int y, uint8_t col) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    fb[y * SCREEN_W + x] = col;
}

uint8_t gfx_get_pixel(int x, int y) {
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return 0;
    return fb[y * SCREEN_W + x];
}

void gfx_rect(int x, int y, int w, int h, uint8_t col) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++)
            gfx_pixel(x + dx, y + dy, col);
}

void gfx_hline(int y, int x1, int x2, uint8_t col) {
    for (int x = x1; x <= x2; x++) gfx_pixel(x, y, col);
}

void gfx_vline(int x, int y1, int y2, uint8_t col) {
    for (int y = y1; y <= y2; y++) gfx_pixel(x, y, col);
}

void gfx_rect_border(int x, int y, int w, int h, uint8_t border_col, uint8_t fill_col) {
    gfx_rect(x, y, w, h, fill_col);
    gfx_hline(y,       x, x+w-1, border_col);
    gfx_hline(y+h-1,   x, x+w-1, border_col);
    gfx_vline(x,       y, y+h-1, border_col);
    gfx_vline(x+w-1,   y, y+h-1, border_col);
}

void gfx_circle_fill(int cx, int cy, int r, uint8_t col) {
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx*dx + dy*dy <= r*r)
                gfx_pixel(cx + dx, cy + dy, col);
}

void gfx_char(int x, int y, char c, uint8_t fg, uint8_t bg) {
    uint8_t idx = (uint8_t)c;
    if (idx >= 128) idx = '?';
    for (int row = 0; row < 8; row++) {
        uint8_t bits = font8x8[idx][row];
        for (int col = 0; col < 8; col++) {
            uint8_t pix = (bits & (0x80 >> col)) ? fg : bg;
            gfx_pixel(x + col, y + row, pix);
        }
    }
}

void gfx_str(int x, int y, const char *s, uint8_t fg, uint8_t bg) {
    while (*s) {
        gfx_char(x, y, *s++, fg, bg);
        x += 8;
    }
}

void gfx_str_centered(int y, const char *s, uint8_t fg, uint8_t bg, int area_x, int area_w) {
    int len = 0;
    const char *p = s;
    while (*p++) len++;
    int str_w = len * 8;
    int sx = area_x + (area_w - str_w) / 2;
    gfx_str(sx, y, s, fg, bg);
}

/* Smooth vertical gradient for desktop background */
void gfx_desktop_gradient(void) {
    /* Desktop area: y=12..166 */
    int desk_top = 12;
    int desk_bot = 166;
    int h = desk_bot - desk_top;

    for (int y = desk_top; y <= desk_bot; y++) {
        int frac = (y - desk_top) * 4 / h;  /* 0..4 */
        uint8_t col;
        if      (frac <= 1) col = COL_DESK_DARK;
        else if (frac <= 2) col = COL_DESK_MID;
        else if (frac <= 3) col = COL_DESKHIGH;
        else                col = COL_DESK_LIGHT;
        gfx_hline(y, 0, SCREEN_W - 1, col);
    }
}
