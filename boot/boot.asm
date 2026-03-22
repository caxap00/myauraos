; =============================================================================
; AuraOS Bootloader — 16-bit Real Mode MBR
; * Loads at 0x7C00
; * Reads kernel from HDD LBA 1..1023 (1023 sectors = 511.5 KB) to 0x10000
; * Sets VESA VBE mode 0x118 (1024x768x24bpp) with Linear Frame Buffer
; * Stores VBE params at 0x9000 for kernel
; * Enables A20, loads GDT, enters 32-bit protected mode, jumps to 0x10000
; =============================================================================

[BITS 16]
[ORG 0x7C00]

start:
    cli
    xor  ax, ax
    mov  ds, ax
    mov  es, ax
    mov  ss, ax
    mov  sp, 0x7C00
    mov  [boot_drive], dl       ; BIOS stores boot drive in DL

    ; Print loading message
    mov  si, msg_loading
    call print16

    ; ── Load kernel via INT 13h Extended Read (LBA) ──────────────────────────
    ; Kernel is up to 512 KB (1024 sectors). Read in chunks of 64 sectors
    ; because some BIOSes limit per-call sector count.
    ; Destination: physical 0x10000 (segment 0x1000, offset 0).

    ; dap_count, dap_lba_lo, dap_dest_seg are initialised in the DAP data.
    ; No need to reinitialise them here; the loop updates them each iteration.

    ; cx = total sectors remaining (1024 = enough for 512 KB)
    mov  cx, 1024

.load_loop:
    test cx, cx
    jz   .load_done

    ; count = min(cx, 64)
    mov  ax, cx
    cmp  ax, 64
    jbe  .use_ax
    mov  ax, 64
.use_ax:
    mov  [dap_count], ax

    ; Issue extended read
    mov  si, dap
    mov  ah, 0x42
    mov  dl, [boot_drive]
    int  0x13
    jc   disk_error

    ; Advance by 'count' sectors
    mov  ax, [dap_count]           ; reload count (ax safe after int 0x13)
    sub  cx, ax

    ; LBA += count
    movzx eax, ax
    add  [dap_lba_lo], eax

    ; segment += count * 32  (each sector = 512 bytes = 32 paragraphs)
    shl  eax, 5                    ; eax = count * 32
    add  [dap_dest_seg], ax

    jmp  .load_loop
.load_done:

    ; ── VESA VBE: Set 1024×768×24bpp with Linear Frame Buffer ────────────────
    ; Step 1: Get mode info for mode 0x118 (1024x768x24bpp)
    mov  di, 0x7E00             ; safe scratch area (below boot sector)
    mov  cx, 0x0118
    mov  ax, 0x4F01             ; VBE Get Mode Information
    int  0x10
    cmp  ax, 0x004F
    jne  .vbe_fallback

    ; Sanity-check: XRes should be 1024 (XResolution at offset 18)
    cmp  word [di + 18], 1024
    jne  .vbe_fallback

    ; Step 2: Save LFB physical address (PhysBasePtr at offset 40)
    mov  eax, [di + 40]
    mov  [0x9000], eax          ; LFB base address → for kernel

    ; BytesPerScanLine at offset 16
    xor  eax, eax
    mov  ax,  [di + 16]
    mov  [0x9004], eax          ; pitch

    ; BitsPerPixel at offset 25
    xor  eax, eax
    mov  al,  [di + 25]
    mov  [0x9008], eax          ; bpp (expect 24)

    ; Step 3: Set the mode — bit 14 enables Linear Frame Buffer
    mov  bx, 0x4118             ; 0x0118 | 0x4000
    mov  ax, 0x4F02             ; VBE Set Mode
    int  0x10
    cmp  ax, 0x004F
    jne  .vbe_fallback
    jmp  .vbe_done

.vbe_fallback:
    ; Fall back to VGA Mode 13h (320x200x8bpp) — palette mode
    mov  ax, 0x0013
    int  0x10
    mov  dword [0x9000], 0x000A0000  ; framebuffer at 0xA0000
    mov  dword [0x9004], 320         ; pitch = 320 bytes/line
    mov  dword [0x9008], 8           ; 8 bpp

.vbe_done:

    ; ── Enable A20 ────────────────────────────────────────────────────────────
    mov  ax, 0x2401
    int  0x15
    jnc  .a20_done
    ; Fallback: Fast A20 via port 0x92
    in   al, 0x92
    or   al, 0x02
    and  al, 0xFE
    out  0x92, al
.a20_done:

    ; ── Load GDT and enter Protected Mode ────────────────────────────────────
    lgdt [gdt_descriptor]
    mov  eax, cr0
    or   eax, 0x1
    mov  cr0, eax
    jmp  0x08:pmode_entry       ; far jump flushes prefetch queue

; ── 16-bit helpers ───────────────────────────────────────────────────────────
disk_error:
    mov  si, msg_disk_err
    call print16
    cli
    hlt

print16:
    mov  ah, 0x0E
.loop:
    lodsb
    test al, al
    jz   .done
    int  0x10
    jmp  .loop
.done:
    ret

; =============================================================================
; 32-bit Protected Mode entry
; =============================================================================
[BITS 32]
pmode_entry:
    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax
    mov  ss, ax
    mov  esp, 0x9FC00           ; stack below EBDA
    jmp  0x10000                ; jump to kernel

; =============================================================================
; Data
; =============================================================================
boot_drive: db 0x80             ; default: first HDD (overwritten by BIOS DL)

; Disk Address Packet for INT 13h AH=0x42 (Extended Read)
; The load loop updates dap_count, dap_dest_off, dap_dest_seg, dap_lba_lo.
dap:
    db  0x10                    ; DAP size = 16 bytes
    db  0x00                    ; reserved
dap_count:
    dw  64                      ; sectors per chunk (updated by loop)
dap_dest_off:
    dw  0x0000                  ; destination offset (updated by loop)
dap_dest_seg:
    dw  0x1000                  ; destination segment (updated by loop)
dap_lba_lo:
    dd  1                       ; LBA low 32 bits (updated by loop)
dap_lba_hi:
    dd  0                       ; LBA high 32 bits

; Global Descriptor Table — flat 4 GB model
gdt_start:
    dq 0x0000000000000000       ; 00: null descriptor

    ; 08: Code segment — base=0, limit=4 GB, 32-bit, exec/read, ring 0
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 0x9A                     ; present, ring0, code, exec/read
    db 0xCF                     ; G=1 (4KB), D/B=1 (32-bit), limit[19:16]=0xF
    db 0x00

    ; 10: Data segment — base=0, limit=4 GB, 32-bit, read/write, ring 0
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 0x92                     ; present, ring0, data, read/write
    db 0xCF
    db 0x00
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

msg_loading:  db 'AuraOS loading...', 13, 10, 0
msg_disk_err: db 'Disk read error!', 13, 10, 0

; Boot sector signature
times 510 - ($ - $$) db 0
dw 0xAA55
