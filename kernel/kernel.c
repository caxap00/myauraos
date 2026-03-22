#include "types.h"
#include "keyboard.h"
#include "pic.h"
#include "idt.h"
#include "mouse.h"
#include "shell.h"

void kernel_main(void) {
    /* Initialise PIC first — remaps IRQs and masks everything except
       IRQ1 (keyboard) and IRQ12 (mouse) before interrupts are enabled */
    pic_init();

    /* Load the IDT and enable interrupts (sti) */
    idt_init();

    /* Initialise PS/2 mouse driver */
    mouse_init();

    /* Flush keyboard buffer now that interrupts are configured */
    kb_init();

    /* Hand off to the graphical shell (gfx_init is called inside shell_run) */
    shell_run();

    /* Should never reach here */
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}
