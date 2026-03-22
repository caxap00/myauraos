#ifndef _ASSERT_H
#define _ASSERT_H
/* Bare-metal assert: just halt on failure */
static inline void _assert_fail(void) {
    __asm__ volatile ("cli\n\thlt");
    for(;;);
}
#define assert(x) do { if(!(x)) _assert_fail(); } while(0)
#endif
