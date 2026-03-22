/* ============================================================================
 * kernel/ui/doom.c — AuraOS DOOM
 *
 * Wolfenstein-3D style raycaster driven by real DOOM.WAD data (E1M1).
 *
 * On first launch:
 *   1. Loads WAD lump directory + PLAYPAL + COLORMAP via ATA.
 *   2. Loads DOOM E1M1 map geometry (vertices, linedefs, sectors).
 *   3. Converts the map to a 64x64 grid for raycasting.
 *   4. Positions the player at the true Player 1 start.
 *
 * Rendering:
 *   View:   1024 x 688 px  (full width, below menu bar)
 *   HUD:    1024 x  40 px  (y = 688..727)
 *   Rays:   256 columns, each 4 px wide
 *   Colors: DOOM PLAYPAL + COLORMAP for correct palette + distance fog
 *
 * Controls: W/S = move forward/back,  A/D = turn,  ESC = exit
 * ============================================================================ */

#include "doom.h"
#include "doom_wad.h"
#include "gfx.h"
#include "keyboard.h"
#include "string.h"
#include "types.h"

/* ── Screen geometry ─────────────────────────────────────────────────────── */
#define SCREEN_W    1024
#define SCREEN_H     768
#define VIEW_H       688
#define HUD_Y        688
#define HUD_H         40
#define CENTER_Y     (VIEW_H / 2)   /* 344 */
#define COLS         256            /* ray columns                           */
#define COL_W          4            /* pixels per column                     */

/* ── WAD initialisation guard ───────────────────────────────────────────── */
static int s_wad_done = 0;

/* ── Player state ────────────────────────────────────────────────────────── */
static float g_px, g_py;           /* world position (grid units)           */
static float g_pdx, g_pdy;         /* view direction (unit vector)          */
static float g_plx, g_ply;         /* camera plane (perp to dir, |p|~0.577) */
static int   g_health, g_ammo, g_kills;

/* ── x87 FPU helpers ─────────────────────────────────────────────────────── */
static float d_sinf(float a) { float r; __asm__ volatile("fsin":"=t"(r):"0"(a)); return r; }
static float d_cosf(float a) { float r; __asm__ volatile("fcos":"=t"(r):"0"(a)); return r; }
static float d_fabsf(float a) { return a < 0.0f ? -a : a; }

/* ── Grid helpers ────────────────────────────────────────────────────────── */
static int grid_at(int mx, int my) {
    if ((unsigned)mx >= GRID_W || (unsigned)my >= GRID_H) return 1;
    return G_MAP_GRID[my][mx];     /* grid[row=y][col=x] */
}
static int grid_solid(int mx, int my) {
    int v = grid_at(mx, my);
    return (v == 1 || v == 3);     /* 1=solid wall  3=special-sector wall   */
}

/* ── Menu state ──────────────────────────────────────────────────────────── */
#define MENU_ITEMS   3
static const char *s_menu_labels[MENU_ITEMS] = {
    "New Game", "Options", "Quit"
};
static int s_menu_sel = 0;    /* 0 = New Game */

/* ─────────────────────────────────────────────────────────────────────────── *
 *  TITLE SCREEN  — displays the real DOOM TITLEPIC from the WAD
 * ─────────────────────────────────────────────────────────────────────────── */
