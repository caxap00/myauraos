# =============================================================================
# AuraOS Makefile — MSYS2 MINGW64, gcc -m32
#
# Dependencies:
#   pacman -S nasm
#   pacman -S mingw-w64-x86_64-qemu  (or QEMU for Windows from qemu.org)
#
# Folder layout:
#   kernel/core/     — kernel entry, ISR stubs, main kernel
#   kernel/drivers/  — VGA, keyboard, mouse, PIC, IDT, RTC, GFX, ATA
#   kernel/fs/       — AuraFS filesystem
#   kernel/ui/       — desktop, taskbar, shell (UI layer)
#   kernel/lib/      — types, font, icons, string, settings
# =============================================================================

ASM     := nasm
CC      := gcc
LD      := ld
OBJCOPY := objcopy
QEMU    := /c/Program\ Files/qemu/qemu-system-i386

# Ensure temp dir is writable (MSYS2/Windows)
export TMP    := C:/Users/user/AppData/Local/Temp
export TEMP   := C:/Users/user/AppData/Local/Temp
export TMPDIR := C:/Users/user/AppData/Local/Temp

ASMFLAGS := -f win32

CFLAGS := \
    -m32                  \
    -ffreestanding        \
    -fno-stack-protector  \
    -fno-pic              \
    -fno-builtin          \
    -mno-sse              \
    -mno-sse2             \
    -mno-mmx              \
    -nostdlib             \
    -nostdinc             \
    -Wall                 \
    -Wextra               \
    -O2                   \
    -Ikernel/lib          \
    -Ikernel/core         \
    -Ikernel/drivers      \
    -Ikernel/fs           \
    -Ikernel/ui           \
    -Ikernel

LIBGCC32 := /c/msys64/mingw32/lib/gcc/i686-w64-mingw32/15.2.0/libgcc.a
LDFLAGS  := -m i386pe -T linker.ld -nostdlib

# Extra flags for doomgeneric sources: suppress warnings, add doom_src includes
# Undefine Windows macros set by MinGW so doom uses POSIX code paths
DOOM_CFLAGS := $(CFLAGS) \
    -std=gnu11 \
    -Ikernel/ui/doom_src \
    -DDOOMGENERIC_RESX=320 \
    -DDOOMGENERIC_RESY=200 \
    -U_WIN32 -U__WIN32 -U__WIN32__ -U__MINGW32__ -U__MINGW64__ \
    -w

BUILD := build

# ── Source files ──────────────────────────────────────────────────────────────
BOOT_SRC   := boot/boot.asm
KENTRY_SRC := kernel/core/kernel_entry.asm
ISR_SRC    := kernel/core/isr.asm

CSRCS := \
    kernel/core/kernel.c        \
    kernel/drivers/vga.c        \
    kernel/drivers/keyboard.c   \
    kernel/drivers/rtc.c        \
    kernel/drivers/pic.c        \
    kernel/drivers/idt.c        \
    kernel/drivers/mouse.c      \
    kernel/drivers/gfx.c        \
    kernel/drivers/ata.c        \
    kernel/drivers/pit.c        \
    kernel/drivers/net.c        \
    kernel/fs/fs.c              \
    kernel/lib/string.c         \
    kernel/lib/settings.c       \
    kernel/lib/icons.c          \
    kernel/lib/klibc.c          \
    kernel/ui/desktop.c         \
    kernel/ui/taskbar.c         \
    kernel/ui/shell.c           \
    kernel/ui/wallpaper.c       \
    kernel/ui/doom.c            \
    kernel/ui/doom_wad.c

