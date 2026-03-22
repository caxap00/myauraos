#ifndef SETTINGS_H
#define SETTINGS_H
#include "types.h"

/* Language IDs */
#define LANG_EN  0
#define LANG_RU  1

/* String IDs */
#define STR_START        0
#define STR_MY_COMPUTER  1
#define STR_DOCUMENTS    2
#define STR_RECYCLE      3
#define STR_INTERNET     4
#define STR_TERMINAL     5
#define STR_DOOM         6
#define STR_SETTINGS     7
#define STR_SHUTDOWN     8
#define STR_RESTART      9
#define STR_PROGRAMS    10
#define STR_LANGUAGE    11
#define STR_TIMEZONE    12
#define STR_VOLUME      13
#define STR_ABOUT       14
#define STR_OK          15
#define STR_CANCEL      16
#define STR_APPLY       17
#define STR_DESKTOP     18
#define STR_NETWORK     19
#define STR_WALLPAPER   20
#define STR_COUNT       21

typedef struct {
    int      lang;           /* LANG_EN or LANG_RU */
    int      tz_offset;      /* timezone offset in hours, e.g. +3 for Moscow */
    int      volume;         /* 0-100 */
    int      wallpaper;      /* 0-based wallpaper index */
} settings_t;

extern settings_t g_settings;

void settings_init(void);
const char *str(int id);   /* returns string in current language */

#endif
