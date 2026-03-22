#ifndef WALLPAPER_H
#define WALLPAPER_H

#include "types.h"

/* Number of wallpapers supported */
#define WP_COUNT  2

/* Set in-memory pointer for wallpaper idx (from Multiboot1 module or ATA).
 * If ptr != NULL, ATA load is skipped for that slot.                       */
void wallpaper_set_memory_ptr(int idx, const uint8_t *ptr);

void wallpaper_load_all(void);                          /* load from ATA (if no mem ptr) */
void wallpaper_set(int idx);                            /* switch active wallpaper        */
int  wallpaper_get(void);                               /* get current index              */
void wallpaper_draw(void);                              /* draw full 1024×728 background  */
void wallpaper_draw_region(int x, int y, int w, int h); /* partial repaint                */

#endif
