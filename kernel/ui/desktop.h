#ifndef DESKTOP_H
#define DESKTOP_H
#include "types.h"

void desktop_init(void);
void desktop_draw(void);                 /* draw background + icons */
void desktop_handle_click(int x, int y);/* dispatch click to icons */
void desktop_run(void);                  /* main event loop */

#endif
