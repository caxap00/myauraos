#include "pit.h"
#include "types.h"
#include "pic.h"

/* ── 8253/8254 PIT ports ─────────────────────────────────────────────────── */
#define PIT_CH0   0x40   /* channel 0 data port */
#define PIT_CMD   0x43   /* mode/command register */

/* channel 0, access lobyte/hibyte, mode 3 (square wave), binary */
#define PIT_MODE_CMD  0x36

/* PIT base frequency */
#define PIT_FREQ  1193182u

/* Target: 1000 Hz → divisor = 1193 */
#define PIT_DIVISOR  1193u

/* ── Tick counter (ms) ───────────────────────────────────────────────────── */
static volatile uint32_t s_ticks = 0;

void pit_init(void)
{
    /* Program PIT channel 0 */
    outb(PIT_CMD, PIT_MODE_CMD);
    outb(PIT_CH0, (uint8_t)(PIT_DIVISOR & 0xFF));
    outb(PIT_CH0, (uint8_t)(PIT_DIVISOR >> 8));
}

void pit_irq_handler(void)
{
    s_ticks++;
    /* EOI sent by the caller (isr.asm) */
}

uint32_t pit_get_ticks(void)
{
    return s_ticks;
}

void pit_sleep_ms(uint32_t ms)
{
    uint32_t target = s_ticks + ms;
    while (s_ticks < target)
        __asm__ volatile ("hlt");  /* wait for next IRQ */
}
