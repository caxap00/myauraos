#include "shell.h"
#include "gfx.h"
#include "keyboard.h"
#include "fs.h"
#include "settings.h"
#include "string.h"
#include "types.h"

/* ── Colour fallbacks ────────────────────────────────────────────────────*/
#ifndef COL_TITLE_L
#define COL_TITLE_L  0x0A246A
#endif
#ifndef COL_TITLE_R
#define COL_TITLE_R  0x3A6EBF
#endif
#ifndef COL_WHITE
#define COL_WHITE    0xFFFFFF
#endif
#ifndef COL_BLACK
#define COL_BLACK    0x000000
#endif
#undef  COL_TERM_BG
#define COL_TERM_BG  0x000000
#undef  COL_TERM_FG
#define COL_TERM_FG  0x00FF00  /* green prompt text */
#define COL_TERM_DIM 0xAAFFAA  /* dimmer green for output */
#define COL_TERM_ERR 0xFF4444  /* red for errors */
#define COL_TERM_SYS 0x44AAFF  /* cyan for system info */

/* ── Terminal geometry ───────────────────────────────────────────────────*/
#define TITLE_H   24
#define MARGIN_X   8
#define MARGIN_Y   6
#define CHAR_W     8
#define CHAR_H    14   /* line height incl. spacing */
#define MAX_LINES  24
#define MAX_COLS   60  /* max chars per line         */
#define MAX_INPUT  80  /* max input buffer length    */
#define BTN_SZ     16

/* ── Terminal state ──────────────────────────────────────────────────────*/
static int    s_win_x, s_win_y, s_win_w, s_win_h;
static int    s_cont_x, s_cont_y, s_cont_w, s_cont_h;
static int    s_lines;
static char   s_buf[MAX_LINES][MAX_COLS + 1];
static uint32_t s_col[MAX_LINES];
static char   s_input[MAX_INPUT + 1];
static int    s_input_len;
static int    s_cursor_vis;
static uint32_t s_blink_tick;

static int s_close_x, s_close_y;

/* ── Helpers ─────────────────────────────────────────────────────────────*/

static void term_scroll(void) {
    int i;
    for (i = 0; i < MAX_LINES - 1; i++) {
        k_strcpy(s_buf[i], s_buf[i + 1]);
        s_col[i] = s_col[i + 1];
    }
    s_buf[MAX_LINES - 1][0] = '\0';
    s_col[MAX_LINES - 1]    = COL_TERM_FG;
    if (s_lines > 0) s_lines--;
}

static void term_push(const char *line, uint32_t col) {
    if (s_lines >= MAX_LINES) term_scroll();
    k_strncpy(s_buf[s_lines], line, MAX_COLS);
    s_buf[s_lines][MAX_COLS] = '\0';
    s_col[s_lines] = col;
    s_lines++;
}

static void term_push_empty(void) {
    term_push("", COL_TERM_FG);
}

/* ── Window drawing ───────────────────────────────────────────────────────*/

static void draw_title_bar(void) {
    gfx_rect_grad_h(s_win_x, s_win_y, s_win_w, TITLE_H, COL_TITLE_L, COL_TITLE_R);
    gfx_str_trans(s_win_x + 8, s_win_y + 8, "AuraOS Terminal", COL_WHITE);

    /* Control buttons: [_][□][X] */
    int bx = s_win_x + s_win_w - 3 * (BTN_SZ + 2) - 4;
    int by = s_win_y + 4;

    /* Minimise */
    gfx_rect(bx, by, BTN_SZ, BTN_SZ, 0xC0C8E0);
    gfx_str (bx + 4, by + 9, "_", 0x000000, 0xC0C8E0);

    /* Maximise */
    gfx_rect(bx + BTN_SZ + 2, by, BTN_SZ, BTN_SZ, 0xC0C8E0);
    gfx_str (bx + BTN_SZ + 6, by + 4, "o", 0x000000, 0xC0C8E0);

    /* Close */
    s_close_x = bx + 2 * (BTN_SZ + 2);
    s_close_y = by;
    gfx_rect(s_close_x, by, BTN_SZ, BTN_SZ, 0xC04040);
    gfx_str (s_close_x + 4, by + 4, "X", COL_WHITE, 0xC04040);
}