# ── doomgeneric source files ──────────────────────────────────────────────────
DOOM_SRCS := \
    kernel/ui/doom_src/am_map.c           \
    kernel/ui/doom_src/d_event.c          \
    kernel/ui/doom_src/d_items.c          \
    kernel/ui/doom_src/d_iwad.c           \
    kernel/ui/doom_src/d_loop.c           \
    kernel/ui/doom_src/d_main.c           \
    kernel/ui/doom_src/d_mode.c           \
    kernel/ui/doom_src/d_net.c            \
    kernel/ui/doom_src/doomdef.c          \
    kernel/ui/doom_src/doomgeneric.c      \
    kernel/ui/doom_src/doomstat.c         \
    kernel/ui/doom_src/dstrings.c         \
    kernel/ui/doom_src/dummy.c            \
    kernel/ui/doom_src/f_finale.c         \
    kernel/ui/doom_src/f_wipe.c           \
    kernel/ui/doom_src/g_game.c           \
    kernel/ui/doom_src/hu_lib.c           \
    kernel/ui/doom_src/hu_stuff.c         \
    kernel/ui/doom_src/i_cdmus.c          \
    kernel/ui/doom_src/i_endoom.c         \
    kernel/ui/doom_src/i_input.c          \
    kernel/ui/doom_src/i_joystick.c       \
    kernel/ui/doom_src/i_scale.c          \
    kernel/ui/doom_src/i_sound.c          \
    kernel/ui/doom_src/i_system.c         \
    kernel/ui/doom_src/i_timer.c          \
    kernel/ui/doom_src/i_video.c          \
    kernel/ui/doom_src/info.c             \
    kernel/ui/doom_src/m_argv.c           \
    kernel/ui/doom_src/m_bbox.c           \
    kernel/ui/doom_src/m_cheat.c          \
    kernel/ui/doom_src/m_config.c         \
    kernel/ui/doom_src/m_controls.c       \
    kernel/ui/doom_src/m_fixed.c          \
    kernel/ui/doom_src/m_menu.c           \
    kernel/ui/doom_src/m_misc.c           \
    kernel/ui/doom_src/m_random.c         \
    kernel/ui/doom_src/memio.c            \
    kernel/ui/doom_src/p_ceilng.c         \
    kernel/ui/doom_src/p_doors.c          \
    kernel/ui/doom_src/p_enemy.c          \
    kernel/ui/doom_src/p_floor.c          \
    kernel/ui/doom_src/p_inter.c          \
    kernel/ui/doom_src/p_lights.c         \
    kernel/ui/doom_src/p_map.c            \
    kernel/ui/doom_src/p_maputl.c         \
    kernel/ui/doom_src/p_mobj.c           \
    kernel/ui/doom_src/p_plats.c          \
    kernel/ui/doom_src/p_pspr.c           \
    kernel/ui/doom_src/p_saveg.c          \
    kernel/ui/doom_src/p_setup.c          \
    kernel/ui/doom_src/p_sight.c          \
    kernel/ui/doom_src/p_spec.c           \
    kernel/ui/doom_src/p_switch.c         \
    kernel/ui/doom_src/p_telept.c         \
    kernel/ui/doom_src/p_tick.c           \
    kernel/ui/doom_src/p_user.c           \
    kernel/ui/doom_src/r_bsp.c            \
    kernel/ui/doom_src/r_data.c           \
    kernel/ui/doom_src/r_draw.c           \
    kernel/ui/doom_src/r_main.c           \
    kernel/ui/doom_src/r_plane.c          \
    kernel/ui/doom_src/r_segs.c           \
    kernel/ui/doom_src/r_sky.c            \
    kernel/ui/doom_src/r_things.c         \
    kernel/ui/doom_src/s_sound.c          \
    kernel/ui/doom_src/sha1.c             \
    kernel/ui/doom_src/sounds.c           \
    kernel/ui/doom_src/st_lib.c           \
    kernel/ui/doom_src/st_stuff.c         \
    kernel/ui/doom_src/statdump.c         \
    kernel/ui/doom_src/tables.c           \
    kernel/ui/doom_src/v_video.c          \
    kernel/ui/doom_src/w_checksum.c       \
    kernel/ui/doom_src/w_file.c           \
    kernel/ui/doom_src/w_file_stdc.c      \
    kernel/ui/doom_src/w_main.c           \
    kernel/ui/doom_src/w_wad.c            \
    kernel/ui/doom_src/wi_stuff.c         \
    kernel/ui/doom_src/z_zone.c           \
    kernel/ui/doom_src/doomgeneric_auraos.c

DOOM_OBJS := $(addprefix $(BUILD)/, $(notdir $(DOOM_SRCS:.c=.o)))

WALLPAPER1_SRC := kernel/assets/wallpapers/wallpaper1.png
WALLPAPER1_BIN := $(BUILD)/wallpaper1.bin
WALLPAPER2_SRC := kernel/assets/wallpapers/wallpaper2.png
WALLPAPER2_BIN := $(BUILD)/wallpaper2.bin

