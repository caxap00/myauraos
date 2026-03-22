#ifndef DOOM_WAD_H
#define DOOM_WAD_H

#include "types.h"

/* Set in-memory WAD pointer from Multiboot1 module (bypasses ATA reads).
 * Must be called before wad_init() if booting from ISO.                  */
void wad_set_memory_ptr(const uint8_t *ptr, uint32_t size);

/* ── DOOM.WAD location on the disk image ─────────────────────────────────── */
#define DOOM_WAD_LBA     4096u

/* ── Fixed physical memory regions for large DOOM data (above wallpaper     */
/* buffers which end at ~0x620000).  QEMU provides 64 MB = 0x4000000.       */
#define WAD_MEM_DIR      0x00700000u  /* wad_lump_t[2500]       =  40 KB  */
#define WAD_MEM_PAL      0x00710000u  /* uint32_t[256]          =   1 KB  */
#define WAD_MEM_CMAP     0x00711000u  /* uint8_t[34*256]        =   9 KB  */
#define WAD_MEM_VERTS    0x00720000u  /* doom_vertex_t[1024]    =   4 KB  */
#define WAD_MEM_LINES    0x00730000u  /* doom_linedef_t[2048]   =  28 KB  */
#define WAD_MEM_SIDES    0x00750000u  /* doom_sidedef_t[4096]   = 120 KB  */
#define WAD_MEM_SECTS    0x00780000u  /* doom_sector_t[512]     =  13 KB  */
#define WAD_MEM_THINGS   0x00790000u  /* doom_thing_t[512]      =   5 KB  */
#define WAD_MEM_GRID     0x007A0000u  /* uint8_t[GRID_H][GRID_W]=   4 KB  */
#define WAD_MEM_LUMPBUF  0x007B0000u  /* raw lump I/O scratch:     64 KB  */
#define WAD_MEM_PICBUF   0x007C0000u  /* decoded picture indices: 320x200 */

#define MAX_LUMPS        2500

/* ── Raycaster grid dimensions ───────────────────────────────────────────── */
#define GRID_W  64
#define GRID_H  64

/* ── WAD on-disk structures ──────────────────────────────────────────────── */
typedef struct {
    char    magic[4];       /* "IWAD" or "PWAD"                             */
    int32_t numlumps;
    int32_t infotableofs;
} __attribute__((packed)) wad_header_t;

typedef struct {
    int32_t filepos;        /* byte offset into WAD file                    */
    int32_t size;           /* lump size in bytes                           */
    char    name[8];        /* up to 8 chars, zero-padded                   */
} __attribute__((packed)) wad_lump_t;

/* ── DOOM map lump structures ────────────────────────────────────────────── */
typedef struct { int16_t x, y; } __attribute__((packed)) doom_vertex_t;

typedef struct {
    uint16_t v1, v2;
    uint16_t flags;         /* bit 0 = ML_BLOCKING (impassable)             */
    uint16_t special;
    uint16_t sector_tag;
    uint16_t sidedef_r;     /* right sidedef (always present)               */
    uint16_t sidedef_l;     /* left sidedef  (0xFFFF if one-sided)          */
} __attribute__((packed)) doom_linedef_t;

typedef struct {
    int16_t  x_off, y_off;
    char     upper_tex[8];
    char     lower_tex[8];
    char     mid_tex[8];
    uint16_t sector;
} __attribute__((packed)) doom_sidedef_t;

typedef struct {
    int16_t  floor_h, ceil_h;
    char     floor_flat[8];
    char     ceil_flat[8];
    uint16_t light;         /* 0–255                                        */
    uint16_t special;
    uint16_t tag;
} __attribute__((packed)) doom_sector_t;

typedef struct {
    int16_t  x, y;
    uint16_t angle;         /* degrees: 0=East, 90=North                    */
    uint16_t type;
    uint16_t flags;
} __attribute__((packed)) doom_thing_t;

/* ── Convenience casts to fixed-memory arrays ────────────────────────────── */
#define G_WAD_DIR    ((wad_lump_t      *)WAD_MEM_DIR)
#define G_DOOM_PAL   ((uint32_t        *)WAD_MEM_PAL)
#define G_DOOM_CMAP  ((uint8_t         *)WAD_MEM_CMAP)
#define G_VERTICES   ((doom_vertex_t   *)WAD_MEM_VERTS)
#define G_LINEDEFS   ((doom_linedef_t  *)WAD_MEM_LINES)
#define G_SIDEDEFS   ((doom_sidedef_t  *)WAD_MEM_SIDES)
#define G_SECTORS    ((doom_sector_t   *)WAD_MEM_SECTS)
#define G_THINGS     ((doom_thing_t    *)WAD_MEM_THINGS)
#define G_MAP_GRID   ((uint8_t (*)[GRID_W])WAD_MEM_GRID)

/* ── Global state (defined in doom_wad.c) ────────────────────────────────── */
extern int   g_wad_ready;
extern int   g_wad_numlumps;
extern int   g_map_nvertices;
extern int   g_map_nlinedefs;
extern int   g_map_nsidedefs;
extern int   g_map_nsectors;
extern int   g_map_nthings;
extern float g_player_sx;      /* player start: grid X coordinate           */
extern float g_player_sy;      /* player start: grid Y coordinate           */
extern float g_player_angle;   /* player start: angle in degrees (DOOM conv)*/

/* ── Public API ──────────────────────────────────────────────────────────── */

/* Read WAD header, lump directory, PLAYPAL and COLORMAP from disk.
   Returns 0 on success, negative on error. */
int  wad_init(void);

/* Find a lump by name (case-insensitive, up to 8 chars).
   Returns lump index or -1 if not found. */
int  wad_find_lump(const char *name);

/* Read lump data into buf (up to max_bytes). Returns 0 on success. */
int  wad_read_lump(int idx, void *buf, uint32_t max_bytes);

/* Read raw bytes from WAD file at byte offset off. */
int  wad_read_raw(uint32_t off, void *buf, uint32_t len);

/* Load VERTEXES, LINEDEFS, SIDEDEFS, SECTORS and THINGS for a map name
   (e.g. "E1M1").  Returns 0 on success. */
int  wad_load_map(const char *name);

/* Convert loaded map linedefs into the GRID_W×GRID_H raycaster grid and
   locate the player 1 start position. */
void wad_build_grid(void);

/* Look up a 24-bit RGB colour from the DOOM palette, with distance-based
   shading applied via the COLORMAP.  Safe to call even before wad_init. */
uint32_t doom_wall_color(int wall_type, int side, float dist);

/* Decode a DOOM picture-format lump into WAD_MEM_PICBUF (palette indices).
   Returns 1 on success; *w_out and *h_out receive the picture dimensions. */
int  wad_decode_pic(int lump_idx, int *w_out, int *h_out);

/* Blit the picture currently in WAD_MEM_PICBUF (pic_w × pic_h palette
   indices) to the screen at (scr_x, scr_y) using integer scale factors. */
void wad_blit_pic(int pic_w, int pic_h,
                  int scr_x, int scr_y, int scale_x, int scale_y);

#endif /* DOOM_WAD_H */
