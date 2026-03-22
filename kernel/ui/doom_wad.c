/* ============================================================================
 * kernel/ui/doom_wad.c — DOOM.WAD reader for AuraOS
 *
 * Loads WAD header, lump directory, palette and map geometry from the disk
 * image via ATA PIO.  All large data buffers live at fixed physical addresses
 * (WAD_MEM_* macros) so nothing goes into kernel BSS.
 * ============================================================================ */

#include "doom_wad.h"
#include "ata.h"
#include "gfx.h"
#include "string.h"
#include "types.h"

/* ── Global state ──────────────────────────────────────────────────────────── */
int   g_wad_ready     = 0;
int   g_wad_numlumps  = 0;
int   g_map_nvertices = 0;
int   g_map_nlinedefs = 0;
int   g_map_nsidedefs = 0;
int   g_map_nsectors  = 0;
int   g_map_nthings   = 0;
float g_player_sx     = 5.0f;
float g_player_sy     = 5.0f;
float g_player_angle  = 0.0f;

/* In-memory WAD pointer (set when booting from ISO via Multiboot1 module) */
static const uint8_t *s_wad_mem_ptr  = 0;
static uint32_t       s_wad_mem_size = 0;

/* ── wad_set_memory_ptr ───────────────────────────────────────────────────── */
void wad_set_memory_ptr(const uint8_t *ptr, uint32_t size) {
    s_wad_mem_ptr  = ptr;
    s_wad_mem_size = size;
}

/* ── wad_read_raw ─────────────────────────────────────────────────────────── *
 * Read 'len' bytes from WAD file at byte-offset 'off' into 'buf'.
 * Uses a single-sector staging buffer for unaligned head/tail,
 * and direct multi-sector bulk reads for the aligned middle.
 */
int wad_read_raw(uint32_t off, void *buf, uint32_t len) {
    if (!len) return 0;
    uint8_t *dst = (uint8_t *)buf;

    /* Fast path: in-memory WAD (ISO / Multiboot1 module) */
    if (s_wad_mem_ptr) {
        if (off + len > s_wad_mem_size) return -1;
        k_memcpy(dst, s_wad_mem_ptr + off, len);
        return 0;
    }

    static uint8_t sec[512];

    /* Unaligned leading bytes */
    uint32_t s_off = off & 511u;
    if (s_off) {
        uint32_t lba   = DOOM_WAD_LBA + (off >> 9);
        uint32_t chunk = 512u - s_off;
        if (chunk > len) chunk = len;
        if (ata_read_sectors(lba, 1, sec) < 0) return -1;
        k_memcpy(dst, sec + s_off, chunk);
        dst += chunk; off += chunk; len -= chunk;
    }

    /* Sector-aligned bulk reads (≤255 sectors per ATA command) */
    while (len >= 512u) {
        uint32_t lba   = DOOM_WAD_LBA + (off >> 9);
        uint8_t  count = (len >= 255u * 512u) ? 255u : (uint8_t)(len >> 9);
        if (ata_read_sectors(lba, count, dst) < 0) return -1;
        uint32_t done = (uint32_t)count * 512u;
        dst += done; off += done; len -= done;
    }

    /* Trailing partial sector */
    if (len) {
        uint32_t lba = DOOM_WAD_LBA + (off >> 9);
        if (ata_read_sectors(lba, 1, sec) < 0) return -1;
        k_memcpy(dst, sec, len);
    }
    return 0;
}

/* ── wad_find_lump ────────────────────────────────────────────────────────── */
int wad_find_lump(const char *name) {
    wad_lump_t *dir = G_WAD_DIR;
    for (int i = 0; i < g_wad_numlumps; i++) {
        int ok = 1;
        for (int j = 0; j < 8; j++) {
            char a = dir[i].name[j];
            char b = name[j];
            if (a >= 'a' && a <= 'z') a -= 32;
            if (b >= 'a' && b <= 'z') b -= 32;
            if (a == '\0' && b == '\0') break;
            if (a != b) { ok = 0; break; }
        }
        if (ok) return i;
    }
    return -1;
}

/* ── wad_read_lump ────────────────────────────────────────────────────────── */
int wad_read_lump(int idx, void *buf, uint32_t max_bytes) {
    if (idx < 0 || idx >= g_wad_numlumps) return -1;
    wad_lump_t *lump = &G_WAD_DIR[idx];
    uint32_t bytes = (uint32_t)lump->size;
    if (!bytes) return 0;
    if (bytes > max_bytes) bytes = max_bytes;
    return wad_read_raw((uint32_t)lump->filepos, buf, bytes);
}