DOOM_WAD_SRC   := kernel/assets/games/DOOM.WAD

# ── Object files ──────────────────────────────────────────────────────────────
KENTRY_OBJ := $(BUILD)/kernel_entry.o
ISR_OBJ    := $(BUILD)/isr.o

# Flatten all .o to build/ directory regardless of source subdirectory
COBJS := $(addprefix $(BUILD)/, $(notdir $(CSRCS:.c=.o)))

KERNEL_OBJS := $(KENTRY_OBJ) $(ISR_OBJ) $(COBJS) $(DOOM_OBJS)

BOOT_BIN   := $(BUILD)/boot.bin
KERNEL_TMP := $(BUILD)/kernel.tmp
KERNEL_BIN := $(BUILD)/kernel.bin
IMG        := $(BUILD)/auraos.img

# Wallpapers: scale PNG → 512×364 raw RGB888 at build time
$(WALLPAPER1_BIN): $(WALLPAPER1_SRC) | $(BUILD)
	@echo "[WP  ] Converting wallpaper1 to 512x364 raw RGB..."
	@/c/Users/user/AppData/Local/Microsoft/WindowsApps/python.exe -c "\
from PIL import Image; \
img = Image.open('$(WALLPAPER1_SRC)').resize((512,364), Image.LANCZOS).convert('RGB'); \
open('$@','wb').write(img.tobytes())"

$(WALLPAPER2_BIN): $(WALLPAPER2_SRC) | $(BUILD)
	@echo "[WP  ] Converting wallpaper2 to 512x364 raw RGB..."
	@/c/Users/user/AppData/Local/Microsoft/WindowsApps/python.exe -c "\
from PIL import Image; \
img = Image.open('$(WALLPAPER2_SRC)').resize((512,364), Image.LANCZOS).convert('RGB'); \
open('$@','wb').write(img.tobytes())"

# =============================================================================
ISO        := $(BUILD)/auraos.iso
ISO_ROOT   := $(BUILD)/iso_root
GRUB_MKR   := grub-mkrescue

.PHONY: all iso run run-iso clean check-tools

all: $(ISO)
	@echo ""
	@echo "  Build complete: $(ISO)"
	@echo "  Run with: make run-iso"
	@echo ""

check-tools:
	@command -v $(ASM)  >/dev/null 2>&1 || { echo "ERROR: nasm not found."; exit 1; }
	@command -v $(CC)   >/dev/null 2>&1 || { echo "ERROR: gcc not found.";  exit 1; }
	@command -v $(QEMU) >/dev/null 2>&1 || { echo "WARNING: qemu not found."; }

$(BUILD):
	@mkdir -p $(BUILD)

# ── Bootloader ────────────────────────────────────────────────────────────────
$(BOOT_BIN): $(BOOT_SRC) | $(BUILD) check-tools
	@echo "[ASM ] $<"
	@$(ASM) -f bin -o $@ $<

# ── Kernel entry & ISR stubs ──────────────────────────────────────────────────
$(KENTRY_OBJ): $(KENTRY_SRC) | $(BUILD) check-tools
	@echo "[ASM ] $<"
	@$(ASM) $(ASMFLAGS) -o $@ $<

$(ISR_OBJ): $(ISR_SRC) | $(BUILD) check-tools
	@echo "[ASM ] $<"
	@$(ASM) $(ASMFLAGS) -o $@ $<

# ── C sources → objects (multi-directory pattern rules) ──────────────────────
$(BUILD)/%.o: kernel/core/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: kernel/drivers/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: kernel/fs/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: kernel/ui/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: kernel/lib/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/%.o: kernel/ui/doom_src/%.c | $(BUILD) check-tools
	@echo "[CC  ] $<"
	@$(CC) $(DOOM_CFLAGS) -c -o $@ $<

# ── Link → PE, then objcopy → flat binary ────────────────────────────────────
$(KERNEL_TMP): $(KERNEL_OBJS) linker.ld
	@echo "[LD  ] $@"
	@$(LD) $(LDFLAGS) -o $@ $(KERNEL_OBJS) $(LIBGCC32)

$(KERNEL_BIN): $(KERNEL_TMP)
	@echo "[BIN ] $@"
	@$(OBJCOPY) -O binary $< $@
	@echo "[SIZE] kernel: $$(wc -c < $@) bytes"

