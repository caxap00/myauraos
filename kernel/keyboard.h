#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

void kb_init(void);
char kb_getchar(void);
void kb_readline(char *buf, int maxlen);
int  kb_has_char(void);
void kb_irq_handler(void);

#endif
