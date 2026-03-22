#ifndef PIC_H
#define PIC_H

#include "types.h"

/* 8259 PIC I/O ports */
#define PIC1_CMD    0x20
#define PIC1_DATA   0x21
#define PIC2_CMD    0xA0
#define PIC2_DATA   0xA1

/* End-Of-Interrupt command */
#define PIC_EOI     0x20

void    pic_init(void);
void    pic_eoi(uint8_t irq);

#endif
