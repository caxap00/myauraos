#ifndef IDT_H
#define IDT_H

#include "types.h"

/* A single IDT gate descriptor (8 bytes, packed) */
typedef struct __attribute__((packed)) {
    uint16_t offset_low;    /* bits 15:0  of handler address */
    uint16_t selector;      /* code segment selector         */
    uint8_t  zero;          /* must be 0                     */
    uint8_t  type_attr;     /* type + DPL + present bit      */
    uint16_t offset_high;   /* bits 31:16 of handler address */
} idt_entry_t;

/* IDTR — loaded with LIDT */
typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint32_t base;
} idt_ptr_t;

void idt_init(void);

#endif
