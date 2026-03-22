#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

#define KEY_ESC        27
#define KEY_ENTER      '\n'
#define KEY_BACKSPACE  '\b'

/* Raw scancodes for held-key detection (used by doom) */
#define SC_ESC  0x01
#define SC_W    0x11
#define SC_A    0x1E
#define SC_S    0x1F
#define SC_D    0x20

void    kb_init(void);
char    kb_getchar(void);
int     kb_getkey_nowait(void);
void    kb_readline(char *buf, int maxlen);
int     kb_has_char(void);
void    kb_irq_handler(void);
int     kb_key_held(uint8_t scancode);    /* 1 if key is currently held */
uint8_t kb_get_raw_scancode(void);        /* pop raw scancode; 0xFF if empty */

#endif
