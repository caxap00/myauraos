#include "shell.h"
#include "gfx.h"
#include "keyboard.h"
#include "mouse.h"
#include "rtc.h"
#include "types.h"

/* ── Layout constants ─────────────────────────────────────────────────────── */
#define SCREEN_W        320
#define SCREEN_H        200

#define MENU_Y          0
#define MENU_H          12
#define DESK_Y          12
#define DESK_H          155
#define DOCK_Y          167
#define DOCK_H          33

/* Terminal window */
#define WIN_X           5
#define WIN_Y           14
#define WIN_W           310
#define WIN_H           148
#define TITLE_H         15

/* Terminal content area (inside window, below title bar) */
#define TERM_X          (WIN_X + 2)
#define TERM_Y          (WIN_Y + TITLE_H + 2)
#define TERM_W          (WIN_W - 4)
#define TERM_H_PX       (WIN_H - TITLE_H - 4)
#define TERM_COLS       (TERM_W / 8)
#define TERM_ROWS       (TERM_H_PX / 8)

/* Dock icon layout */
#define DOCK_ICON_W     28
#define DOCK_ICON_H     28
#define DOCK_ICON_Y     (DOCK_Y + 3)
#define DOCK_ICON_COUNT 5
#define DOCK_SLOT_W     48
#define DOCK_START_X    ((SCREEN_W - DOCK_ICON_COUNT * DOCK_SLOT_W) / 2)

/* ── Terminal state ───────────────────────────────────────────────────────── */
static uint8_t term_buf[20][40];      /* character buffer  */
static uint8_t term_col_buf[20][40];  /* foreground color  */
static int     term_row  = 0;
static int     term_col  = 0;
static uint8_t term_color = COL_TERMTEXT;
static char    cmd_buf[256];

/* ── Mouse state ──────────────────────────────────────────────────────────── */
#define CURSOR_W 5
#define CURSOR_H 8

static int     g_mx = 160;
static int     g_my = 100;
static int     g_cursor_drawn = 0;
static uint8_t g_cursor_save[CURSOR_H][CURSOR_W];

/* Arrow cursor: 1 = opaque cursor pixel, 0 = transparent */
static const uint8_t cursor_shape[CURSOR_H][CURSOR_W] = {
    {1,0,0,0,0},
    {1,1,0,0,0},
    {1,1,1,0,0},
    {1,1,1,1,0},
    {1,1,1,1,1},
    {1,1,1,0,0},
    {1,0,1,1,0},
    {0,0,0,1,1},
};

/* ── String helpers ───────────────────────────────────────────────────────── */
static int k_strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

static int k_strlen(const char *s) {
    int n = 0;
    while (*s++) n++;
    return n;
}

/* ── Mouse cursor ─────────────────────────────────────────────────────────── */
static void cursor_erase(void) {
    if (!g_cursor_drawn) return;
    for (int cy = 0; cy < CURSOR_H; cy++)
        for (int cx = 0; cx < CURSOR_W; cx++)
            gfx_pixel(g_mx + cx, g_my + cy, g_cursor_save[cy][cx]);
    g_cursor_drawn = 0;
}

static void cursor_draw(int x, int y) {
    for (int cy = 0; cy < CURSOR_H; cy++)
        for (int cx = 0; cx < CURSOR_W; cx++)
            g_cursor_save[cy][cx] = gfx_get_pixel(x + cx, y + cy);
    for (int cy = 0; cy < CURSOR_H; cy++)
        for (int cx = 0; cx < CURSOR_W; cx++)
            if (cursor_shape[cy][cx])
                gfx_pixel(x + cx, y + cy, COL_CURSOR);
    g_cursor_drawn = 1;
}

static int update_mouse(void) {
    static int prev_left = 0;
    int nx = mouse_state.x;
    int ny = mouse_state.y;
    if (nx != g_mx || ny != g_my) {
        cursor_erase();
        g_mx = nx;
        g_my = ny;
        cursor_draw(g_mx, g_my);
        mouse_state.moved = 0;
    }
    int cur_left = mouse_state.left;
    int clicked  = (!prev_left && cur_left) ? 1 : 0;
    prev_left    = cur_left;
    return clicked;
}

/* ── Terminal rendering ───────────────────────────────────────────────────── */
static void term_render_line(int row) {
    int px = TERM_X;
    int py = TERM_Y + row * 8;
    for (int c = 0; c < TERM_COLS; c++) {
        uint8_t ch   = term_buf[row][c];
        uint8_t fcol = term_col_buf[row][c];
        gfx_char(px + c * 8, py,
                 ch   ? (char)ch : ' ',
                 fcol ? fcol     : COL_WINCONTENT,
                 COL_WINCONTENT);
    }
}