static void draw_content(void) {
    gfx_rect(s_cont_x, s_cont_y, s_cont_w, s_cont_h, COL_TERM_BG);

    int i;
    for (i = 0; i < s_lines; i++) {
        int ty = s_cont_y + MARGIN_Y + i * CHAR_H;
        if (ty + CHAR_H > s_cont_y + s_cont_h) break;
        if (s_buf[i][0])
            gfx_str(s_cont_x + MARGIN_X, ty, s_buf[i], s_col[i], COL_TERM_BG);
    }

    /* Input line */
    {
        int py = s_cont_y + MARGIN_Y + s_lines * CHAR_H;
        if (py + CHAR_H <= s_cont_y + s_cont_h) {
            char prompt[] = "C:\\> ";
            int prompt_len = 5; /* length of "C:\> " */
            gfx_str(s_cont_x + MARGIN_X, py, prompt, COL_TERM_FG, COL_TERM_BG);
            int px = s_cont_x + MARGIN_X + prompt_len * CHAR_W;
            if (s_input_len > 0)
                gfx_str(px, py, s_input, COL_TERM_FG, COL_TERM_BG);
            /* Blinking underscore cursor */
            if (s_cursor_vis) {
                int cx = px + s_input_len * CHAR_W;
                if (cx + CHAR_W <= s_cont_x + s_cont_w)
                    gfx_rect(cx, py + CHAR_H - 3, CHAR_W, 2, COL_TERM_FG);
            }
        }
    }
}

static void full_redraw(void) {
    /* Outer border */
    gfx_rect(s_win_x - 1, s_win_y - 1, s_win_w + 2, s_win_h + 2, 0x0A246A);
    /* Drop shadow */
    gfx_rect(s_win_x + 4, s_win_y + 4, s_win_w, s_win_h, 0x303030);
    draw_title_bar();
    draw_content();
}

/* ── Command execution ────────────────────────────────────────────────────*/

static void cmd_help(void) {
    term_push("Commands:", COL_TERM_SYS);
    term_push("  help              show this help",   COL_TERM_DIM);
    term_push("  about             about AuraOS",     COL_TERM_DIM);
    term_push("  ver               OS version",       COL_TERM_DIM);
    term_push("  clear             clear screen",     COL_TERM_DIM);
    term_push("  echo <text>       print text",       COL_TERM_DIM);
    term_push("  ls                list files",       COL_TERM_DIM);
    term_push("  reboot            reboot system",    COL_TERM_DIM);
    term_push("  halt              halt system",      COL_TERM_DIM);
}

static void cmd_about(void) {
    term_push("AuraOS v1.0 -- bare-metal x86 OS",     COL_TERM_SYS);
    term_push("Windows XP-style graphical shell",     COL_TERM_DIM);
    term_push("1024x768 VGA, integer arithmetic only", COL_TERM_DIM);
    term_push("(C) 2026 AuraOS Project",               COL_TERM_DIM);
}

static void cmd_ver(void) {
    term_push("AuraOS Version 1.0.0 (build 2026)", COL_TERM_SYS);
    term_push("Arch:  x86 32-bit protected mode",   COL_TERM_DIM);
    term_push("Shell: AuraShell 1.0",               COL_TERM_DIM);
    term_push("FS:    AuraFS rev 01",               COL_TERM_DIM);
}

static void cmd_clear(void) {
    int i;
    for (i = 0; i < MAX_LINES; i++) {
        s_buf[i][0] = '\0';
        s_col[i]    = COL_TERM_FG;
    }
    s_lines = 0;
}

static void cmd_echo(const char *args) {
    if (args && *args)
        term_push(args, COL_TERM_DIM);
    else
        term_push_empty();
}

static void cmd_ls(void) {
    if (!g_fs_ready) {
        term_push("Error: filesystem not available.", COL_TERM_ERR);
        return;
    }
    if (g_fs_dir.num_files == 0) {
        term_push("(directory empty)", COL_TERM_DIM);
        return;
    }
    char line[MAX_COLS + 1];
    int i;
    for (i = 0; i < g_fs_dir.num_files; i++) {
        k_memset(line, ' ', MAX_COLS);
        line[MAX_COLS] = '\0';
        /* name at col 0 */
        int nlen = k_strlen(g_fs_dir.entries[i].name);
        k_memcpy(line, g_fs_dir.entries[i].name, (size_t)nlen);
        /* size at col 22 */
        char szstr[12];
        k_itoa(g_fs_dir.entries[i].size, szstr);
        int sl = k_strlen(szstr);
        k_memcpy(line + 22, szstr, (size_t)sl);
        /* " bytes" at col 22+sl */
        static const char bytes_str[] = " bytes";
        k_memcpy(line + 22 + sl, bytes_str, 6);
        line[22 + sl + 6] = '\0';
        term_push(line, COL_TERM_DIM);
    }
}

static void cmd_reboot(void) {
    term_push("System rebooting...", COL_TERM_ERR);
    draw_content();
    __asm__ volatile("outb %0, %1" :: "a"((uint8_t)0xFE), "Nd"((uint16_t)0x64));
}

