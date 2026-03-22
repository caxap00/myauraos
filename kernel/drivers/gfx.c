#include "gfx.h"
#include "font.h"
#include "types.h"

static uint32_t g_lfb;     /* linear framebuffer physical address */
static uint32_t g_pitch;   /* bytes per scan line */
static uint32_t g_bpp;     /* bits per pixel (8 or 24) */

/* ── Palette: for 8bpp fallback (Mode 13h VGA) ─────────────────────────── */
/* We don't use a palette in 24bpp mode; this is only for 8bpp fallback.   */
/* In 24bpp mode, color values are used directly as RGB.                   */

void gfx_init(uint32_t lfb, uint32_t pitch, uint32_t bpp) {
    if (lfb) {
        g_lfb   = lfb;
        g_pitch = pitch;
        g_bpp   = bpp;
    } else {
        /* Legacy fallback: read VBE params written by boot.asm at 0x9000 */
        g_lfb   = VBE_LFB_ADDR;
        g_pitch = VBE_PITCH;
        g_bpp   = VBE_BPP;
    }

    /* Clear screen to black */
    if (g_bpp == 24) {
        uint8_t *fb = (uint8_t *)g_lfb;
        uint32_t sz = g_pitch * SCREEN_H;
        for (uint32_t i = 0; i < sz; i++) fb[i] = 0;
    } else {
        uint8_t *fb = (uint8_t *)g_lfb;
        for (uint32_t i = 0; i < (uint32_t)(SCREEN_W * SCREEN_H); i++) fb[i] = 0;
    }
}

void gfx_pixel(int x, int y, uint32_t rgb) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return;
    if (g_bpp == 24) {
        uint8_t *p = (uint8_t *)g_lfb + (uint32_t)y * g_pitch + (uint32_t)x * 3;
        p[0] = (uint8_t)( rgb        & 0xFF); /* B */
        p[1] = (uint8_t)((rgb >>  8) & 0xFF); /* G */
        p[2] = (uint8_t)((rgb >> 16) & 0xFF); /* R */
    } else {
        /* 8bpp: map RGB to nearest standard palette index (crude) */
        uint8_t *p = (uint8_t *)g_lfb + (uint32_t)y * g_pitch + (uint32_t)x;
        uint8_t r = (uint8_t)((rgb >> 16) & 0xFF);
        uint8_t g_c = (uint8_t)((rgb >>  8) & 0xFF);
        uint8_t b = (uint8_t)( rgb        & 0xFF);
        /* Simple 6-8-5 quantization to standard 256-color palette */
        *p = (uint8_t)(((r / 43) * 36) + ((g_c / 43) * 6) + (b / 51) + 16);
    }
}

uint32_t gfx_get_pixel(int x, int y) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return 0;
    if (g_bpp == 24) {
        uint8_t *p = (uint8_t *)g_lfb + (uint32_t)y * g_pitch + (uint32_t)x * 3;
        return (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0];
    }
    return 0;
}

void gfx_rect(int x, int y, int w, int h, uint32_t rgb) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++)
            gfx_pixel(x + dx, y + dy, rgb);
}

void gfx_hline(int y, int x1, int x2, uint32_t rgb) {
    for (int x = x1; x <= x2; x++) gfx_pixel(x, y, rgb);
}

void gfx_vline(int x, int y1, int y2, uint32_t rgb) {
    for (int y = y1; y <= y2; y++) gfx_pixel(x, y, rgb);
}

void gfx_rect_border(int x, int y, int w, int h, uint32_t border, uint32_t fill) {
    gfx_rect(x, y, w, h, fill);
    gfx_hline(y,       x, x+w-1, border);
    gfx_hline(y+h-1,   x, x+w-1, border);
    gfx_vline(x,       y, y+h-1, border);
    gfx_vline(x+w-1,   y, y+h-1, border);
}

/* Linearly interpolate two 24-bit RGB colors at fraction t/total */
static uint32_t lerp_rgb(uint32_t c1, uint32_t c2, int t, int total) {
    if (total <= 0) return c1;
    uint32_t r = ((c1>>16&0xFF)*(total-t) + (c2>>16&0xFF)*t) / (uint32_t)total;
    uint32_t g = ((c1>> 8&0xFF)*(total-t) + (c2>> 8&0xFF)*t) / (uint32_t)total;
    uint32_t b = ((c1    &0xFF)*(total-t) + (c2    &0xFF)*t) / (uint32_t)total;
    return (r<<16)|(g<<8)|b;
}

void gfx_rect_grad_h(int x, int y, int w, int h, uint32_t left, uint32_t right) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++)
            gfx_pixel(x+dx, y+dy, lerp_rgb(left, right, dx, w));
}

void gfx_rect_grad_v(int x, int y, int w, int h, uint32_t top, uint32_t bottom) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++)
            gfx_pixel(x+dx, y+dy, lerp_rgb(top, bottom, dy, h));
}

void gfx_circle_fill(int cx, int cy, int r, uint32_t rgb) {
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx*dx + dy*dy <= r*r)
                gfx_pixel(cx+dx, cy+dy, rgb);
}

void gfx_char(int x, int y, char c, uint32_t fg, uint32_t bg) {
    uint8_t idx = (uint8_t)c;
    int trans = (bg & 0x80000000u) != 0;  /* bit31 = transparent bg sentinel */
    for (int row = 0; row < 8; row++) {
        uint8_t bits = font8x8[idx][row];
        for (int col = 0; col < 8; col++) {
            if (bits & (0x80>>col))
                gfx_pixel(x+col, y+row, fg);
            else if (!trans)
                gfx_pixel(x+col, y+row, bg);
        }
    }
}

void gfx_char_trans(int x, int y, char c, uint32_t fg) {
    uint8_t idx = (uint8_t)c;
    for (int row = 0; row < 8; row++) {
        uint8_t bits = font8x8[idx][row];
        for (int col = 0; col < 8; col++)
            if (bits & (0x80>>col))
                gfx_pixel(x+col, y+row, fg);
    }
}

void gfx_str(int x, int y, const char *s, uint32_t fg, uint32_t bg) {
    while (*s) { gfx_char(x, y, *s++, fg, bg); x += 8; }
}

void gfx_str_trans(int x, int y, const char *s, uint32_t fg) {
    while (*s) { gfx_char_trans(x, y, *s++, fg); x += 8; }
}

void gfx_str_centered(int y, const char *s, uint32_t fg, uint32_t bg, int area_x, int area_w) {
    int len = 0; const char *p = s; while (*p++) len++;
    int sx = area_x + (area_w - len * 8) / 2;
    gfx_str(sx, y, s, fg, bg);
}

void gfx_desktop_bg(void) {
    /* WinXP Bliss-style: blue gradient, lighter at top, darker at bottom */
    /* Top: #4A88C8, Bottom: #2A5A9A */
    uint32_t top_col    = 0x4A88C8;
    uint32_t bottom_col = 0x2A5A9A;
    for (int y = 0; y < SCREEN_H; y++)
        gfx_hline(y, 0, SCREEN_W-1, lerp_rgb(top_col, bottom_col, y, SCREEN_H));
}

void gfx_icon32(int x, int y, const uint32_t *bitmap, uint32_t fg, uint32_t bg_override, int use_bg) {
    for (int row = 0; row < 32; row++) {
        uint32_t bits = bitmap[row];
        for (int col = 0; col < 32; col++) {
            if (bits & (1u << (31 - col)))
                gfx_pixel(x+col, y+row, fg);
            else if (use_bg)
                gfx_pixel(x+col, y+row, bg_override);
        }
    }
}
