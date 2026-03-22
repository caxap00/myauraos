#include "rtc.h"
#include "types.h"

static uint8_t cmos_read(uint8_t reg) {
    outb(0x70, reg);
    return inb(0x71);
}

static uint8_t bcd2bin(uint8_t v) {
    return (v & 0x0F) + (v >> 4) * 10;
}

void rtc_get(uint8_t *h, uint8_t *m, uint8_t *s) {
    /* Ждём пока RTC не завершит обновление */
    while (cmos_read(0x0A) & 0x80);
    *s = bcd2bin(cmos_read(0x00));
    *m = bcd2bin(cmos_read(0x02));
    *h = bcd2bin(cmos_read(0x04));
}