static void term_render_all(void) {
    for (int r = 0; r < TERM_ROWS; r++)
        term_render_line(r);
}

static void term_scroll(void) {
    int r, c;
    for (r = 0; r < TERM_ROWS - 1; r++) {
        for (c = 0; c < TERM_COLS; c++) {
            term_buf[r][c]     = term_buf[r + 1][c];
            term_col_buf[r][c] = term_col_buf[r + 1][c];
        }
    }
    for (c = 0; c < TERM_COLS; c++) {
        term_buf[TERM_ROWS - 1][c]     = 0;
        term_col_buf[TERM_ROWS - 1][c] = 0;
    }
    term_row = TERM_ROWS - 1;
    term_render_all();
}

static void term_putchar(char ch) {
    if (ch == '\n') {
        term_col = 0;
        term_row++;
        if (term_row >= TERM_ROWS) term_scroll();
        return;
    }
    if (ch == '\b') {
        if (term_col > 0) {
            term_col--;
            term_buf[term_row][term_col]     = ' ';
            term_col_buf[term_row][term_col] = COL_WINCONTENT;
            gfx_char(TERM_X + term_col * 8, TERM_Y + term_row * 8,
                     ' ', COL_WINCONTENT, COL_WINCONTENT);
        }
        return;
    }
    if (term_col >= TERM_COLS) {
        term_col = 0;
        term_row++;
        if (term_row >= TERM_ROWS) term_scroll();
    }
    term_buf[term_row][term_col]     = (uint8_t)ch;
    term_col_buf[term_row][term_col] = term_color;
    gfx_char(TERM_X + term_col * 8, TERM_Y + term_row * 8,
             ch, term_color, COL_WINCONTENT);
    term_col++;
}

static void term_puts(const char *s) {
    while (*s) term_putchar(*s++);
}

static void term_puts_color(const char *s, uint8_t color) {
    uint8_t saved = term_color;
    term_color = color;
    term_puts(s);
    term_color = saved;
}

static void term_clear(void) {
    int r, c;
    for (r = 0; r < TERM_ROWS; r++)
        for (c = 0; c < TERM_COLS; c++) {
            term_buf[r][c]     = 0;
            term_col_buf[r][c] = 0;
        }
    term_row   = 0;
    term_col   = 0;
    term_color = COL_TERMTEXT;
    gfx_rect(TERM_X, TERM_Y, TERM_W, TERM_H_PX, COL_WINCONTENT);
}

/* ── UI drawing ───────────────────────────────────────────────────────────── */

static void draw_menubar(void) {
    gfx_rect(0, MENU_Y, SCREEN_W, MENU_H, COL_MENUBAR);
    /* Apple-ish logo: small filled circle */
    gfx_circle_fill(8, 6, 3, COL_WHITE);
    /* Menu items */
    gfx_str( 16, 2, "Finder", COL_MENUTEXT, COL_MENUBAR);
    gfx_str( 64, 2, "File",   COL_MENUTEXT, COL_MENUBAR);
    gfx_str( 96, 2, "Edit",   COL_MENUTEXT, COL_MENUBAR);
    gfx_str(128, 2, "View",   COL_MENUTEXT, COL_MENUBAR);
    gfx_str(160, 2, "Help",   COL_MENUTEXT, COL_MENUBAR);
    /* 1px bottom border */
    gfx_hline(MENU_H - 1, 0, SCREEN_W - 1, COL_DGRAY);
}

static void draw_clock(void) {
    uint8_t h, m, s;
    rtc_get(&h, &m, &s);
    /* Clear clock area (8 chars for HH:MM:SS = 64px wide) */
    int x = 258;
    gfx_rect(x, 2, 62, 8, COL_MENUBAR);
    /* HH */
    gfx_char(x,      2, (char)('0' + h / 10), COL_MENUTEXT, COL_MENUBAR);
    gfx_char(x +  8, 2, (char)('0' + h % 10), COL_MENUTEXT, COL_MENUBAR);
    gfx_char(x + 16, 2, ':',                   COL_MGRAY,    COL_MENUBAR);
    /* MM */
    gfx_char(x + 24, 2, (char)('0' + m / 10), COL_MENUTEXT, COL_MENUBAR);
    gfx_char(x + 32, 2, (char)('0' + m % 10), COL_MENUTEXT, COL_MENUBAR);
    gfx_char(x + 40, 2, ':',                   COL_MGRAY,    COL_MENUBAR);
    /* SS */
    gfx_char(x + 48, 2, (char)('0' + s / 10), COL_MENUTEXT, COL_MENUBAR);
    gfx_char(x + 56, 2, (char)('0' + s % 10), COL_MENUTEXT, COL_MENUBAR);
}

