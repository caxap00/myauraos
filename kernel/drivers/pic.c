#include "pic.h"
#include "types.h"

/*
 * Initialise the 8259A dual-PIC:
 *   Master  PIC1: IRQ0-7  → INT 0x20-0x27
 *   Slave   PIC2: IRQ8-15 → INT 0x28-0x2F
 *
 * Mask all lines except:
 *   IRQ1  (keyboard) on master
 *   IRQ12 (PS/2 mouse) on slave
 *   IRQ2  (cascade)  on master must stay open so slave can reach CPU
 */
void pic_init(void) {
    /* ICW1: start initialisation, ICW4 needed */
    outb(PIC1_CMD,  0x11);
    outb(PIC2_CMD,  0x11);

    /* ICW2: vector offsets */
    outb(PIC1_DATA, 0x20);   /* IRQ0-7  → INT 0x20-0x27 */
    outb(PIC2_DATA, 0x28);   /* IRQ8-15 → INT 0x28-0x2F */

    /* ICW3: cascade wiring */
    outb(PIC1_DATA, 0x04);   /* master: slave on IRQ2 (bit2) */
    outb(PIC2_DATA, 0x02);   /* slave:  cascade identity = 2  */

    /* ICW4: 8086 mode */
    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);

    /*
     * OCW1 (interrupt mask):
     *   master mask = 0xF8  (11111000b) → enable IRQ0 (timer) + IRQ1 (keyboard) + IRQ2 (cascade)
     *   slave  mask = 0xEF  (11101111b) → enable IRQ12 (mouse)
     */
    outb(PIC1_DATA, 0xF8);
    outb(PIC2_DATA, 0xEF);
}

/*
 * Send End-Of-Interrupt.  For IRQs 8-15 (slave) we must notify both PICs.
 */
void pic_eoi(uint8_t irq) {
    if (irq >= 8)
        outb(PIC2_CMD, PIC_EOI);
    outb(PIC1_CMD, PIC_EOI);
}
