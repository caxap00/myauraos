#include "idt.h"
#include "types.h"

/* The IDT: 256 descriptors */
static idt_entry_t idt[256];

static idt_ptr_t idt_ptr;

/*
 * Win32 COFF convention: C compiler mangles foo → _foo.
 * These ASM stubs are declared _isr_keyboard / _isr_mouse in isr.asm,
 * so here we declare the un-underscored names and the linker resolves them.
 */
extern void isr_timer(void);
extern void isr_keyboard(void);
extern void isr_mouse(void);

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    idt[num].offset_low  = (uint16_t)(base & 0xFFFF);
    idt[num].offset_high = (uint16_t)((base >> 16) & 0xFFFF);
    idt[num].selector    = sel;
    idt[num].zero        = 0;
    idt[num].type_attr   = flags;
}

void idt_init(void) {
    /* Zero all entries */
    uint8_t *p = (uint8_t *)idt;
    for (int i = 0; i < (int)sizeof(idt); i++)
        p[i] = 0;

    /* Gate 0x20 → timer ISR (IRQ0 remapped to INT 0x20) */
    idt_set_gate(0x20, (uint32_t)isr_timer,    0x08, 0x8E);

    /* Gate 0x21 → keyboard ISR (IRQ1 remapped to INT 0x21) */
    idt_set_gate(0x21, (uint32_t)isr_keyboard, 0x08, 0x8E);

    /* Gate 0x2C → mouse ISR (IRQ12 remapped to INT 0x2C) */
    idt_set_gate(0x2C, (uint32_t)isr_mouse,    0x08, 0x8E);

    /* Load the IDTR */
    idt_ptr.limit = (uint16_t)(sizeof(idt) - 1);
    idt_ptr.base  = (uint32_t)idt;

    __asm__ volatile ("lidt %0" : : "m"(idt_ptr));

    /* Enable interrupts */
    __asm__ volatile ("sti");
}
