#ifndef _MATH_H
#define _MATH_H

/* x87 FPU-backed math functions for bare-metal i386 */

#define M_PI    3.14159265358979323846
#define M_PI_2  1.57079632679489661923
#define M_PI_4  0.78539816339744830962
#define M_E     2.71828182845904523536
#define M_SQRT2 1.41421356237309504880
#define HUGE_VAL __builtin_huge_val()
#define NAN      __builtin_nanf("")

static inline double fabs(double x)
{
    double r;
    __asm__ volatile ("fabs" : "=t"(r) : "0"(x));
    return r;
}

static inline float fabsf(float x)  { return (float)fabs(x); }

static inline double sqrt(double x)
{
    double r;
    __asm__ volatile ("fsqrt" : "=t"(r) : "0"(x));
    return r;
}

static inline float sqrtf(float x)  { return (float)sqrt(x); }

static inline double floor(double x)
{
    double r;
    unsigned short cw, cw2;
    __asm__ volatile ("fstcw %0" : "=m"(cw));
    cw2 = (cw & 0xF3FF) | 0x0400; /* round down */
    __asm__ volatile ("fldcw %0" : : "m"(cw2));
    __asm__ volatile ("frndint" : "=t"(r) : "0"(x));
    __asm__ volatile ("fldcw %0" : : "m"(cw));
    return r;
}

static inline float floorf(float x) { return (float)floor(x); }

static inline double ceil(double x)
{
    double r;
    unsigned short cw, cw2;
    __asm__ volatile ("fstcw %0" : "=m"(cw));
    cw2 = (cw & 0xF3FF) | 0x0800; /* round up */
    __asm__ volatile ("fldcw %0" : : "m"(cw2));
    __asm__ volatile ("frndint" : "=t"(r) : "0"(x));
    __asm__ volatile ("fldcw %0" : : "m"(cw));
    return r;
}

static inline float ceilf(float x)  { return (float)ceil(x); }

static inline double sin(double x)
{
    double r;
    __asm__ volatile ("fsin" : "=t"(r) : "0"(x));
    return r;
}

static inline double cos(double x)
{
    double r;
    __asm__ volatile ("fcos" : "=t"(r) : "0"(x));
    return r;
}

static inline float sinf(float x)  { return (float)sin(x); }
static inline float cosf(float x)  { return (float)cos(x); }

static inline double tan(double x)  { return sin(x) / cos(x); }
static inline float tanf(float x)   { return (float)tan(x); }

static inline double atan2(double y, double x)
{
    double r;
    __asm__ volatile ("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)");
    return r;
}

static inline float atan2f(float y, float x) { return (float)atan2(y, x); }

static inline double atan(double x)  { return atan2(x, 1.0); }
static inline float atanf(float x)   { return (float)atan(x); }

static inline double asin(double x)  { return atan2(x, sqrt(1.0 - x*x)); }
static inline double acos(double x)  { return atan2(sqrt(1.0 - x*x), x); }

static inline double pow(double base, double exp)
{
    /* base^exp = 2^(exp * log2(base)) */
    double r, t;
    if (base == 0.0) return 0.0;
    __asm__ volatile (
        "fldl2e\n\t"   /* log2(e) */
        "fmulp\n\t"    /* exp * log2(base) — use fyl2x instead */
        : "=t"(t) : "0"(exp)
    );
    /* fallback: just use log/exp approximation */
    (void)t;
    /* Simple: base^exp via natural log */
    if (base < 0.0) return 0.0;
    {
        double lg2b, scaled;
        __asm__ volatile ("fyl2x" : "=t"(lg2b) : "0"(base), "u"(1.0) : "st(1)");
        scaled = lg2b * exp;
        __asm__ volatile (
            "fld %%st(0)\n\t"
            "frndint\n\t"
            "fsubr %%st(1), %%st(0)\n\t"
            "f2xm1\n\t"
            "fld1\n\t"
            "faddp\n\t"
            "fscale\n\t"
            "fstp %%st(1)"
            : "=t"(r) : "0"(scaled)
        );
        return r;
    }
}

static inline float powf(float b, float e) { return (float)pow(b, e); }

static inline double fmod(double x, double y)
{
    double r;
    __asm__ volatile (
        "1: fprem\n\t"
        "fnstsw %%ax\n\t"
        "testb $4, %%ah\n\t"
        "jnz 1b"
        : "=t"(r) : "0"(x), "u"(y) : "ax", "st(1)"
    );
    return r;
}

static inline float fmodf(float x, float y) { return (float)fmod(x, y); }

static inline double log(double x)
{
    double r;
    __asm__ volatile ("fldln2\n\t fyl2x" : "=t"(r) : "0"(x) : "st(1)");
    return r;
}

static inline double log2(double x)
{
    double r;
    __asm__ volatile ("fld1\n\t fyl2x" : "=t"(r) : "0"(x) : "st(1)");
    return r;
}

static inline double exp(double x)
{
    double r;
    __asm__ volatile (
        "fldl2e\n\t"
        "fmulp\n\t"
        "fld %%st(0)\n\t"
        "frndint\n\t"
        "fsubr %%st(1), %%st(0)\n\t"
        "f2xm1\n\t"
        "fld1\n\t"
        "faddp\n\t"
        "fscale\n\t"
        "fstp %%st(1)"
        : "=t"(r) : "0"(x)
    );
    return r;
}

static inline int isnan(double x)   { return x != x; }
static inline int isinf(double x)   { return x == HUGE_VAL || x == -HUGE_VAL; }
static inline int isfinite(double x){ return !isnan(x) && !isinf(x); }

#endif /* _MATH_H */
