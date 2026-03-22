#include "settings.h"
#include "types.h"

settings_t g_settings = {
    LANG_EN,  /* lang */
    3,        /* tz_offset: Moscow +3 */
    75,       /* volume */
    0         /* wallpaper index */
};

/* English string table */
static const char *strings_en[STR_COUNT] = {
    "Start",          /* STR_START       */
    "My Computer",    /* STR_MY_COMPUTER */
    "Documents",      /* STR_DOCUMENTS   */
    "Recycle Bin",    /* STR_RECYCLE     */
    "Internet",       /* STR_INTERNET    */
    "Terminal",       /* STR_TERMINAL    */
    "DOOM",           /* STR_DOOM        */
    "Settings",       /* STR_SETTINGS    */
    "Shut Down",      /* STR_SHUTDOWN    */
    "Restart",        /* STR_RESTART     */
    "Programs",       /* STR_PROGRAMS    */
    "Language",       /* STR_LANGUAGE    */
    "Time Zone",      /* STR_TIMEZONE    */
    "Volume",         /* STR_VOLUME      */
    "About",          /* STR_ABOUT       */
    "OK",             /* STR_OK          */
    "Cancel",         /* STR_CANCEL      */
    "Apply",          /* STR_APPLY       */
    "Desktop",        /* STR_DESKTOP     */
    "Network",        /* STR_NETWORK     */
    "Wallpaper"       /* STR_WALLPAPER   */
};

/* Russian string table (CP866 encoding) */
static const char *strings_ru[STR_COUNT] = {
    "\x8F\xE3\xE1\xAA",                                          /* STR_START:       Пуск */
    "\x8C\xAE\xA9 \xAA\xAE\xAC\xAF\xEC\xEE\xE2\xA5\xE0",       /* STR_MY_COMPUTER: Мой компьютер */
    "\x84\xAE\xAA\xE3\xAC\xA5\xAD\xE2\xEB",                     /* STR_DOCUMENTS:   Документы */
    "\x8A\xAE\xE0\xA7\xA8\xAD\xA0",                             /* STR_RECYCLE:     Корзина */
    "\x88\xAD\xE2\xA5\xE0\xAD\xA5\xE2",                         /* STR_INTERNET:    Интернет */
    "\x92\xA5\xE0\xAC\xA8\xAD\xA0\xAB",                         /* STR_TERMINAL:    Терминал */
    "DOOM",                                                        /* STR_DOOM:        DOOM */
    "\x8D\xA0\xE1\xE2\xE0\xAE\xA9\xAA\xA8",                     /* STR_SETTINGS:    Настройки */
    "\x82\xEB\xAA\xAB\xEC\xE7\xA8\xE2\xEC",                     /* STR_SHUTDOWN:    Выключить */
    "\x8F\xA5\xE0\xA5\xA7\xA0\xAF\xE3\xE1\xAA",                /* STR_RESTART:     Перезапуск */
    "\x8F\xE0\xAE\xA3\xE0\xA0\xAC\xAC\xEB",                     /* STR_PROGRAMS:    Программы */
    "\x9F\xA7\xEB\xAA",                                          /* STR_LANGUAGE:    Язык */
    "\x97\xA0\xE1\xAE\xA2\xAE\xA9 \xAF\xAE\xEF\xE1",           /* STR_TIMEZONE:    Часовой пояс */
    "\x83\xE0\xAE\xAC\xAA\xAE\xE1\xE2\xEC",                     /* STR_VOLUME:      Громкость */
    "\x8E \xE1\xA8\xE1\xE2\xA5\xAC\xA5",                        /* STR_ABOUT:       О системе */
    "OK",                                                          /* STR_OK:          OK */
    "\x8E\xE2\xAC\xA5\xAD\xA0",                                  /* STR_CANCEL:      Отмена */
    "\x8F\xE0\xA8\xAC\xA5\xAD\xA8\xE2\xEC",                     /* STR_APPLY:       Применить */
    "\x90\xA0\xA1\xAE\xE7\xA8\xA9 \xE1\xE2\xAE\xAB",           /* STR_DESKTOP:     Рабочий стол */
    "\x91\xA5\xE2\xEC",                                          /* STR_NETWORK:     Сеть */
    "\x8E\xA1\xAE\xA8"                                           /* STR_WALLPAPER:   Обои */
};

void settings_init(void) {
    /* defaults already set via static initializer */
    g_settings.lang      = LANG_EN;
    g_settings.tz_offset = 3;
    g_settings.volume    = 75;
    g_settings.wallpaper = 0;
}

const char *str(int id) {
    if (id < 0 || id >= STR_COUNT) return "";
    if (g_settings.lang == LANG_RU)
        return strings_ru[id];
    return strings_en[id];
}
