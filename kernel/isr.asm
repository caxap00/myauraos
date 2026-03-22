[BITS 32]
[GLOBAL _isr_keyboard]
[GLOBAL _isr_mouse]
[EXTERN _kb_irq_handler]
[EXTERN _mouse_irq_handler]

section .text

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