# ── Disk image: 64 MB HDD, bootloader at LBA 0, kernel at LBA 1 ──────────────
$(IMG): $(BOOT_BIN) $(KERNEL_BIN) $(WALLPAPER1_BIN) $(WALLPAPER2_BIN) $(DOOM_WAD_SRC)
	@echo "[IMG ] $@"
	@dd if=/dev/zero       of=$@  bs=1M   count=64       2>/dev/null
	@dd if=$(BOOT_BIN)     of=$@  bs=512  count=1    conv=notrunc 2>/dev/null
	@dd if=$(KERNEL_BIN)   of=$@  bs=512  seek=1     conv=notrunc 2>/dev/null
	@echo "[FS  ] AuraFS superblock at LBA 1024"
	@printf 'AURAFS01' | dd of=$@ bs=512 seek=1024 conv=notrunc 2>/dev/null
	@echo "[WP  ] Wallpaper 1 at LBA 1027"
	@dd if=$(WALLPAPER1_BIN) of=$@ bs=512 seek=1027 conv=notrunc 2>/dev/null
	@echo "[WP  ] Wallpaper 2 at LBA 2119"
	@dd if=$(WALLPAPER2_BIN) of=$@ bs=512 seek=2119 conv=notrunc 2>/dev/null
	@echo "[WAD ] DOOM.WAD at LBA 4096 (~12 MB)"
	@dd if=$(DOOM_WAD_SRC) of=$@ bs=512 seek=4096 conv=notrunc 2>/dev/null

run: $(IMG)
	@echo "[QEMU] Starting AuraOS from disk image..."
	$(QEMU) \
	    -drive file=$(IMG),format=raw,if=ide,index=0 \
	    -boot c \
	    -m 512M \
	    -vga std \
	    -nic user,model=rtl8139 \
	    -serial stdio

# ── ISO image (bootable on real PC via GRUB2 Multiboot1) ─────────────────────
# Install tools first: pacman -S grub xorriso
#
iso: $(ISO)
	@echo ""
	@echo "  ISO ready: $(ISO)"
	@echo "  Burn to USB: dd if=$(ISO) of=/dev/sdX bs=4M"
	@echo "  Or run:      make run-iso"
	@echo ""

$(ISO): $(KERNEL_BIN) $(WALLPAPER1_BIN) $(WALLPAPER2_BIN) $(DOOM_WAD_SRC)
	@echo "[ISO ] Building GRUB2 bootable ISO..."
	@command -v $(GRUB_MKR) >/dev/null 2>&1 || { \
	    echo ""; \
	    echo "ERROR: grub-mkrescue not found."; \
	    echo "Install with:  pacman -S grub xorriso"; \
	    echo ""; exit 1; }
	@rm -rf $(ISO_ROOT)
	@mkdir -p $(ISO_ROOT)/boot/grub
	@cp $(KERNEL_BIN)      $(ISO_ROOT)/boot/auraos.bin
	@cp $(WALLPAPER1_BIN)  $(ISO_ROOT)/boot/wallpaper1.bin
	@cp $(WALLPAPER2_BIN)  $(ISO_ROOT)/boot/wallpaper2.bin
	@cp $(DOOM_WAD_SRC)    $(ISO_ROOT)/boot/doom.wad
	@printf 'set default=0\nset timeout=3\n\nmenuentry "AuraOS" {\n    multiboot /boot/auraos.bin\n    module /boot/wallpaper1.bin wp1\n    module /boot/wallpaper2.bin wp2\n    module /boot/doom.wad doom\n    boot\n}\n' \
	    > $(ISO_ROOT)/boot/grub/grub.cfg
	@$(GRUB_MKR) -o $(ISO) $(ISO_ROOT) 2>/dev/null
	@echo "[ISO ] Done: $$(wc -c < $(ISO)) bytes"

run-iso: $(ISO)
	@echo "[QEMU] Starting AuraOS from ISO..."
	$(QEMU) \
	    -cdrom $(ISO) \
	    -boot d \
	    -m 512M \
	    -vga std \
	    -nic user,model=rtl8139 \
	    -serial stdio

clean:
	@rm -rf $(BUILD)
	@echo "Cleaned."