/* ── wad_init ─────────────────────────────────────────────────────────────── *
 * 1. Read WAD header and verify magic.
 * 2. Read the full lump directory into WAD_MEM_DIR.
 * 3. Load PLAYPAL (palette 0) → WAD_MEM_PAL as 24-bit RGB.
 * 4. Load COLORMAP            → WAD_MEM_CMAP.
 */
int wad_init(void) {
    g_wad_ready = 0;

    wad_header_t hdr;
    if (wad_read_raw(0, &hdr, sizeof(hdr)) < 0)         return -1;
    if (k_memcmp(hdr.magic, "IWAD", 4) != 0 &&
        k_memcmp(hdr.magic, "PWAD", 4) != 0)            return -2;

    int n = hdr.numlumps;
    if (n <= 0 || n > MAX_LUMPS) n = MAX_LUMPS;
    g_wad_numlumps = n;

    /* Read lump directory */
    if (wad_read_raw((uint32_t)hdr.infotableofs,
                     G_WAD_DIR,
                     (uint32_t)n * 16u) < 0)             return -3;

    /* PLAYPAL: first 768 bytes = palette 0 (256 RGB triplets) */
    int pal = wad_find_lump("PLAYPAL");
    if (pal >= 0) {
        static uint8_t raw[768];
        if (wad_read_lump(pal, raw, 768) == 0) {
            for (int i = 0; i < 256; i++) {
                uint8_t r = raw[i * 3 + 0];
                uint8_t g = raw[i * 3 + 1];
                uint8_t b = raw[i * 3 + 2];
                G_DOOM_PAL[i] = ((uint32_t)r << 16) |
                                ((uint32_t)g <<  8) |
                                 (uint32_t)b;
            }
        }
    }

    /* COLORMAP: 34 brightness levels × 256 palette remaps = 8 704 bytes */
    int cm = wad_find_lump("COLORMAP");
    if (cm >= 0)
        wad_read_lump(cm, G_DOOM_CMAP, 34u * 256u);

    g_wad_ready = 1;
    return 0;
}

/* ── wad_load_map ─────────────────────────────────────────────────────────── *
 * Standard DOOM map lump order (E1M1, E1M2, …  or  MAP01, MAP02, …):
 *   +0 = map marker   +1 = THINGS    +2 = LINEDEFS  +3 = SIDEDEFS
 *   +4 = VERTEXES     +5 = SEGS      +6 = SSECTORS  +7 = NODES
 *   +8 = SECTORS      +9 = REJECT   +10 = BLOCKMAP
 */
int wad_load_map(const char *name) {
    int base = wad_find_lump(name);
    if (base < 0) return -1;

    wad_lump_t *dir = G_WAD_DIR;

#define LOAD_MAP_LUMP(offset, dst_ptr, type, max_count, count_var)          \
    do {                                                                      \
        int _i = base + (offset);                                             \
        uint32_t _b = (uint32_t)dir[_i].size;                                \
        (count_var) = (int)(_b / sizeof(type));                               \
        if ((count_var) > (max_count)) (count_var) = (max_count);            \
        wad_read_raw((uint32_t)dir[_i].filepos,                               \
                     (dst_ptr),                                                \
                     (uint32_t)(count_var) * sizeof(type));                   \
    } while (0)

    LOAD_MAP_LUMP(1, G_THINGS,   doom_thing_t,   512,  g_map_nthings);
    LOAD_MAP_LUMP(2, G_LINEDEFS, doom_linedef_t, 2048, g_map_nlinedefs);
    LOAD_MAP_LUMP(3, G_SIDEDEFS, doom_sidedef_t, 4096, g_map_nsidedefs);
    LOAD_MAP_LUMP(4, G_VERTICES, doom_vertex_t,  1024, g_map_nvertices);
    LOAD_MAP_LUMP(8, G_SECTORS,  doom_sector_t,  512,  g_map_nsectors);

#undef LOAD_MAP_LUMP
    return 0;
}

/* ── wad_build_grid ───────────────────────────────────────────────────────── *
 * Rasterize every DOOM linedef onto the 64×64 grid with Bresenham's algo.
 * Wall type encoding:
 *   0 = open floor   1 = solid one-sided wall
 *   2 = two-sided    3 = special-sector wall
 */