static void draw_window(void) {
    /* Outer border + full fill with title color */
    gfx_rect_border(WIN_X, WIN_Y, WIN_W, WIN_H, COL_WINBORDER, COL_WINTITLE);

    /* Title bar fill (inside border) */
    gfx_rect(WIN_X + 1, WIN_Y + 1, WIN_W - 2, TITLE_H - 1, COL_WINTITLE);

    /* Traffic light circles: red, yellow, green */
    gfx_circle_fill(WIN_X + 12, WIN_Y + 7, 5, COL_TRAFFIC_R);
    gfx_circle_fill(WIN_X + 26, WIN_Y + 7, 5, COL_TRAFFIC_Y);
    gfx_circle_fill(WIN_X + 40, WIN_Y + 7, 5, COL_TRAFFIC_G);

    /* Title text centered in title bar */
    gfx_str_centered(WIN_Y + 4, "Terminal",
                     COL_TITLEACTIVE, COL_WINTITLE, WIN_X, WIN_W);

    /* Separator line below title */
    gfx_hline(WIN_Y + TITLE_H, WIN_X + 1, WIN_X + WIN_W - 2, COL_WINBORDER);

    /* Content area background */
    gfx_rect(WIN_X + 1, WIN_Y + TITLE_H + 1,
             WIN_W - 2, WIN_H - TITLE_H - 2, COL_WINCONTENT);
}

static const char *dock_labels[DOCK_ICON_COUNT] = {
    "Finder", "Terminal", "Settings", "About", "DOOM"
};

static const uint8_t dock_icon_colors[DOCK_ICON_COUNT] = {
    COL_FINDER, COL_TERM_ICON, COL_SET_ICON, COL_ABOUT_ICON, COL_DOOM_ICON
};

static void draw_dock(void) {
    /* Dock background */
    gfx_rect(0, DOCK_Y, SCREEN_W, DOCK_H, COL_DOCK);
    /* Top border line */
    gfx_hline(DOCK_Y, 0, SCREEN_W - 1, COL_DOCKBORDER);

    for (int i = 0; i < DOCK_ICON_COUNT; i++) {
        int ix = DOCK_START_X + i * DOCK_SLOT_W +
                 (DOCK_SLOT_W - DOCK_ICON_W) / 2;
        int iy = DOCK_ICON_Y;

        /* Icon background with border */
        gfx_rect_border(ix, iy, DOCK_ICON_W, DOCK_ICON_H,
                        COL_WINBORDER, dock_icon_colors[i]);

        /* Icon label: show up to 4 chars centered inside icon */
        const char *lbl  = dock_labels[i];
        int         llen = k_strlen(lbl);
        if (llen <= 4) {
            int lx = ix + (DOCK_ICON_W - llen * 8) / 2;
            gfx_str(lx, iy + 10, lbl, COL_WHITE, dock_icon_colors[i]);
        } else {
            /* First 3 chars + '.' abbreviated label */
            char abbr[5];
            abbr[0] = lbl[0];
            abbr[1] = lbl[1];
            abbr[2] = lbl[2];
            abbr[3] = '.';
            abbr[4] = '\0';
            gfx_str(ix + 2, iy + 10, abbr, COL_WHITE, dock_icon_colors[i]);
        }
    }
}

static void draw_desktop(void) {
    gfx_desktop_gradient();
    draw_window();
    draw_dock();
}

static void draw_ui(void) {
    draw_menubar();
    draw_desktop();
    draw_clock();
    term_clear();
}

/* ── Prompt ───────────────────────────────────────────────────────────────── */
static void show_prompt(void) {
    term_puts_color("AuraOS", COL_ACCENT);
    term_puts_color(":~ $ ",  COL_TERMGREEN);
    term_color = COL_TERMTEXT;
}

/* ── Modal event loop ─────────────────────────────────────────────────────── */
static void modal_run(void) {
    while (1) {
        draw_clock();
        update_mouse();
        if (kb_has_char()) {
            char c = kb_getchar();
            if (c == 27) break;  /* ESC closes modal */
        }
    }
    cursor_erase();
    term_clear();
    cursor_draw(g_mx, g_my);
}

