/*
 * doomgeneric_auraos.c – AuraOS bare-metal platform for doomgeneric
 *
 * Implements the six DG_ functions required by doomgeneric:
 *   DG_Init           – nothing (hardware already set up by kernel_main)
 *   DG_DrawFrame      – blit 320×200 RGBA buffer to VBE 1024×768 24bpp LFB
 *   DG_SleepMs        – PIT busy-wait
 *   DG_GetTicksMs     – PIT millisecond counter
 *   DG_GetKey         – PS/2 scancode → DOOM key
 *   DG_SetWindowTitle – no-op
 *
 * Entry point:  doom_run_generic()  called from doom.c / desktop.c
 */

#include "doomgeneric.h"
#include "doomkeys.h"
#include "m_argv.h"

/* AuraOS kernel headers (accessed via -Ikernel/... include paths) */
#include "types.h"
#include "pit.h"
#include "keyboard.h"
#include "gfx.h"

/* ── Screen parameters ───────────────────────────────────────────────────── */
#define DOOM_W  DOOMGENERIC_RESX   /* 320 */
#define DOOM_H  DOOMGENERIC_RESY   /* 200 */

/* ── Key queue ───────────────────────────────────────────────────────────── */
#define KEYQUEUE_SIZE 32
static unsigned short s_key_queue[KEYQUEUE_SIZE];
static unsigned int   s_kq_write = 0;
static unsigned int   s_kq_read  = 0;

/* Scancode → DOOM key mapping (PC Set 1, same as doomgeneric_soso) */
static unsigned char sc_to_doom_key(unsigned char sc)
{
    switch (sc) {
    case 0x01: return KEY_ESCAPE;
    case 0x1C: return KEY_ENTER;
    case 0x0E: return KEY_BACKSPACE;
    case 0x0F: return KEY_TAB;
    case 0x48: return KEY_UPARROW;
    case 0x50: return KEY_DOWNARROW;
    case 0x4B: return KEY_LEFTARROW;
    case 0x4D: return KEY_RIGHTARROW;
    case 0x1D: return KEY_RCTRL;   /* LCTRL = fire */
    case 0x38: return KEY_RALT;
    case 0x39: return KEY_USE;     /* SPACE = use */
    case 0x2A: return KEY_RSHIFT;  /* LSHIFT = run */
    case 0x36: return KEY_RSHIFT;  /* RSHIFT = run */
    case 0x3B: return KEY_F1;
    case 0x3C: return KEY_F2;
    case 0x3D: return KEY_F3;
    case 0x3E: return KEY_F4;
    case 0x3F: return KEY_F5;
    case 0x40: return KEY_F6;
    case 0x41: return KEY_F7;
    case 0x42: return KEY_F8;
    case 0x43: return KEY_F9;
    case 0x44: return KEY_F10;
    case 0x57: return KEY_F11;
    case 0x58: return KEY_F12;
    /* Letter keys – DOOM uses lowercase ASCII */
    case 0x1E: return 'a';
    case 0x30: return 'b';
    case 0x2E: return 'c';
    case 0x20: return 'd';
    case 0x12: return 'e';
    case 0x21: return 'f';
    case 0x22: return 'g';
    case 0x23: return 'h';
    case 0x17: return 'i';
    case 0x24: return 'j';
    case 0x25: return 'k';
    case 0x26: return 'l';
    case 0x32: return 'm';
    case 0x31: return 'n';
    case 0x18: return 'o';
    case 0x19: return 'p';
    case 0x10: return 'q';
    case 0x13: return 'r';
    case 0x1F: return 's';
    case 0x14: return 't';
    case 0x16: return 'u';
    case 0x2F: return 'v';
    case 0x11: return 'w';
    case 0x2D: return 'x';
    case 0x15: return 'y';
    case 0x2C: return 'z';
    /* Digit keys */
    case 0x02: return '1';
    case 0x03: return '2';
    case 0x04: return '3';
    case 0x05: return '4';
    case 0x06: return '5';
    case 0x07: return '6';
    case 0x08: return '7';
    case 0x09: return '8';
    case 0x0A: return '9';
    case 0x0B: return '0';
    /* Punctuation */
    case 0x0C: return KEY_MINUS;
    case 0x0D: return KEY_EQUALS;
    default:   return 0;
    }
}

