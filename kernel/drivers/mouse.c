#include "mouse.h"
#include "pic.h"
#include "types.h"

#define MOUSE_DATA   0x60
#define MOUSE_STATUS 0x64
#define MOUSE_CMD    0x64

volatile mouse_state_t mouse_state;

/* ── Low-level PS/2 helpers ─────────────────────────────────────────────── */

static void mouse_wait_send(void) {
    /* Wait until input buffer is empty (bit 1 = 0) */
    int timeout = 100000;
    while ((inb(MOUSE_STATUS) & 0x02) && timeout--)
        ;
}

static void mouse_wait_recv(void) {
    /* Wait until output buffer has data (bit 0 = 1) */
    int timeout = 100000;
    while (!(inb(MOUSE_STATUS) & 0x01) && timeout--)
        ;
}

static void mouse_write(uint8_t data) {
    mouse_wait_send();
    outb(MOUSE_CMD,  0xD4);   /* tell controller: next byte → mouse */
    mouse_wait_send();
    outb(MOUSE_DATA, data);
}

static uint8_t mouse_read(void) {
    mouse_wait_recv();
    return inb(MOUSE_DATA);
}

/* ── Initialisation ─────────────────────────────────────────────────────── */

void mouse_init(void) {
    /* Enable auxiliary device */
    mouse_wait_send();
    outb(MOUSE_CMD, 0xA8);

    /* Read current command byte, set bit 1 (enable mouse IRQ12) */
    mouse_wait_send();
    outb(MOUSE_CMD, 0x20);          /* read command byte */
    mouse_wait_recv();
    uint8_t status = inb(MOUSE_DATA);
    status |= 0x02;                 /* enable mouse IRQ (bit 1) */
    status &= ~0x20;                /* clear "mouse clock disable" bit */
    mouse_wait_send();
    outb(MOUSE_CMD, 0x60);          /* write command byte */
    mouse_wait_send();
    outb(MOUSE_DATA, status);

    /* Set default parameters */
    mouse_write(0xF6);
    mouse_read();   /* ACK */

    /* Enable data reporting */
    mouse_write(0xF4);
    mouse_read();   /* ACK */

    /* Start cursor in the centre of the screen (1024x768) */
    mouse_state.x     = 512;
    mouse_state.y     = 384;
    mouse_state.left  = 0;
    mouse_state.right = 0;
    mouse_state.moved = 0;
}

/* ── IRQ12 handler — accumulate 3-byte PS/2 packet ─────────────────────── */

static uint8_t mouse_packet[3];
static int     mouse_byte = 0;

void mouse_irq_handler(void) {
    uint8_t data = inb(MOUSE_DATA);

    if (mouse_byte == 0) {
        /* byte 0: bit 3 must be set for a valid packet start */
        if (!(data & 0x08)) {
            /* out-of-sync — discard and wait for next valid byte 0 */
            pic_eoi(12);
            return;
        }
    }

    mouse_packet[mouse_byte++] = data;

    if (mouse_byte == 3) {
        mouse_byte = 0;

        uint8_t flags = mouse_packet[0];
        int8_t  dx    = (int8_t)mouse_packet[1];
        int8_t  dy    = (int8_t)mouse_packet[2];

        /* Y axis is inverted in PS/2 relative to screen coordinates */
        int new_x = mouse_state.x + (int)dx;
        int new_y = mouse_state.y - (int)dy;   /* subtract to invert Y */

        /* Clamp to screen bounds (VBE 1024x768) */
        if (new_x < 0)    new_x = 0;
        if (new_x > 1023) new_x = 1023;
        if (new_y < 0)    new_y = 0;
        if (new_y > 767)  new_y = 767;

        if (new_x != mouse_state.x || new_y != mouse_state.y)
            mouse_state.moved = 1;

        mouse_state.x     = new_x;
        mouse_state.y     = new_y;
        mouse_state.left  = (flags & 0x01) ? 1 : 0;
        mouse_state.right = (flags & 0x02) ? 1 : 0;
    }

    pic_eoi(12);
}
