#ifndef SHELL_H
#define SHELL_H
#include "types.h"

/* Terminal window for use inside desktop */
void shell_run_window(int win_x, int win_y, int win_w, int win_h);
void shell_run(void);   /* legacy: full-screen terminal fallback */

#endif
