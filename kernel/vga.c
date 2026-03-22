#include "vga.h"
#include "types.h"

#define VGA_WIDTH   80
#define VGA_HEIGHT  25
#define VGA_BUFFER  ((volatile uint16_t *)0xB8000)
#define VGA_CTRL    0x3D4
#define VGA_DATA    0x3D5

static int     vga_row;
static int     vga_col;
static uint8_t vga_color;

/* Write a single cell to the VGA buffer */
static inline void vga_write_cell(int row, int col, char c, uint8_t color) {
    VGA_BUFFER[row * VGA_WIDTH + col] = (uint16_t)c | ((uint16_t)color << 8);
}

/* Update hardware cursor position */
static void vga_update_cursor(void) {
    uint16_t pos = vga_row * VGA_WIDTH + vga_col;
    outb(VGA_CTRL, 0x0F);
    outb(VGA_DATA, (uint8_t)(pos & 0xFF));
    outb(VGA_CTRL, 0x0E);
    outb(VGA_DATA, (uint8_t)(pos >> 8));
}

/* Scroll screen up by one line */
static void vga_scroll(void) {
    /* Move all rows up by 1 */
    for (int r = 0; r < VGA_HEIGHT - 1; r++)
        for (int c = 0; c < VGA_WIDTH; c++)
            VGA_BUFFER[r * VGA_WIDTH + c] = VGA_BUFFER[(r + 1) * VGA_WIDTH + c];

    /* Clear last row */
    for (int c = 0; c < VGA_WIDTH; c++)
        vga_write_cell(VGA_HEIGHT - 1, c, ' ', vga_color);

    vga_row = VGA_HEIGHT - 1;
}

void vga_init(void) {
    vga_row   = 0;
    vga_col   = 0;
    vga_color = VGA_DEFAULT;
}

void vga_clear(void) {
    for (int r = 0; r < VGA_HEIGHT; r++)
        for (int c = 0; c < VGA_WIDTH; c++)
            vga_write_cell(r, c, ' ', vga_color);
    vga_row = 0;
    vga_col = 0;
    vga_update_cursor();
}

void vga_set_color(uint8_t color) {
    vga_color = color;
}

void vga_putchar(char ch) {
    if (ch == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (ch == '\r') {
        vga_col = 0;
    } else if (ch == '\b') {
        if (vga_col > 0) {
            vga_col--;
            vga_write_cell(vga_row, vga_col, ' ', vga_color);
        }
    } else if (ch == '\t') {
        /* Tab = next multiple of 8 */
        vga_col = (vga_col + 8) & ~7;
        if (vga_col >= VGA_WIDTH) {
            vga_col = 0;
            vga_row++;
        }
    } else {
        vga_write_cell(vga_row, vga_col, ch, vga_color);
        vga_col++;
        if (vga_col >= VGA_WIDTH) {
            vga_col = 0;
            vga_row++;
        }
    }

    if (vga_row >= VGA_HEIGHT)
        vga_scroll();

    vga_update_cursor();
}

void vga_puts(const char *s) {
    while (*s)
        vga_putchar(*s++);
}

void vga_puts_color(const char *s, uint8_t color) {
    uint8_t saved = vga_color;
    vga_color = color;
    vga_puts(s);
    vga_color = saved;
}

void vga_puthex(uint32_t n) {
    const char *hex = "0123456789ABCDEF";
    vga_putchar('0');
    vga_putchar('x');
    for (int i = 28; i >= 0; i -= 4)
        vga_putchar(hex[(n >> i) & 0xF]);
}

void vga_putdec(uint32_t n) {
    if (n == 0) { vga_putchar('0'); return; }
    char buf[10];
    int  i = 0;
    while (n) { buf[i++] = '0' + (n % 10); n /= 10; }
    while (i--) vga_putchar(buf[i]);
}

/* ── Позиционированный вывод ─────────────────────────────────────────────── */

void vga_write_at(int row, int col, char c, uint8_t color) {
    VGA_BUFFER[row * VGA_WIDTH + col] = (uint16_t)(unsigned char)c | ((uint16_t)color << 8);
}

void vga_str_at(int row, int col, const char *s, uint8_t color) {
    while (*s)
        vga_write_at(row, col++, *s++, color);
}

void vga_hline(int row, int col_start, int col_end, char c, uint8_t color) {
    for (int col = col_start; col <= col_end; col++)
        vga_write_at(row, col, c, color);
}

void vga_fill(int row_top, int row_bot, int col_left, int col_right, char c, uint8_t color) {
    for (int r = row_top; r <= row_bot; r++)
        for (int col = col_left; col <= col_right; col++)
            vga_write_at(r, col, c, color);
}

void vga_move_cursor(int row, int col) {
    uint16_t pos = (uint16_t)(row * VGA_WIDTH + col);
    outb(VGA_CTRL, 0x0F);
    outb(VGA_DATA, (uint8_t)(pos & 0xFF));
    outb(VGA_CTRL, 0x0E);
    outb(VGA_DATA, (uint8_t)(pos >> 8));
}

void vga_scroll_region(int row_top, int row_bot, int col_left, int col_right, uint8_t clear_color) {
    /* Сдвигаем строки вверх на 1 */
    for (int r = row_top; r < row_bot; r++)
        for (int c = col_left; c <= col_right; c++)
            VGA_BUFFER[r * VGA_WIDTH + c] = VGA_BUFFER[(r + 1) * VGA_WIDTH + c];
    /* Очищаем последнюю строку */
    for (int c = col_left; c <= col_right; c++)
        VGA_BUFFER[row_bot * VGA_WIDTH + c] = (uint16_t)' ' | ((uint16_t)clear_color << 8);
}
