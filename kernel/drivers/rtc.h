#ifndef RTC_H
#define RTC_H

#include "types.h"

/* Read current time from CMOS RTC.
   Returns raw UTC time; apply timezone offset separately.  */
void rtc_get(uint8_t *hour, uint8_t *min, uint8_t *sec);

#endif