static void cmd_halt(void) {
    term_push("System halted. Power off.", COL_TERM_ERR);
    draw_content();
    __asm__ volatile("cli; hlt");
}

static void execute(const char *cmd) {
    /* Echo command */
    char echo_line[MAX_INPUT + 8];
    k_strcpy(echo_line, "C:\\> ");
    k_cat   (echo_line, cmd);
    term_push(echo_line, COL_TERM_FG);

    /* Skip leading spaces */
    while (*cmd == ' ') cmd++;
    if (!*cmd) return;

    if (k_strncmp(cmd, "help",   4) == 0 && (!cmd[4] || cmd[4] == ' ')) { cmd_help();  return; }
    if (k_strncmp(cmd, "about",  5) == 0 && (!cmd[5] || cmd[5] == ' ')) { cmd_about(); return; }
    if (k_strncmp(cmd, "ver",    3) == 0 && (!cmd[3] || cmd[3] == ' ')) { cmd_ver();   return; }
    if (k_strncmp(cmd, "clear",  5) == 0 && (!cmd[5] || cmd[5] == ' ')) { cmd_clear(); return; }
    if (k_strncmp(cmd, "ls",     2) == 0 && (!cmd[2] || cmd[2] == ' ')) { cmd_ls();    return; }
    if (k_strncmp(cmd, "reboot", 6) == 0 && (!cmd[6] || cmd[6] == ' ')) { cmd_reboot(); return; }
    if (k_strncmp(cmd, "halt",   4) == 0 && (!cmd[4] || cmd[4] == ' ')) { cmd_halt();  return; }

    if (k_strncmp(cmd, "echo", 4) == 0 && (!cmd[4] || cmd[4] == ' ')) {
        const char *args = cmd + 4;
        while (*args == ' ') args++;
        cmd_echo(args);
        return;
    }

    /* Unknown */
    char err[MAX_INPUT + 36];
    k_strcpy(err, "Unknown command: '");
    k_cat   (err, cmd);
    k_cat   (err, "'");
    term_push(err, COL_TERM_ERR);
}

/* ── Public: shell_run_window ─────────────────────────────────────────────*/
void shell_run_window(int win_x, int win_y, int win_w, int win_h) {
    s_win_x = win_x;
    s_win_y = win_y;
    s_win_w = win_w;
    s_win_h = win_h;

    s_cont_x = s_win_x;
    s_cont_y = s_win_y + TITLE_H;
    s_cont_w = s_win_w;
    s_cont_h = s_win_h - TITLE_H;

    /* Reset terminal state */
    int i;
    for (i = 0; i < MAX_LINES; i++) {
        s_buf[i][0] = '\0';
        s_col[i]    = COL_TERM_FG;
    }
    s_lines      = 0;
    s_input[0]   = '\0';
    s_input_len  = 0;
    s_cursor_vis = 1;
    s_blink_tick = 0;

    /* Banner */
    term_push("AuraOS Terminal v1.0", COL_TERM_SYS);
    term_push("Type 'help' for commands. ESC to close.", COL_TERM_DIM);
    term_push_empty();

    full_redraw();

    /* ── Event loop ─────────────────────────────────────────────────────── */
    int running = 1;
    while (running) {
        s_blink_tick++;

        /* Blink cursor */
        if (s_blink_tick >= 120000) {
            s_blink_tick = 0;
            s_cursor_vis = !s_cursor_vis;
            draw_content();
        }

        int key = kb_getkey_nowait();
        if (!key) continue;

        if (key == KEY_ESC) {
            running = 0;
            break;
        }

        if (key == KEY_ENTER) {
            s_input[s_input_len] = '\0';
            execute(s_input);
            /* Ensure we don't overflow visible area */
            while (s_lines >= MAX_LINES - 1) term_scroll();
            s_input[0]  = '\0';
            s_input_len = 0;
            draw_content();
            continue;
        }

        if (key == KEY_BACKSPACE) {
            if (s_input_len > 0) {
                s_input_len--;
                s_input[s_input_len] = '\0';
                draw_content();
            }
            continue;
        }

        /* Printable character */
        if (key >= 0x20 && key < 0x7F) {
            if (s_input_len < MAX_INPUT) {
                s_input[s_input_len++] = (char)key;
                s_input[s_input_len]   = '\0';
                draw_content();
            }
            continue;
        }
    }
}

/* ── Legacy full-screen shell ─────────────────────────────────────────────*/
void shell_run(void) {
    shell_run_window(0, 0, 1024, 768);
}