static void doom_title(void) {

    if (!g_wad_ready) {
        /* Loading screen: red gradient + spinner text */
        for (int y = 0; y < SCREEN_H; y++) {
            uint32_t r = (uint32_t)(130 - y / 9);
            gfx_hline(y, 0, SCREEN_W - 1, (r << 16) | 0x0808u);
        }
        /* Thick "DOOM" letters as fallback */
        static const char ttl[5] = "DOOM";
        int tx = SCREEN_W / 2 - 84, ty = 260;
        for (int i = 0; i < 4; i++)
            for (int oy = -4; oy <= 4; oy++)
                for (int ox = -4; ox <= 4; ox++)
                    gfx_char(tx + i * 56 + ox, ty + oy,
                             ttl[i], 0xFF2222u, 0x80000000u);
        gfx_str_centered(ty + 70, "Loading DOOM.WAD from disk...",
                         0xFFFF88u, 0x80000000u, 0, SCREEN_W);
        gfx_str_centered(ty + 90, "Reading WAD directory + PLAYPAL + E1M1 map",
                         0xAAAAAu, 0x80000000u, 0, SCREEN_W);
        return;
    }

    /* ── Display actual TITLEPIC from the WAD ── */
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x000000u);

    int pw = 0, ph = 0;
    int titlepic = wad_find_lump("TITLEPIC");
    if (titlepic >= 0 && wad_decode_pic(titlepic, &pw, &ph) && pw > 0 && ph > 0) {
        /* Scale to fill screen: 320x200 -> use scale=3 → 960x600, centred */
        int sc = 3;
        int ox = (SCREEN_W  - pw * sc) / 2;
        int oy = (SCREEN_H  - ph * sc) / 2;
        if (ox < 0) ox = 0;
        if (oy < 0) oy = 0;
        wad_blit_pic(pw, ph, ox, oy, sc, sc);
    } else {
        /* Fallback if TITLEPIC is missing or oversized */
        for (int y = 0; y < SCREEN_H; y++) {
            uint32_t r = (uint32_t)(130 - y / 9);
            gfx_hline(y, 0, SCREEN_W - 1, (r << 16) | 0x0808u);
        }
        static const char ttl2[5] = "DOOM";
        int tx = SCREEN_W / 2 - 84, ty = 260;
        for (int i = 0; i < 4; i++)
            for (int oy2 = -4; oy2 <= 4; oy2++)
                for (int ox2 = -4; ox2 <= 4; ox2++)
                    gfx_char(tx + i * 56 + ox2, ty + oy2,
                             ttl2[i], 0xFF2222u, 0x80000000u);
    }

    /* ── DOOM-style menu overlay at bottom of screen ── */
    /* Semi-transparent dark bar behind menu */
    int menu_y = 560;
    int menu_h = MENU_ITEMS * 30 + 20;
    gfx_rect(SCREEN_W / 2 - 140, menu_y - 8, 280, menu_h, 0x000000u);
    gfx_rect_border(SCREEN_W / 2 - 140, menu_y - 8, 280, menu_h,
                    0x880000u, 0x1A0000u);

    /* Try to render menu patch M_NEWG etc., fall back to text */
    static const char *patch_names[MENU_ITEMS] = { "M_NGAME", "M_OPTION", "M_QUITG" };
    for (int i = 0; i < MENU_ITEMS; i++) {
        int item_y = menu_y + i * 30;

        /* Skull cursor from WAD (M_SKULL1), or '>' as fallback */
        if (i == s_menu_sel) {
            int skull = wad_find_lump("M_SKULL1");
            int sw = 0, sh = 0;
            if (skull >= 0 && wad_decode_pic(skull, &sw, &sh)) {
                wad_blit_pic(sw, sh,
                             SCREEN_W / 2 - 130, item_y - 2,
                             2, 2);
            } else {
                gfx_str(SCREEN_W / 2 - 126, item_y + 4,
                        ">", 0xFF4444u, 0x80000000u);
            }
        }

        /* Menu item text patch from WAD, or plain text */
        int pat = wad_find_lump(patch_names[i]);
        int mw = 0, mh = 0;
        if (pat >= 0 && wad_decode_pic(pat, &mw, &mh)) {
            wad_blit_pic(mw, mh,
                         SCREEN_W / 2 - 100, item_y,
                         2, 2);
        } else {
            uint32_t col = (i == s_menu_sel) ? 0xFF4444u : 0xDDDDDDu;
            gfx_str(SCREEN_W / 2 - 60, item_y + 4,
                    s_menu_labels[i], col, 0x80000000u);
        }
    }

    /* Controls hint */
    gfx_str_centered(menu_y + menu_h + 8,
                     "UP/DOWN = select   ENTER = confirm   ESC = back",
                     0x888888u, 0x80000000u, 0, SCREEN_W);
}

