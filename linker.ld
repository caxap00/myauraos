/*
 * AuraOS Linker Script — MinGW ld (i386pe), output: flat binary
 */

ENTRY(_kernel_entry)

SECTIONS
{
    . = 0x10000;

    .text : {
        build/kernel_entry.o (.text)    /* entry point FIRST */
        *(.text)
        *(.text.*)
    }

    .rdata : {
        *(.rdata)
        *(.rdata.*)
    }

    .data : {
        *(.data)
        *(.data.*)
    }

    .bss : {
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.pdata*)
        *(.xdata*)
        *(.idata*)
        *(.CRT*)
    }
}
