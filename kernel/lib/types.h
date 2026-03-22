#ifndef TYPES_H
#define TYPES_H

typedef signed   char      int8_t;
typedef signed   short     int16_t;
typedef signed   int       int32_t;
typedef signed   long long int64_t;
typedef unsigned char      uint8_t;
typedef unsigned short     uint16_t;
typedef unsigned int       uint32_t;
typedef unsigned long long uint64_t;
typedef unsigned int       size_t;

#define NULL  ((void*)0)
#define TRUE  1
#define FALSE 0

/* ── Port I/O ──────────────────────────────────────────────────────────────── */
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static inline void outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/* ── Legacy VBE params (bootloader writes here; used as fallback) ──────────── */
#define VBE_LFB_ADDR  (*(volatile uint32_t *)0x9000)
#define VBE_PITCH     (*(volatile uint32_t *)0x9004)
#define VBE_BPP       (*(volatile uint32_t *)0x9008)

/* ── Multiboot1 response magic ─────────────────────────────────────────────── */
#define MB1_RESPONSE  0x2BADB002u

/* ── Multiboot1 info structure (passed in EBX by GRUB) ─────────────────────── *
 * Only the fields we actually use are listed; the structure is accessed via    *
 * raw byte offsets to avoid compiler-generated padding surprises.              *
 *                                                                              *
 * Offset  Size  Field                                                           *
 *   0      4    flags                                                           *
 *   4      4    mem_lower (KB)                                                  *
 *   8      4    mem_upper (KB)                                                  *
 *  20      4    mods_count                                                      *
 *  24      4    mods_addr (pointer to array of mb1_mod_t)                       *
 *  84      8    framebuffer_addr (uint64_t)                                     *
 *  92      4    framebuffer_pitch                                               *
 *  96      4    framebuffer_width                                               *
 * 100      4    framebuffer_height                                              *
 * 104      1    framebuffer_bpp                                                 *
 * 105      1    framebuffer_type  (0=indexed 1=RGB 2=EGA)                       *
 * ─────────────────────────────────────────────────────────────────────────── */
#define MB1_FLAG_MODS        (1u <<  3)   /* mods_count/addr valid  */
#define MB1_FLAG_FRAMEBUF    (1u << 12)   /* framebuffer_* valid    */

/* mb1_mod_t: each entry in the modules array */
typedef struct {
    uint32_t mod_start;   /* physical start address of module data */
    uint32_t mod_end;     /* physical end address (exclusive)      */
    uint32_t string;      /* module command-line string (paddr)    */
    uint32_t reserved;
} __attribute__((packed)) mb1_mod_t;

/* Convenience: read framebuffer fields from raw MB1 info pointer */
static inline uint32_t mb1_fb_addr(uint32_t mb_ptr) {
    /* framebuffer_addr is uint64_t at offset 84; we only use low 32 bits */
    return *(uint32_t *)(mb_ptr + 84);
}
static inline uint32_t mb1_fb_pitch(uint32_t mb_ptr) {
    return *(uint32_t *)(mb_ptr + 92);
}
static inline uint32_t mb1_fb_width(uint32_t mb_ptr) {
    return *(uint32_t *)(mb_ptr + 96);
}
static inline uint32_t mb1_fb_height(uint32_t mb_ptr) {
    return *(uint32_t *)(mb_ptr + 100);
}
static inline uint8_t mb1_fb_bpp(uint32_t mb_ptr) {
    return *(uint8_t *)(mb_ptr + 104);
}

#endif