void wad_build_grid(void) {
    uint8_t (*grid)[GRID_W] = G_MAP_GRID;

    /* Clear */
    for (int r = 0; r < GRID_H; r++)
        for (int c = 0; c < GRID_W; c++)
            grid[r][c] = 0;

    if (g_map_nvertices == 0 || g_map_nlinedefs == 0) {
        /* Fallback: border walls */
        for (int c = 0; c < GRID_W; c++) { grid[0][c] = 1; grid[GRID_H-1][c] = 1; }
        for (int r = 0; r < GRID_H; r++) { grid[r][0] = 1; grid[r][GRID_W-1] = 1; }
        g_player_sx = 4.5f; g_player_sy = 4.5f; g_player_angle = 0.0f;
        return;
    }

    /* Bounding box of all vertices */
    doom_vertex_t *verts = G_VERTICES;
    int16_t min_x = verts[0].x, max_x = verts[0].x;
    int16_t min_y = verts[0].y, max_y = verts[0].y;
    for (int i = 1; i < g_map_nvertices; i++) {
        if (verts[i].x < min_x) min_x = verts[i].x;
        if (verts[i].x > max_x) max_x = verts[i].x;
        if (verts[i].y < min_y) min_y = verts[i].y;
        if (verts[i].y > max_y) max_y = verts[i].y;
    }
    int rx = (int)(max_x - min_x); if (rx <= 0) rx = 1;
    int ry = (int)(max_y - min_y); if (ry <= 0) ry = 1;

    doom_linedef_t *lines = G_LINEDEFS;
    doom_sidedef_t *sides = G_SIDEDEFS;

    for (int i = 0; i < g_map_nlinedefs; i++) {
        doom_linedef_t *ld = &lines[i];
        if (ld->v1 >= (uint16_t)g_map_nvertices) continue;
        if (ld->v2 >= (uint16_t)g_map_nvertices) continue;

        doom_vertex_t v1 = verts[ld->v1];
        doom_vertex_t v2 = verts[ld->v2];

        /* Scale to grid; DOOM Y increases upward, so flip Y */
        int gx1 = 1 + ((int)(v1.x - min_x)) * (GRID_W - 2) / rx;
        int gy1 = 1 + ((int)(max_y - v1.y)) * (GRID_H - 2) / ry;
        int gx2 = 1 + ((int)(v2.x - min_x)) * (GRID_W - 2) / rx;
        int gy2 = 1 + ((int)(max_y - v2.y)) * (GRID_H - 2) / ry;

        /* Wall type: 1=solid one-sided, 2=two-sided, 3=special */
        uint8_t wtype;
        if (ld->sidedef_l == 0xFFFFu || (ld->flags & 1u)) {
            /* One-sided or explicitly blocking */
            wtype = 1;
            /* Check if right sector is special */
            if (ld->sidedef_r < (uint16_t)g_map_nsidedefs) {
                uint16_t sec = sides[ld->sidedef_r].sector;
                if (sec < (uint16_t)g_map_nsectors && G_SECTORS[sec].special)
                    wtype = 3;
            }
        } else {
            wtype = 2;  /* two-sided — rendered but walkable */
        }

        /* Bresenham rasterise */
        int dx = gx2 - gx1, dy = gy2 - gy1;
        int sx = (dx > 0) ? 1 : -1;
        int sy = (dy > 0) ? 1 : -1;
        if (dx < 0) dx = -dx;
        if (dy < 0) dy = -dy;
        int err = dx - dy, cx = gx1, cy = gy1;
        for (;;) {
            if (cx >= 0 && cx < GRID_W && cy >= 0 && cy < GRID_H)
                grid[cy][cx] = wtype;
            if (cx == gx2 && cy == gy2) break;
            int e2 = err * 2;
            if (e2 > -dy) { err -= dy; cx += sx; }
            if (e2 <  dx) { err += dx; cy += sy; }
        }
    }

    /* Find Player 1 start (thing type == 1) */
    g_player_sx = 5.0f; g_player_sy = 5.0f; g_player_angle = 0.0f;
    for (int i = 0; i < g_map_nthings; i++) {
        if (G_THINGS[i].type == 1) {
            int tx = G_THINGS[i].x, ty = G_THINGS[i].y;
            int gx = 1 + (tx - (int)min_x) * (GRID_W - 2) / rx;
            int gy = 1 + ((int)max_y - ty) * (GRID_H - 2) / ry;
            g_player_sx    = (float)gx + 0.5f;
            g_player_sy    = (float)gy + 0.5f;
            g_player_angle = (float)G_THINGS[i].angle;
            break;
        }
    }
}

/* ── wad_decode_pic ───────────────────────────────────────────────────────── *
 * DOOM "picture" format (used by TITLEPIC, status bar, sprites, menu patches):
 *
 *   Offset  Type       Field
 *   0       int16_t    width
 *   2       int16_t    height
 *   4       int16_t    leftoffset   (ignored here)
 *   6       int16_t    topoffset    (ignored here)
 *   8       int32_t    columnofs[width]  — byte offsets from lump start
 *
 * Each column is a series of "posts" terminated by 0xFF:
 *   post[0]   uint8_t  topdelta   (row where this post begins)
 *   post[1]   uint8_t  count      (number of pixels)
 *   post[2]   uint8_t  pad        (unused)
 *   post[3…]  uint8_t  data[count]
 *   post[3+count]  uint8_t  pad   (unused)
 *   post[4+count]  next post or 0xFF end-of-column
 *
 * Output: WAD_MEM_PICBUF filled with palette indices (row-major, y*w+x).
 */
