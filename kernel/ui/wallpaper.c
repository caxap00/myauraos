#include "wallpaper.h"
#include "ata.h"
#include "gfx.h"
#include "types.h"

/* Wallpaper format: 512×364 raw RGB888, stored on disk starting at WP_LBA[i].
 * Rendered ×2 → fills 1024×728 desktop area.
 * Buffers live at fixed physical addresses above 1 MB (QEMU has 64 MB).     */

#define WP_W       512
#define WP_H       364
#define WP_BYTES   (WP_W * WP_H * 3u)     /* 559 104 bytes exactly           */
#define WP_SECTORS ((WP_BYTES + 511u) / 512u)  /* 1092 sectors                */
#define DESKTOP_H  728
#define ATA_BATCH  8u                      /* sectors per ATA read call        */

/* Disk LBA where each wallpaper starts.
 * Placed after kernel (LBA 0..1023) and AuraFS (LBA 1024..1026). */
static const uint32_t WP_LBA[WP_COUNT] = {
    1027u,   /* wallpaper1 (right after AuraFS data area) */
    2119u,   /* wallpaper2 (1027 + 1092 = 2119)           */
};

/* Fixed physical buffers: 0x500000 and 0x590000 (each 0x90000 = 589824 ≥ 559104) */
static uint8_t * const g_wp_buf[WP_COUNT] = {
    (uint8_t *)0x500000u,
    (uint8_t *)0x590000u,
};

static int           g_wp_loaded[WP_COUNT];
static int           g_wp_active = 0;
/* Optional: in-memory data set from Multiboot1 module (bypasses ATA) */
static const uint8_t *g_wp_mem[WP_COUNT];

void wallpaper_set_memory_ptr(int idx, const uint8_t *ptr) {
    if (idx < 0 || idx >= WP_COUNT) return;
    g_wp_mem[idx]    = ptr;
    g_wp_loaded[idx] = (ptr != NULL) ? 1 : 0;
    /* Copy into the fixed physical buffer so draw functions work uniformly */
    if (ptr) {
        uint8_t *dst = g_wp_buf[idx];
        uint32_t i;
        for (i = 0; i < WP_BYTES; i++)
            dst[i] = ptr[i];
    }
}

/* ── Load one wallpaper from ATA ──────────────────────────────────────────── */
static void load_one(int idx) {
    /* Skip ATA load if already populated from Multiboot1 module */
    if (g_wp_mem[idx]) return;
    uint32_t remaining = WP_SECTORS;
    uint32_t lba       = WP_LBA[idx];
    uint8_t *ptr       = g_wp_buf[idx];

    while (remaining > 0) {
        uint8_t cnt = (remaining > ATA_BATCH) ? (uint8_t)ATA_BATCH
                                               : (uint8_t)remaining;
        if (ata_read_sectors(lba, cnt, ptr) < 0) return;
        lba       += cnt;
        ptr       += (uint32_t)cnt * 512u;
        remaining -= cnt;
    }
    g_wp_loaded[idx] = 1;
}

void wallpaper_load_all(void) {
    int i;
    for (i = 0; i < WP_COUNT; i++) {
        g_wp_loaded[i] = 0;
        load_one(i);
    }
}

void wallpaper_set(int idx) {
    if (idx < 0) idx = WP_COUNT - 1;
    if (idx >= WP_COUNT) idx = 0;
    g_wp_active = idx;
}

int wallpaper_get(void) { return g_wp_active; }

/* ── Draw full desktop background ─────────────────────────────────────────── */
void wallpaper_draw(void) {
    if (!g_wp_loaded[g_wp_active]) {
        gfx_rect_grad_v(0, 0, 1024, DESKTOP_H, 0x4A88C8, 0x2A5A9A);
        return;
    }
    const uint8_t *buf = g_wp_buf[g_wp_active];
    int wy, wx;
    for (wy = 0; wy < WP_H; wy++) {
        const uint8_t *row = buf + (uint32_t)wy * (WP_W * 3u);
        int sy = wy << 1;
        for (wx = 0; wx < WP_W; wx++) {
            const uint8_t *p = row + wx * 3;
            uint32_t col = ((uint32_t)p[0] << 16)
                         | ((uint32_t)p[1] <<  8)
                         |  (uint32_t)p[2];
            int sx = wx << 1;
            gfx_pixel(sx,   sy,   col);
            gfx_pixel(sx+1, sy,   col);
            gfx_pixel(sx,   sy+1, col);
            gfx_pixel(sx+1, sy+1, col);
        }
    }
}

/* ── Partial repaint (for flicker-free window/icon drag) ──────────────────── */
void wallpaper_draw_region(int rx, int ry, int rw, int rh) {
    /* Clamp to desktop area */
    if (rx < 0)          { rw += rx; rx = 0; }
    if (ry < 0)          { rh += ry; ry = 0; }
    if (rw <= 0 || rh <= 0) return;
    if (rx + rw > 1024)  rw = 1024 - rx;
    if (ry + rh > DESKTOP_H) rh = DESKTOP_H - ry;
    if (rw <= 0 || rh <= 0) return;

    if (!g_wp_loaded[g_wp_active]) {
        gfx_rect_grad_v(rx, ry, rw, rh, 0x4A88C8, 0x2A5A9A);
        return;
    }

    /* Source pixel range (2× scale: screen (sx,sy) ← source (sx/2, sy/2)) */
    int wx0 =  rx          >> 1;
    int wy0 =  ry          >> 1;
    int wx1 = (rx + rw + 1) >> 1;  if (wx1 > WP_W) wx1 = WP_W;
    int wy1 = (ry + rh + 1) >> 1;  if (wy1 > WP_H) wy1 = WP_H;

    const uint8_t *buf = g_wp_buf[g_wp_active];
    int wy, wx;
    for (wy = wy0; wy < wy1; wy++) {
        const uint8_t *row = buf + (uint32_t)wy * (WP_W * 3u);
        int sy = wy << 1;
        for (wx = wx0; wx < wx1; wx++) {
            const uint8_t *p = row + wx * 3;
            uint32_t col = ((uint32_t)p[0] << 16)
                         | ((uint32_t)p[1] <<  8)
                         |  (uint32_t)p[2];
            int sx = wx << 1;
            gfx_pixel(sx,   sy,   col);
            gfx_pixel(sx+1, sy,   col);
            gfx_pixel(sx,   sy+1, col);
            gfx_pixel(sx+1, sy+1, col);
        }
    }
}
