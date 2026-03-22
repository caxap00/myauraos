#include "types.h"
#include "keyboard.h"
#include "pic.h"
#include "idt.h"
#include "pit.h"
#include "mouse.h"
#include "settings.h"
#include "ata.h"
#include "fs.h"
#include "gfx.h"
#include "desktop.h"
#include "net.h"
#include "wallpaper.h"
#include "doom_wad.h"

/* Exported from kernel_entry.asm */
extern uint32_t mb1_magic;
extern uint32_t mb1_info_ptr;

/* ── Parse Multiboot1 modules, set wallpaper/WAD data pointers ─────────────── */
static void parse_mb1_modules(uint32_t mb_ptr) {
    uint32_t flags = *(uint32_t *)mb_ptr;
    if (!(flags & MB1_FLAG_MODS)) return;

    uint32_t mods_count = *(uint32_t *)(mb_ptr + 20);
    uint32_t mods_addr  = *(uint32_t *)(mb_ptr + 24);
    if (!mods_count || !mods_addr) return;

    mb1_mod_t *mods = (mb1_mod_t *)mods_addr;
    uint32_t i;
    for (i = 0; i < mods_count && i < 8; i++) {
        uint32_t start = mods[i].mod_start;
        uint32_t end   = mods[i].mod_end;
        if (!start || end <= start) continue;

        /* Identify module by command-line string (if provided) or by order:
         *   module 0 → wallpaper1
         *   module 1 → wallpaper2
         *   module 2 → DOOM.WAD                                               */
        const char *cmd = (mods[i].string) ? (const char *)mods[i].string : "";

        /* Check for "wp1" or "wallpaper1" */
        int is_wp1 = (cmd[0]=='w' && cmd[1]=='p' && cmd[2]=='1') ||
                     (i == 0 && (end - start) < 600000u);
        int is_wp2 = (cmd[0]=='w' && cmd[1]=='p' && cmd[2]=='2') ||
                     (i == 1 && (end - start) < 600000u);
        int is_wad = (cmd[0]=='d' || cmd[0]=='D') ||
                     ((end - start) > 4000000u);

        if (is_wad) {
            wad_set_memory_ptr((const uint8_t *)start, end - start);
        } else if (is_wp1 || (i == 0)) {
            wallpaper_set_memory_ptr(0, (const uint8_t *)start);
        } else if (is_wp2 || (i == 1)) {
            wallpaper_set_memory_ptr(1, (const uint8_t *)start);
        }
    }
}

void kernel_main(void) {
    uint32_t lfb = 0, pitch = 0, bpp = 24;

    /* ── Detect boot mode and get framebuffer params ───────────────────────── */
    if (mb1_magic == MB1_RESPONSE && mb1_info_ptr != 0) {
        uint32_t flags = *(uint32_t *)mb1_info_ptr;

        if (flags & MB1_FLAG_FRAMEBUF) {
            lfb   = mb1_fb_addr(mb1_info_ptr);
            pitch = mb1_fb_pitch(mb1_info_ptr);
            bpp   = mb1_fb_bpp(mb1_info_ptr);
            if (!bpp) bpp = 32;
        }

        /* Parse module list for wallpaper + DOOM WAD data */
        parse_mb1_modules(mb1_info_ptr);
    }

    /* gfx_init: if lfb==0, falls back to legacy 0x9000 VBE params */
    gfx_init(lfb, pitch, bpp);

    pic_init();
    idt_init();
    pit_init();
    mouse_init();
    kb_init();
    settings_init();
    ata_init();
    fs_init();

    /* Network stack: detect NIC, run DHCP */
    net_init();

    desktop_init();
    desktop_run();
    for (;;) __asm__ volatile("cli; hlt");
}
