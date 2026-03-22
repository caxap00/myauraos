#ifndef VGA_H
#define VGA_H

#include "types.h"

/* VGA colors (4-bit) */
#define VGA_BLACK         0
#define VGA_BLUE          1
#define VGA_GREEN         2
#define VGA_CYAN          3
#define VGA_RED           4
#define VGA_MAGENTA       5
#define VGA_BROWN         6
#define VGA_LIGHT_GREY    7
#define VGA_DARK_GREY     8
#define VGA_LIGHT_BLUE    9
#define VGA_LIGHT_GREEN   10
#define VGA_LIGHT_CYAN    11
#define VGA_LIGHT_RED     12
#define VGA_LIGHT_MAGENTA 13
#define VGA_YELLOW        14
#define VGA_WHITE         15

#define VGA_COLOR(fg, bg) (((bg) << 4) | ((fg) & 0x0F))
#define VGA_DEFAULT       VGA_COLOR(VGA_LIGHT_GREY, VGA_BLACK)

void vga_init(void);
void vga_clear(void);
void vga_set_color(uint8_t color);
void vga_putchar(char c);
void vga_puts(const char *s);
void vga_puts_color(const char *s, uint8_t color);
void vga_puthex(uint32_t n);
void vga_putdec(uint32_t n);

/* Позиционированный вывод (не меняет глобальный курсор) */
void vga_write_at(int row, int col, char c, uint8_t color);
void vga_str_at(int row, int col, const char *s, uint8_t color);
void vga_hline(int row, int col_start, int col_end, char c, uint8_t color);
void vga_fill(int row_top, int row_bot, int col_left, int col_right, char c, uint8_t color);

/* Явное управление аппаратным курсором */
void vga_move_cursor(int row, int col);

/* Прокрутка произвольной области */
void vga_scroll_region(int row_top, int row_bot, int col_left, int col_right, uint8_t clear_color);

#endif
