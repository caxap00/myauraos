#ifndef MOUSE_H
#define MOUSE_H

#include "types.h"

typedef struct {
    volatile int x;
    volatile int y;
    volatile int left;
    volatile int right;
    volatile int moved;
} mouse_state_t;

extern volatile mouse_state_t mouse_state;

void mouse_init(void);
void mouse_irq_handler(void);

#endif
