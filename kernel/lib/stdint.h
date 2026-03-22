#ifndef _STDINT_H
#define _STDINT_H

#include "types.h"

/* types.h already defines int8_t .. uint64_t and size_t */

typedef int8_t   int_least8_t;
typedef int16_t  int_least16_t;
typedef int32_t  int_least32_t;
typedef uint8_t  uint_least8_t;
typedef uint16_t uint_least16_t;
typedef uint32_t uint_least32_t;

typedef int32_t  intptr_t;
typedef uint32_t uintptr_t;
typedef int32_t  ptrdiff_t;

#define INT8_MIN   (-128)
#define INT16_MIN  (-32768)
#define INT32_MIN  (-2147483648)
#define INT8_MAX   127
#define INT16_MAX  32767
#define INT32_MAX  2147483647
#define UINT8_MAX  255u
#define UINT16_MAX 65535u
#define UINT32_MAX 4294967295u

#endif /* _STDINT_H */
