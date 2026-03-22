#include "keyboard.h"
#include "pic.h"
#include "types.h"

#define KB_DATA   0x60
#define KB_STATUS 0x64
#define KB_READY  0x01      /* bit 0 of status = output buffer full */

/* Shift key scancodes (set 1) */
#define SC_LSHIFT_PRESS   0x2A
#define SC_RSHIFT_PRESS   0x36
#define SC_LSHIFT_RELEASE 0xAA
#define SC_RSHIFT_RELEASE 0xB6

/* Scancode set 1 → ASCII (unshifted) */
static const char sc_normal[128] = {
/*00*/ 0,   27,  '1', '2', '3', '4', '5', '6',
/*08*/ '7', '8', '9', '0', '-', '=', '\b', '\t',
/*10*/ 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',
/*18*/ 'o', 'p', '[', ']', '\n', 0,  'a', 's',
/*20*/ 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
/*28*/ '\'','`', 0,  '\\','z', 'x', 'c', 'v',
/*30*/ 'b', 'n', 'm', ',', '.', '/', 0,   '*',
/*38*/ 0,   ' ', 0,   0,   0,   0,   0,   0,
/*40..7F*/ 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
};

/* Scancode set 1 → ASCII (shifted) */
static const char sc_shifted[128] = {
/*00*/ 0,   27,  '!', '@', '#', '$', '%', '^',
/*08*/ '&', '*', '(', ')', '_', '+', '\b', '\t',
/*10*/ 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
/*18*/ 'O', 'P', '{', '}', '\n', 0,  'A', 'S',
/*20*/ 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
/*28*/ '"', '~', 0,   '|', 'Z', 'X', 'C', 'V',
/*30*/ 'B', 'N', 'M', '<', '>', '?', 0,   '*',
/*38*/ 0,   ' ', 0,   0,   0,   0,   0,   0,
/*40..7F*/ 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
           0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
};

/* ── Ring buffer ─────────────────────────────────────────────────────────── */
#define KB_BUF_SIZE 128

static volatile char    kb_buf[KB_BUF_SIZE];
static volatile int     kb_head = 0;
static volatile int     kb_tail = 0;
static volatile int     shift_held = 0;
static volatile uint8_t kb_key_state[128];  /* 1 = currently held */

/* ── Raw scancode ring buffer (for DOOM input) ──────────────────────────── */
#define RAW_BUF_SIZE 64
static volatile uint8_t raw_sc_buf[RAW_BUF_SIZE];
static volatile int     raw_sc_head = 0;
static volatile int     raw_sc_tail = 0;

/* ── Public API ─────────────────────────────────────────────────────────── */

void kb_init(void) {
    int i; for (i = 0; i < 128; i++) kb_key_state[i] = 0;
    shift_held = 0;
    kb_head    = 0;
    kb_tail    = 0;
    /* Flush any stale bytes sitting in the PS/2 output buffer */
    while (inb(KB_STATUS) & KB_READY)
        inb(KB_DATA);
}

/* Called from _isr_keyboard (interrupt context) */
void kb_irq_handler(void) {
    uint8_t sc = inb(KB_DATA);

    pic_eoi(1);

    /* Store in raw scancode ring buffer for DOOM input */
    {
        int next = (raw_sc_head + 1) % RAW_BUF_SIZE;
        if (next != raw_sc_tail) {
            raw_sc_buf[raw_sc_head] = sc;
            raw_sc_head = next;
        }
    }

    /* Track key state for kb_key_held() */
    if (sc & 0x80) {
        uint8_t make = sc & 0x7F;
        if (make < 128) kb_key_state[make] = 0;
    } else if (sc < 128) {
        kb_key_state[sc] = 1;
    }

    /* Track shift state */
    if (sc == SC_LSHIFT_PRESS || sc == SC_RSHIFT_PRESS) {
        shift_held = 1;
        return;
    }
    if (sc == SC_LSHIFT_RELEASE || sc == SC_RSHIFT_RELEASE) {
        shift_held = 0;
        return;
    }

    /* Ignore all other key-release events (bit 7 set) */
    if (sc & 0x80)
        return;

    if (sc >= 128)
        return;

    char c = shift_held ? sc_shifted[sc] : sc_normal[sc];
    if (!c)
        return;

    /* Add to ring buffer — silently drop if full */
    int next = (kb_head + 1) % KB_BUF_SIZE;
    if (next != kb_tail) {
        kb_buf[kb_head] = c;
        kb_head = next;
    }
}

int kb_has_char(void) {
    return kb_head != kb_tail;
}

int kb_getkey_nowait(void) {
    if (!kb_has_char()) return 0;
    return (int)(unsigned char)kb_getchar();
}

/* Spin-wait for a character then consume it from the ring buffer */
char kb_getchar(void) {
    while (!kb_has_char())
        ;
    char c = kb_buf[kb_tail];
    kb_tail = (kb_tail + 1) % KB_BUF_SIZE;
    return c;
}

int kb_key_held(uint8_t scancode) {
    return kb_key_state[scancode & 0x7F];
}

/* Pop one raw scancode from the ring buffer.
   Returns 0xFF if the buffer is empty. */
uint8_t kb_get_raw_scancode(void) {
    if (raw_sc_head == raw_sc_tail) return 0xFF;
    uint8_t sc = raw_sc_buf[raw_sc_tail];
    raw_sc_tail = (raw_sc_tail + 1) % RAW_BUF_SIZE;
    return sc;
}

/* Read a line without echo — graphical shell does its own rendering */
void kb_readline(char *buf, int maxlen) {
    int len = 0;
    while (1) {
        char c = kb_getchar();
        if (c == '\n' || c == '\r') break;
        if (c == '\b') { if (len > 0) len--; }
        else if (len < maxlen - 1) buf[len++] = c;
    }
    buf[len] = '\0';
}