/* ── App modal windows ────────────────────────────────────────────────────── */
static void open_finder(void) {
    term_clear();
    term_puts_color("Finder\n",                          COL_FINDER);
    term_puts_color("-------\n",                         COL_DGRAY);
    term_puts_color("Location: / (boot volume)\n\n",     COL_LGRAY);
    term_puts_color("Name            Type      Size\n",  COL_ACCENT);
    term_puts_color("doom.wad        WAD   12408292\n",  COL_TERMTEXT);
    term_puts_color("boot/           DIR         -\n",   COL_TERMTEXT);
    term_puts_color("kernel/         DIR         -\n",   COL_TERMTEXT);
    term_puts_color("\n",                                COL_TERMTEXT);
    term_puts_color("[!] No FAT12 driver - boot manifest\n", COL_RED);
    term_puts_color("\nPress ESC to close\n",            COL_MGRAY);
    modal_run();
}

static void open_terminal(void) {
    term_clear();
    term_puts_color("AuraOS Terminal\n",           COL_ACCENT);
    term_puts_color("Type 'help' for commands.\n", COL_LGRAY);
    term_puts_color("\nPress ESC to return.\n",    COL_MGRAY);
    modal_run();
}

static void open_settings(void) {
    uint8_t h, m, s;
    term_clear();
    term_puts_color("System Settings\n",                 COL_SET_ICON);
    term_puts_color("---------------\n",                 COL_DGRAY);
    term_puts_color("CPU:       x86 32-bit Protected\n", COL_TERMTEXT);
    term_puts_color("Memory:    32 MB (QEMU)\n",         COL_TERMTEXT);
    term_puts_color("Display:   VGA Mode 13h 320x200\n", COL_TERMTEXT);
    term_puts_color("Mouse:     PS/2 (IRQ12)\n",         COL_TERMTEXT);
    term_puts_color("Keyboard:  PS/2 (IRQ1)\n",          COL_TERMTEXT);
    term_puts_color("\nTime: ", COL_ACCENT);
    rtc_get(&h, &m, &s);
    term_putchar((char)('0' + h / 10)); term_putchar((char)('0' + h % 10));
    term_putchar(':');
    term_putchar((char)('0' + m / 10)); term_putchar((char)('0' + m % 10));
    term_putchar(':');
    term_putchar((char)('0' + s / 10)); term_putchar((char)('0' + s % 10));
    term_putchar('\n');
    term_puts_color("\nPress ESC to close\n", COL_MGRAY);
    modal_run();
}

static void open_about(void) {
    term_clear();
    term_puts_color("\n  AuraOS v0.3\n",              COL_ABOUT_ICON);
    term_puts_color("  -----------\n",                COL_DGRAY);
    term_puts_color("  Arch:     x86 32-bit PM\n",    COL_TERMTEXT);
    term_puts_color("  Build:    NASM + GCC -m32\n",  COL_TERMTEXT);
    term_puts_color("  Display:  Mode 13h 320x200\n", COL_TERMTEXT);
    term_puts_color("  Input:    PS/2 KB + Mouse\n",  COL_TERMTEXT);
    term_puts_color("\nPress ESC to close\n",         COL_MGRAY);
    modal_run();
}

static void open_doom(void) {
    term_clear();
    term_puts_color("  DOOM LAUNCHER\n",                       COL_DOOM_ICON);
    term_puts_color("  =============\n",                       COL_DGRAY);
    term_puts_color("\n  [*] 32-bit Protected Mode\n",         COL_GREEN);
    term_puts_color("  [*] PS/2 Keyboard + Mouse\n",           COL_GREEN);
    term_puts_color("  [*] VGA Mode 13h 320x200\n",            COL_GREEN);
    term_puts_color("  [ ] FAT12 Filesystem\n",                COL_YELLOW);
    term_puts_color("  [ ] DOOM Engine (doomgeneric)\n",       COL_YELLOW);
    term_puts_color("  [ ] C Runtime (malloc/memcpy)\n",       COL_YELLOW);
    term_puts_color("  [ ] PIT Timer (IRQ0)\n",                COL_YELLOW);
    term_puts_color("\n  Next: FAT12 then doomgeneric\n",      COL_ACCENT);
    term_puts_color("  Press ESC to close\n",                  COL_MGRAY);
    modal_run();
}