/* ── Navigate menu with arrow keys ──────────────────────────────────────── */
static int doom_menu_tick(void) {
    int k;
    while ((k = kb_getkey_nowait()) != 0) {
        if (k == KEY_ESC)   return -1;   /* back to desktop */
        if (k == KEY_ENTER) return s_menu_sel;
        /* Up arrow scancode 0x48, Down arrow 0x50 mapped via raw scancode;
           also handle 'w'/'s' for up/down in menu */
        if (k == 'w' || k == 'W') {
            s_menu_sel = (s_menu_sel - 1 + MENU_ITEMS) % MENU_ITEMS;
            return -2;   /* redraw */
        }
        if (k == 's' || k == 'S') {
            s_menu_sel = (s_menu_sel + 1) % MENU_ITEMS;
            return -2;   /* redraw */
        }
    }
    return -3;  /* nothing happened */
}

/* ── HUD drawn flag (avoid re-decoding every frame) ─────────────────────── */
static int s_stbar_drawn = 0;

/* ─────────────────────────────────────────────────────────────────────────── *
 *  HUD — tries to render the real DOOM STBAR lump, falls back to text
 * ─────────────────────────────────────────────────────────────────────────── */
static void doom_hud(void) {
    /* Try to blit the real DOOM status-bar graphic (STBAR, 320×32)
     * on first frame; it does not change so skip re-decode after that. */
    if (!s_stbar_drawn && g_wad_ready) {
        int stbar = wad_find_lump("STBAR");
        int sw = 0, sh = 0;
        if (stbar >= 0 && wad_decode_pic(stbar, &sw, &sh)) {
            /* Scale 320×32 → 1024×102 (×3.2 / ×3): stretch horizontally */
            /* Use scale 3 for height, scale the width to fill 1024 px     */
            int sc_y = HUD_H / sh;          /* how many pixels tall each row */
            if (sc_y < 1) sc_y = 1;
            int sc_x = SCREEN_W / sw;
            if (sc_x < 1) sc_x = 1;
            wad_blit_pic(sw, sh, 0, HUD_Y, sc_x, sc_y);
            s_stbar_drawn = 1;
        }
    }

    if (!s_stbar_drawn) {
        /* Fallback dark bar */
        gfx_rect(0, HUD_Y, SCREEN_W, HUD_H, 0x181818u);
        gfx_hline(HUD_Y, 0, SCREEN_W - 1, 0x444444u);
    }

    char buf[12];

    /* Health — always overlay on top of status bar */
    gfx_str( 16, HUD_Y + 8, "HLTH", 0xFF5555u, 0x80000000u);
    k_itoa((uint32_t)g_health, buf);
    gfx_str( 16, HUD_Y + 22, buf,   0xFF2222u, 0x80000000u);

    /* Ammo */
    gfx_str(200, HUD_Y + 8,  "AMMO", 0xFFFF55u, 0x80000000u);
    k_itoa((uint32_t)g_ammo, buf);
    gfx_str(200, HUD_Y + 22, buf,    0xFFFF22u, 0x80000000u);

    /* Kills */
    gfx_str(380, HUD_Y + 8,  "KLS",  0x55FF55u, 0x80000000u);
    k_itoa((uint32_t)g_kills, buf);
    gfx_str(380, HUD_Y + 22, buf,    0x22FF22u, 0x80000000u);

    /* Face region hint */
    gfx_str(SCREEN_W / 2 - 16, HUD_Y + 16, "DOOM", 0xFF3333u, 0x80000000u);

    /* Controls */
    gfx_str(700, HUD_Y +  6, "W/S fwd/back", 0x666666u, 0x80000000u);
    gfx_str(700, HUD_Y + 20, "A/D turn  ESC", 0x666666u, 0x80000000u);
}

/* ── Crosshair ───────────────────────────────────────────────────────────── */
static void doom_crosshair(void) {
    int cx = SCREEN_W / 2, cy = CENTER_Y;
    gfx_hline(cy, cx - 10, cx + 10, 0xFFFFFFu);
    gfx_vline(cx, cy - 10, cy + 10, 0xFFFFFFu);
    gfx_pixel(cx, cy, 0xFF4444u);
}

