; =============================================================================
; AuraOS Kernel Entry Point — 32-bit Protected Mode
; Формат: win32 COFF (для MinGW ld)
; В Win32 COFF символы C имеют префикс '_':
;   kernel_entry (C) → _kernel_entry
;   kernel_main  (C) → _kernel_main
; =============================================================================

[BITS 32]
[GLOBAL _kernel_entry]
[EXTERN _kernel_main]

section .text

_kernel_entry:
    call _kernel_main
.hang:
    cli
    hlt
    jmp .hang