int wad_decode_pic(int lump_idx, int *w_out, int *h_out) {
    if (lump_idx < 0 || lump_idx >= g_wad_numlumps) return 0;
    wad_lump_t *lump = &G_WAD_DIR[lump_idx];
    uint32_t lsize = (uint32_t)lump->size;
    if (lsize == 0 || lsize > 65536u) return 0;

    uint8_t *raw = (uint8_t *)WAD_MEM_LUMPBUF;
    if (wad_read_raw((uint32_t)lump->filepos, raw, lsize) < 0) return 0;

    int16_t w = *(int16_t *)(raw + 0);
    int16_t h = *(int16_t *)(raw + 2);
    if (w <= 0 || h <= 0 || (uint32_t)w > 1024u || (uint32_t)h > 600u) return 0;
    /* sanity: column-offset table must fit inside the lump */
    if (8u + (uint32_t)w * 4u > lsize) return 0;

    uint8_t *out = (uint8_t *)WAD_MEM_PICBUF;
    k_memset(out, 0, (uint32_t)((int)w * (int)h));

    int32_t *colofs = (int32_t *)(raw + 8);
    for (int col = 0; col < (int)w; col++) {
        uint32_t ofs = (uint32_t)colofs[col];
        if (ofs >= lsize) continue;
        uint8_t *post = raw + ofs;

        while (*post != 0xFFu) {
            /* guard against running off the end of the lump */
            if ((uint32_t)(post - raw) + 2u >= lsize) break;
            uint8_t topdelta = post[0];
            uint8_t count    = post[1];
            if ((uint32_t)(post - raw) + 4u + count > lsize) break;
            for (int r = 0; r < (int)count; r++) {
                int y = (int)topdelta + r;
                if (y >= 0 && y < (int)h)
                    out[y * (int)w + col] = post[3 + r];
            }
            post += 4 + (int)count;
        }
    }

    if (w_out) *w_out = (int)w;
    if (h_out) *h_out = (int)h;
    return 1;
}

/* ── wad_blit_pic ─────────────────────────────────────────────────────────── */
void wad_blit_pic(int pw, int ph, int scr_x, int scr_y, int sx, int sy) {
    const uint8_t *pix = (const uint8_t *)WAD_MEM_PICBUF;
    for (int y = 0; y < ph; y++) {
        for (int x = 0; x < pw; x++) {
            uint32_t rgb = G_DOOM_PAL[pix[y * pw + x]];
            for (int dy = 0; dy < sy; dy++)
                for (int dx = 0; dx < sx; dx++)
                    gfx_pixel(scr_x + x * sx + dx,
                              scr_y + y * sy + dy, rgb);
        }
    }
}

/* ── doom_wall_color ──────────────────────────────────────────────────────── *
 * Return a 24-bit RGB for a wall strip.
 *   wall_type  1=solid  2=two-sided  3=special
 *   side       0=EW face  1=NS face  (dimmer)
 *   dist       ray distance (for fog/shading)
 */
uint32_t doom_wall_color(int wall_type, int side, float dist) {
    if (!g_wad_ready) {
        /* Fallback colours when WAD is not loaded */
        if (wall_type == 2) return side ? 0x4444CCu : 0x2222AAu;
        if (wall_type == 3) return side ? 0xCC4444u : 0xAA2222u;
        return side ? 0x999999u : 0x666666u;
    }

    /* Choose a base palette index:
     *   type 1 (gray/brown walls):  indices 80-95 (medium gray range)
     *   type 2 (two-sided / door):  indices 192-207 (blue-ish)
     *   type 3 (special sector):    indices 40-47  (reddish/brownish)
     */
    uint8_t base;
    if      (wall_type == 2) base = side ? 200u : 193u;
    else if (wall_type == 3) base = side ?  44u :  40u;
    else                     base = side ?  95u :  80u;

    /* Brightness level 0 (full light) … 28 (near black) based on distance */
    int brt = (int)(dist * 2.8f);
    if (brt < 0)  brt = 0;
    if (brt > 28) brt = 28;

    /* Remap through COLORMAP */
    uint8_t mapped = G_DOOM_CMAP[(uint32_t)brt * 256u + base];
    return G_DOOM_PAL[mapped];
}
