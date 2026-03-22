[BITS 32]
[GLOBAL _isr_keyboard]
[GLOBAL _isr_mouse]
[GLOBAL _isr_timer]
[EXTERN _kb_irq_handler]
[EXTERN _mouse_irq_handler]
[EXTERN _pit_irq_handler]

section .text

_isr_timer:
    pushad
    call _pit_irq_handler
    ; Send EOI to master PIC (IRQ0 is on master only)
    mov  al, 0x20
    out  0x20, al
    popad
    iret

_isr_keyboard:
    pushad
    call _kb_irq_handler
    popad
    iret

_isr_mouse:
    pushad
    call _mouse_irq_handler
    popad
    iret