/* ── Weapon (pixel-art shotgun) ──────────────────────────────────────────── */
static void doom_weapon(void) {
    int bx = SCREEN_W / 2 - 60;
    int by = HUD_Y - 90;
    gfx_rect(bx + 60, by,       12, 44, 0xAAAAAAu);
    gfx_rect(bx + 58, by +  2,  16, 40, 0xBBBBBBu);
    gfx_rect(bx + 30, by + 40,  80, 32, 0x888888u);
    gfx_rect(bx + 50, by + 60,  14, 14, 0x666666u);
    gfx_rect(bx + 20, by + 56,  36, 24, 0x666666u);
    gfx_rect(bx + 70, by + 56,  24, 28, 0x555555u);
    gfx_rect(bx + 58, by +  2,   3, 40, 0xDDDDDDu);
}

/* ─────────────────────────────────────────────────────────────────────────── *
 *  RENDER FRAME
 * ─────────────────────────────────────────────────────────────────────────── */
static void doom_frame(void) {
    /* Ceiling and floor fill */
    uint32_t ccol = g_wad_ready ? G_DOOM_PAL[247] : 0x1A1A2Eu;
    uint32_t fcol = g_wad_ready ? G_DOOM_PAL[116] : 0x2A2A1Au;
    gfx_rect(0,        0, SCREEN_W, CENTER_Y,          ccol);
    gfx_rect(0, CENTER_Y, SCREEN_W, VIEW_H - CENTER_Y, fcol);

    /* Ray-cast 256 columns */
    for (int x = 0; x < COLS; x++) {
        float camX = 2.0f * (float)x / (float)COLS - 1.0f;
        float rdx  = g_pdx + g_plx * camX;
        float rdy  = g_pdy + g_ply * camX;

        int   mapX = (int)g_px, mapY = (int)g_py;
        float ddx = (rdx == 0.0f) ? 1e30f : d_fabsf(1.0f / rdx);
        float ddy = (rdy == 0.0f) ? 1e30f : d_fabsf(1.0f / rdy);

        int   stepX, stepY;
        float sdx, sdy;
        if (rdx < 0.0f) { stepX = -1; sdx = (g_px - (float)mapX) * ddx; }
        else             { stepX =  1; sdx = ((float)mapX + 1.0f - g_px) * ddx; }
        if (rdy < 0.0f) { stepY = -1; sdy = (g_py - (float)mapY) * ddy; }
        else             { stepY =  1; sdy = ((float)mapY + 1.0f - g_py) * ddy; }

        int side = 0, wtype = 1;
        for (;;) {
            if (sdx < sdy) { sdx += ddx; mapX += stepX; side = 0; }
            else            { sdy += ddy; mapY += stepY; side = 1; }
            int t = grid_at(mapX, mapY);
            if (t) { wtype = t; break; }
        }

        float dist = side ? (sdy - ddy) : (sdx - ddx);
        if (dist < 0.1f) dist = 0.1f;

        int lineH = (int)((float)VIEW_H / dist);
        if (lineH > VIEW_H) lineH = VIEW_H;
        int top = CENTER_Y - lineH / 2;
        int bot = top + lineH;
        if (top < 0)       top = 0;
        if (bot > VIEW_H)  bot = VIEW_H;

        uint32_t col = doom_wall_color(wtype, side, dist);
        gfx_rect(x * COL_W, top, COL_W, bot - top, col);
    }

    doom_crosshair();
    doom_weapon();
    doom_hud();
}

/* ─────────────────────────────────────────────────────────────────────────── *
 *  ENTRY POINT  –  delegates to the real doomgeneric engine
 * ─────────────────────────────────────────────────────────────────────────── */

/* Defined in doomgeneric_auraos.c (compiled separately from doom_src/) */
extern void doom_run_generic(void);

void doom_run(void) {
    /* Enable x87 FPU */
    {
        uint32_t cr0;
        __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
        cr0 &= ~0x4u;
        cr0 |=  0x2u;
        __asm__ volatile("mov %0, %%cr0" :: "r"(cr0));
        __asm__ volatile("fninit");
    }

    doom_run_generic();   /* runs the real DOOM engine; never returns */
}