static void key_enqueue(int pressed, unsigned char doom_key)
{
    unsigned short kd = (unsigned short)((pressed << 8) | doom_key);
    unsigned int   nxt = (s_kq_write + 1) % KEYQUEUE_SIZE;
    if (nxt != s_kq_read) {
        s_key_queue[s_kq_write] = kd;
        s_kq_write = nxt;
    }
}

/* Poll raw scancodes accumulated by kb_irq_handler */
static void poll_keys(void)
{
    unsigned char sc;
    while ((sc = kb_get_raw_scancode()) != 0xFF) {
        int      pressed = !(sc & 0x80);
        unsigned char make = sc & 0x7F;
        unsigned char dk   = sc_to_doom_key(make);
        if (dk) key_enqueue(pressed, dk);
    }
}

/* ── DG_ functions ───────────────────────────────────────────────────────── */

void DG_Init(void)
{
    /* Hardware already initialised by kernel_main() */
}

void DG_DrawFrame(void)
{
    /*
     * DG_ScreenBuffer: 320×200 pixels, each uint32_t = 0xAARRGGBB
     *   (red offset=16, green offset=8, blue offset=0, per i_video.c)
     *
     * VBE framebuffer: 1024×768, 24bpp, BGR byte order
     *   pixel at (x,y) = LFB + y*pitch + x*3, bytes: B, G, R
     *
     * Scale: 320→1024 (×3.2), 200→768 (×3.84)
     * We use integer arithmetic: src_x = dst_x * 320 / 1024
     */

    uint32_t lfb   = VBE_LFB_ADDR;
    uint32_t pitch = VBE_PITCH;
    uint32_t bpp   = VBE_BPP;

    pixel_t *src = DG_ScreenBuffer;
    int      dy, dx;

    if (!src || !lfb) return;

    for (dy = 0; dy < 768; dy++) {
        int      sy  = (dy * DOOM_H) / 768;
        uint8_t *row = (uint8_t *)lfb + dy * pitch;
        for (dx = 0; dx < 1024; dx++) {
            int      sx  = (dx * DOOM_W) / 1024;
            uint32_t pix = src[sy * DOOM_W + sx];
            uint8_t  r   = (uint8_t)(pix >> 16);
            uint8_t  g   = (uint8_t)(pix >>  8);
            uint8_t  b   = (uint8_t)(pix >>  0);
            if (bpp == 24) {
                uint8_t *p = row + dx * 3;
                p[0] = b; p[1] = g; p[2] = r;
            } else if (bpp == 32) {
                uint32_t *p = (uint32_t *)(row + dx * 4);
                *p = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
            }
        }
    }

    /* Also drain key events each frame */
    poll_keys();
}

void DG_SleepMs(uint32_t ms)
{
    pit_sleep_ms(ms);
}

uint32_t DG_GetTicksMs(void)
{
    return pit_get_ticks();
}

int DG_GetKey(int *pressed, unsigned char *doom_key)
{
    poll_keys();

    if (s_kq_read == s_kq_write) return 0;

    unsigned short kd = s_key_queue[s_kq_read];
    s_kq_read = (s_kq_read + 1) % KEYQUEUE_SIZE;

    *pressed  = (kd >> 8) & 0xFF;
    *doom_key = kd & 0xFF;
    return 1;
}

void DG_SetWindowTitle(const char *title)
{
    (void)title;
}

/* ── Entry point called from doom.c ─────────────────────────────────────── */

void doom_run_generic(void)
{
    /* Pass -iwad doom.wad explicitly so DOOM identifies the WAD as Doom 1
     * (retail/registered).  Without this, DOOM's IWAD search finds "doom2.wad"
     * first (our fopen stub accepts any "doom*" filename), sets gamemission=doom2,
     * then crashes with I_Error when it looks for MAP01 which doesn't exist in
     * the Doom 1 WAD embedded on disk. */
    static char *argv_doom[] = { "doom", "-iwad", "doom.wad", (char *)0 };
    doomgeneric_Create(3, argv_doom);
    for (;;) {
        doomgeneric_Tick();
    }
}
