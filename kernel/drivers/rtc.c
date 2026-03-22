#include "rtc.h"
#include "types.h"

#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71

static uint8_t cmos_read(uint8_t reg) {
    outb(CMOS_ADDR, reg);
    return inb(CMOS_DATA);
}

static uint8_t bcd2bin(uint8_t bcd) {
    return (uint8_t)((bcd >> 4) * 10 + (bcd & 0x0F));
}

void rtc_get(uint8_t *hour, uint8_t *min, uint8_t *sec) {
    /* Wait until not in update cycle */
    while (cmos_read(0x0A) & 0x80) ;
    uint8_t s = cmos_read(0x00);
    uint8_t m = cmos_read(0x02);
    uint8_t h = cmos_read(0x04);
    uint8_t status_b = cmos_read(0x0B);
    if (!(status_b & 0x04)) {
        s = bcd2bin(s);
        m = bcd2bin(m);
        h = bcd2bin(h);
    }
    *sec  = s;
    *min  = m;
    *hour = h;
}
