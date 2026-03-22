#ifndef PIT_H
#define PIT_H

#include "types.h"

/* Initialise PIT channel 0 at ~1000 Hz (1 ms per tick). */
void     pit_init(void);

/* Called from IRQ0 handler (isr.asm / kernel_entry) every 1 ms. */
void     pit_irq_handler(void);

/* Return milliseconds since pit_init(). */
uint32_t pit_get_ticks(void);

/* Busy-wait for [ms] milliseconds. */
void     pit_sleep_ms(uint32_t ms);

#endif /* PIT_H */
