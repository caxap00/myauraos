; =============================================================================
; AuraOS Kernel Entry — Multiboot1 + legacy MBR compatible
;
; Binary layout (flat binary, loaded at 0x10000):
;   0x10000  _kernel_entry: JMP short over header (2 bytes) + 2 NOP pads
;   0x10004  mb1_header: 44 bytes (magic + flags + checksum + address + video)
;   0x10030  _kernel_after_mb1: actual init code
;
; If GRUB loads via Multiboot1: EAX = 0x2BADB002, EBX = &mb1_info_t
; If legacy bootloader:         EAX = anything else, VBE params at 0x9000
; =============================================================================

[BITS 32]
[GLOBAL _kernel_entry]
[EXTERN _kernel_main]

; ── Multiboot1 constants ─────────────────────────────────────────────────────
MB1_MAGIC   equ 0x1BADB002
MB1_FLAGS   equ 0x00010007    ; bits: 0(align) 1(meminfo) 2(video) 16(addrfields)
MB1_CHECK   equ -(MB1_MAGIC + MB1_FLAGS)   ; NASM truncates to 32-bit: 0xE4514FF7
MB1_RESPONSE equ 0x2BADB002

; Physical addresses (flat binary loaded at 0x10000 by legacy bootloader;
; GRUB uses address fields below to load at the same location):
LOAD_BASE   equ 0x10000
HDR_ADDR    equ 0x10004       ; mb1_header is 4 bytes after LOAD_BASE
ENTRY_ADDR  equ 0x10000       ; GRUB entry = _kernel_entry (JMP over header)

section .text

_kernel_entry:
    jmp  short _kernel_after_mb1   ; EB 2E  (2 bytes)
    nop                             ; 90     — pad to 4-byte boundary
    nop                             ; 90

; ── Multiboot1 header (44 bytes, at offset 4 = physical 0x10004) ─────────────
mb1_header:
    dd  MB1_MAGIC
    dd  MB1_FLAGS
    dd  MB1_CHECK
    ; Address fields (valid when flags bit 16 set)
    dd  HDR_ADDR       ; header_addr  — physical address of this header
    dd  LOAD_BASE      ; load_addr    — start of binary in memory
    dd  0              ; load_end_addr — 0 = load whole file
    dd  0              ; bss_end_addr  — 0 = no extra BSS zeroing
    dd  ENTRY_ADDR     ; entry_addr   — where GRUB will jump
    ; Video mode request (valid when flags bit 2 set)
    dd  0              ; mode_type  0 = linear graphics
    dd  1024           ; width
    dd  768            ; height
    dd  32             ; depth (prefer 32bpp; kernel handles 24 too)

; ── Actual kernel initialisation code (at physical 0x10030) ──────────────────
_kernel_after_mb1:
    ; EAX = MB1_RESPONSE (0x2BADB002) when booted via Multiboot1
    ; EBX = pointer to Multiboot1 info structure
    mov  [_mb1_magic],    eax
    mov  [_mb1_info_ptr], ebx

    ; Set up stack below EBDA (safe for both legacy and Multiboot1 boots)
    mov  esp, 0x9FC00

    call _kernel_main

.hang:
    cli
    hlt
    jmp  .hang

; ── Exported globals (read by kernel.c) ──────────────────────────────────────
section .data
[GLOBAL _mb1_magic]
[GLOBAL _mb1_info_ptr]
_mb1_magic:    dd 0
_mb1_info_ptr: dd 0