/* ── Dock click dispatch ──────────────────────────────────────────────────── */
static void handle_dock_click(int x) {
    int i;
    for (i = 0; i < DOCK_ICON_COUNT; i++) {
        int ix = DOCK_START_X + i * DOCK_SLOT_W +
                 (DOCK_SLOT_W - DOCK_ICON_W) / 2;
        if (x >= ix && x < ix + DOCK_ICON_W) {
            cursor_erase();
            if      (i == 0) open_finder();
            else if (i == 1) open_terminal();
            else if (i == 2) open_settings();
            else if (i == 3) open_about();
            else if (i == 4) open_doom();
            show_prompt();
            cursor_draw(g_mx, g_my);
            return;
        }
    }
}

/* ── Terminal commands ────────────────────────────────────────────────────── */
static void cmd_help(void) {
    term_puts_color("\nCommands:\n",     COL_ACCENT);
    term_puts_color("  help        ",   COL_TERMGREEN); term_puts("This help\n");
    term_puts_color("  about       ",   COL_TERMGREEN); term_puts("About AuraOS\n");
    term_puts_color("  clear       ",   COL_TERMGREEN); term_puts("Clear screen\n");
    term_puts_color("  echo <text> ",   COL_TERMGREEN); term_puts("Print text\n");
    term_puts_color("  reboot      ",   COL_TERMGREEN); term_puts("Reboot\n");
    term_puts_color("  halt        ",   COL_TERMGREEN); term_puts("Halt CPU\n\n");
}

static void cmd_about(void) {
    term_puts_color("\nAuraOS v0.3 - x86 32-bit bare-metal\n",
                    COL_ABOUT_ICON);
    term_puts_color("Mode 13h 320x200 | PS/2 KB+Mouse\n\n",
                    COL_LGRAY);
}

static int parse_args(char *line, char **argv) {
    int   argc = 0;
    char *p    = line;
    while (*p) {
        while (*p == ' ') p++;
        if (!*p) break;
        argv[argc++] = p;
        if (argc >= 16) break;
        while (*p && *p != ' ') p++;
        if (*p) *p++ = '\0';
    }
    return argc;
}

static void cmd_echo(int argc, char **argv) {
    int i;
    for (i = 1; i < argc; i++) {
        term_puts(argv[i]);
        if (i < argc - 1) term_putchar(' ');
    }
    term_putchar('\n');
}

static void dispatch(char *line) {
    char *argv[16];
    int   argc = parse_args(line, argv);
    if (argc == 0) return;

    if (k_strcmp(argv[0], "help")   == 0) { cmd_help();           return; }
    if (k_strcmp(argv[0], "about")  == 0) { cmd_about();          return; }
    if (k_strcmp(argv[0], "clear")  == 0) { term_clear();         return; }
    if (k_strcmp(argv[0], "echo")   == 0) { cmd_echo(argc, argv); return; }

    if (k_strcmp(argv[0], "reboot") == 0) {
        term_puts_color("Rebooting...\n", COL_YELLOW);
        outb(0x64, 0xFE);
        __asm__ volatile("cli; hlt");
        return;
    }

    if (k_strcmp(argv[0], "halt") == 0) {
        term_puts_color("Halted.\n", COL_RED);
        __asm__ volatile("cli; hlt");
        return;
    }

    term_puts_color("Unknown: ", COL_RED);
    term_puts(argv[0]);
    term_puts("\n");
}

/* ── Main shell entry point ───────────────────────────────────────────────── */
void shell_run(void) {
    int len = 0;

    gfx_init();
    draw_ui();
    cursor_draw(g_mx, g_my);

    term_puts_color("Welcome to AuraOS!\n",                   COL_GREEN);
    term_puts_color("Click dock icons or type commands.\n\n", COL_LGRAY);
    show_prompt();

    while (1) {
        draw_clock();
        int click = update_mouse();

        /* Dock click: left button pressed while in dock area */
        if (click && g_my >= DOCK_Y && g_my < SCREEN_H) {
            handle_dock_click(g_mx);
        }

        if (kb_has_char()) {
            char c = kb_getchar();
            if (c == '\n' || c == '\r') {
                term_putchar('\n');
                cmd_buf[len] = '\0';
                dispatch(cmd_buf);
                show_prompt();
                len = 0;
            } else if (c == '\b') {
                if (len > 0) { len--; term_putchar('\b'); }
            } else if (len < 255) {
                cmd_buf[len++] = c;
                term_putchar(c);
            }
        }
    }
}
