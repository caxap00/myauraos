#include "icons.h"
#include "types.h"

/*
 * Icon bitmaps: 32x32 pixels, 1 bit per pixel.
 * Each uint32_t is one row, MSB = leftmost pixel.
 * Bit=1 means the icon pixel is drawn (color chosen at render time).
 * Bit=0 means transparent / background.
 */

/* ── Monitor with stand ── */
const uint32_t icon_computer[32] = {
    0x00000000,  /* row  0 */
    0x00000000,  /* row  1 */
    0x7FFFFF80,  /* row  2: ████████████████████████████████ (monitor frame top) */
    0x7FFFFF80,  /* row  3 */
    0x7E00FF80,  /* row  4: frame sides + screen area */
    0x7E00FF80,  /* row  5 */
    0x7E00FF80,  /* row  6 */
    0x7E00FF80,  /* row  7 */
    0x7E00FF80,  /* row  8 */
    0x7E00FF80,  /* row  9 */
    0x7E00FF80,  /* row 10 */
    0x7E00FF80,  /* row 11 */
    0x7E00FF80,  /* row 12 */
    0x7E00FF80,  /* row 13 */
    0x7E00FF80,  /* row 14 */
    0x7FFFFF80,  /* row 15: monitor frame bottom */
    0x7FFFFF80,  /* row 16 */
    0x01FFE000,  /* row 17: bottom of screen housing */
    0x00FFE000,  /* row 18 */
    0x007FC000,  /* row 19: neck of stand */
    0x003F8000,  /* row 20 */
    0x003F8000,  /* row 21 */
    0x003F8000,  /* row 22 */
    0x007FC000,  /* row 23 */
    0x7FFFFF80,  /* row 24: base of stand */
    0x7FFFFF80,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Folder ── */
const uint32_t icon_folder[32] = {
    0x00000000,  /* row  0 */
    0x00000000,  /* row  1 */
    0x00000000,  /* row  2 */
    0x00000000,  /* row  3 */
    0x1FE00000,  /* row  4: folder tab top-left */
    0x3FF00000,  /* row  5 */
    0x7FFFFC00,  /* row  6: folder top edge starts */
    0xFFFFFC00,  /* row  7 */
    0xFFFFFC00,  /* row  8 */
    0xFFFFFC00,  /* row  9 */
    0xFFFFFC00,  /* row 10 */
    0xFFFFFC00,  /* row 11 */
    0xFFFFFC00,  /* row 12 */
    0xFFFFFC00,  /* row 13 */
    0xFFFFFC00,  /* row 14 */
    0xFFFFFC00,  /* row 15 */
    0xFFFFFC00,  /* row 16 */
    0xFFFFFC00,  /* row 17 */
    0xFFFFFC00,  /* row 18 */
    0xFFFFFC00,  /* row 19 */
    0xFFFFFC00,  /* row 20 */
    0xFFFFFC00,  /* row 21 */
    0x7FFFF800,  /* row 22: folder bottom */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Trash can with lid ── */
const uint32_t icon_recycle[32] = {
    0x00000000,  /* row  0 */
    0x00000000,  /* row  1 */
    0x03FC0000,  /* row  2: lid top edge */
    0x03FC0000,  /* row  3 */
    0x1FFFF000,  /* row  4: lid full width */
    0x1FFFF000,  /* row  5 */
    0x00000000,  /* row  6: gap between lid and body */
    0x0FFFE000,  /* row  7: body top */
    0x0F00E000,  /* row  8: body sides */
    0x0F18E000,  /* row  9: vertical lines inside */
    0x0F18E000,  /* row 10 */
    0x0F18E000,  /* row 11 */
    0x0F18E000,  /* row 12 */
    0x0F18E000,  /* row 13 */
    0x0F18E000,  /* row 14 */
    0x0F18E000,  /* row 15 */
    0x0F18E000,  /* row 16 */
    0x0F18E000,  /* row 17 */
    0x0F18E000,  /* row 18 */
    0x0F00E000,  /* row 19 */
    0x07FFC000,  /* row 20: body bottom */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Globe / Internet ── */
const uint32_t icon_internet[32] = {
    0x00000000,  /* row  0 */
    0x01FE0000,  /* row  1: top of circle */
    0x07FF8000,  /* row  2 */
    0x0FFFC000,  /* row  3 */
    0x1FFFE000,  /* row  4 */
    0x3FFFF000,  /* row  5 */
    0x3F81F000,  /* row  6: longitude line */
    0x7F00F800,  /* row  7 */
    0x7E00F800,  /* row  8 */
    0x7FFFF800,  /* row  9: equator line */
    0x7FFFF800,  /* row 10 */
    0x7E00F800,  /* row 11 */
    0x7F00F800,  /* row 12 */
    0x3F81F000,  /* row 13: longitude line */
    0x3FFFF000,  /* row 14 */
    0x1FFFE000,  /* row 15 */
    0x0FFFC000,  /* row 16 */
    0x07FF8000,  /* row 17 */
    0x01FE0000,  /* row 18: bottom of circle */
    0x00000000,  /* row 19 */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Gear / Settings ── */
const uint32_t icon_settings[32] = {
    0x00000000,  /* row  0 */
    0x01800000,  /* row  1: top tooth */
    0x01800000,  /* row  2 */
    0x07E00000,  /* row  3 */
    0x1FFE0000,  /* row  4: upper teeth + inner ring */
    0x3FFF0000,  /* row  5 */
    0x60180000,  /* row  6: left/right teeth */
    0xE01C0000,  /* row  7 */
    0xF03C0000,  /* row  8: wide teeth + center hole */
    0xF03C0000,  /* row  9 */
    0xE01C0000,  /* row 10 */
    0x601C0000,  /* row 11 */
    0x3FFF0000,  /* row 12 */
    0x1FFE0000,  /* row 13 */
    0x07E00000,  /* row 14 */
    0x01800000,  /* row 15: bottom tooth */
    0x01800000,  /* row 16 */
    0x00000000,  /* row 17 */
    0x00000000,  /* row 18 */
    0x00000000,  /* row 19 */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Terminal (black square with ">_" prompt) ── */
const uint32_t icon_terminal[32] = {
    0x00000000,  /* row  0 */
    0x7FFFFF80,  /* row  1: terminal window frame top */
    0x7FFFFF80,  /* row  2: title bar */
    0x7FFFFF80,  /* row  3 */
    0x7FFFFF80,  /* row  4: separator */
    0x40000080,  /* row  5: content area sides */
    0x40000080,  /* row  6 */
    0x4E000080,  /* row  7: ">" prompt character */
    0x47800080,  /* row  8 */
    0x43C00080,  /* row  9 */
    0x47800080,  /* row 10 */
    0x4E000080,  /* row 11 */
    0x40000080,  /* row 12 */
    0x43FC0080,  /* row 13: "_" cursor */
    0x40000080,  /* row 14 */
    0x40000080,  /* row 15 */
    0x40000080,  /* row 16 */
    0x40000080,  /* row 17 */
    0x40000080,  /* row 18 */
    0x40000080,  /* row 19 */
    0x7FFFFF80,  /* row 20: frame bottom */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── DOOM skull ── */
const uint32_t icon_doom[32] = {
    0x00000000,  /* row  0 */
    0x07FF8000,  /* row  1: top of skull */
    0x1FFFE000,  /* row  2 */
    0x3FFFF000,  /* row  3 */
    0x7FFFF800,  /* row  4 */
    0x7FFFF800,  /* row  5 */
    0x7FFFF800,  /* row  6 */
    0x7FFFF800,  /* row  7 */
    0x71C1C800,  /* row  8: eye sockets */
    0x71C1C800,  /* row  9 */
    0x71C1C800,  /* row 10 */
    0x71C1C800,  /* row 11 */
    0x7FFFF800,  /* row 12 */
    0x3FFFE000,  /* row 13: jaw area */
    0x1FF9E000,  /* row 14: teeth */
    0x1FF9E000,  /* row 15 */
    0x0F01C000,  /* row 16: lower jaw */
    0x07FF8000,  /* row 17 */
    0x03FF0000,  /* row 18 */
    0x01FE0000,  /* row 19: chin */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── US Flag (simplified: stripes + stars box) ── */
const uint32_t icon_flag_en[32] = {
    0x00000000,  /* row  0 */
    0xFFFFF800,  /* row  1: top stripe (red) */
    0xFFFFF800,  /* row  2 */
    0x00000000,  /* row  3: white stripe */
    0x00000000,  /* row  4 */
    0xFFFFF800,  /* row  5: red stripe */
    0xFFFFF800,  /* row  6 */
    0x00000000,  /* row  7: white stripe */
    0x00000000,  /* row  8 */
    0xFFFFF800,  /* row  9: red stripe */
    0xFFFFF800,  /* row 10 */
    0x00000000,  /* row 11: white stripe */
    0x00000000,  /* row 12 */
    0xFFFFF800,  /* row 13: red stripe */
    0xFFFFF800,  /* row 14 */
    0x00000000,  /* row 15: white stripe */
    0x00000000,  /* row 16 */
    0xFFFFF800,  /* row 17: red stripe */
    0xFFFFF800,  /* row 18 */
    0x00000000,  /* row 19: white stripe */
    0x00000000,  /* row 20 */
    0xFFFFF800,  /* row 21: red stripe */
    0xFFFFF800,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Russian tricolor (3 horizontal bands: white/blue/red) ── */
const uint32_t icon_flag_ru[32] = {
    0x00000000,  /* row  0 */
    0xFFFFF800,  /* row  1: white band (top) */
    0xFFFFF800,  /* row  2 */
    0xFFFFF800,  /* row  3 */
    0xFFFFF800,  /* row  4 */
    0xFFFFF800,  /* row  5 */
    0xFFFFF800,  /* row  6 */
    0xFFFFF800,  /* row  7 */
    0xFFFFF800,  /* row  8 */
    0xFFFFF800,  /* row  9 */
    0xFFFFF800,  /* row 10: blue band (middle) */
    0xFFFFF800,  /* row 11 */
    0xFFFFF800,  /* row 12 */
    0xFFFFF800,  /* row 13 */
    0xFFFFF800,  /* row 14 */
    0xFFFFF800,  /* row 15 */
    0xFFFFF800,  /* row 16 */
    0xFFFFF800,  /* row 17 */
    0xFFFFF800,  /* row 18 */
    0xFFFFF800,  /* row 19: red band (bottom) */
    0xFFFFF800,  /* row 20 */
    0xFFFFF800,  /* row 21 */
    0xFFFFF800,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Network / Antenna ── */
const uint32_t icon_network[32] = {
    0x00000000,  /* row  0 */
    0x00180000,  /* row  1: antenna top */
    0x00180000,  /* row  2 */
    0x003C0000,  /* row  3 */
    0x007E0000,  /* row  4 */
    0x00FF0000,  /* row  5 */
    0x01FF8000,  /* row  6 */
    0x03FFC000,  /* row  7 */
    0x07FFE000,  /* row  8 */
    0x0FFFF000,  /* row  9 */
    0x1FFFF800,  /* row 10 */
    0x00180000,  /* row 11: antenna shaft */
    0x00180000,  /* row 12 */
    0x00180000,  /* row 13 */
    0x00180000,  /* row 14 */
    0x00180000,  /* row 15 */
    0x003C0000,  /* row 16: base */
    0x007E0000,  /* row 17 */
    0x00FF0000,  /* row 18 */
    0x01FF8000,  /* row 19 */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Speaker with sound waves ── */
const uint32_t icon_volume[32] = {
    0x00000000,  /* row  0 */
    0x00000000,  /* row  1 */
    0x01800000,  /* row  2: speaker cone point */
    0x07800000,  /* row  3 */
    0x0F800000,  /* row  4 */
    0x1F800000,  /* row  5 */
    0x3F800000,  /* row  6 */
    0x7FC00000,  /* row  7: speaker wide */
    0x7FC00000,  /* row  8 */
    0x7FC00000,  /* row  9 */
    0x7FC00000,  /* row 10 */
    0x7FC00000,  /* row 11 */
    0x7FC00000,  /* row 12 */
    0x3F800000,  /* row 13 */
    0x1F800000,  /* row 14 */
    0x0F800000,  /* row 15 */
    0x07800000,  /* row 16 */
    0x01800000,  /* row 17 */
    0x00000000,  /* row 18 */
    0x00000000,  /* row 19 */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};

/* ── Battery outline with charge indicator ── */
const uint32_t icon_battery[32] = {
    0x00000000,  /* row  0 */
    0x00000000,  /* row  1 */
    0x00000000,  /* row  2 */
    0x03C00000,  /* row  3: battery nub (positive terminal) */
    0x03C00000,  /* row  4 */
    0x1FFFFE00,  /* row  5: battery body top */
    0x1FFFFE00,  /* row  6 */
    0x18003E00,  /* row  7: body sides */
    0x18003E00,  /* row  8 */
    0x18003E00,  /* row  9 */
    0x1FFFFE00,  /* row 10: charge level fill (75%) */
    0x1FFFFE00,  /* row 11 */
    0x1FFFFE00,  /* row 12 */
    0x1FFFFE00,  /* row 13 */
    0x1FFFFE00,  /* row 14 */
    0x18003E00,  /* row 15 */
    0x18003E00,  /* row 16 */
    0x18003E00,  /* row 17 */
    0x1FFFFE00,  /* row 18: battery body bottom */
    0x1FFFFE00,  /* row 19 */
    0x00000000,  /* row 20 */
    0x00000000,  /* row 21 */
    0x00000000,  /* row 22 */
    0x00000000,  /* row 23 */
    0x00000000,  /* row 24 */
    0x00000000,  /* row 25 */
    0x00000000,  /* row 26 */
    0x00000000,  /* row 27 */
    0x00000000,  /* row 28 */
    0x00000000,  /* row 29 */
    0x00000000,  /* row 30 */
    0x00000000   /* row 31 */
};
