#ifndef _UNISTD_H
#define _UNISTD_H
/* Stub: bare-metal has no POSIX unistd */
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
static inline int isatty(int fd) { (void)fd; return 0; }
#endif
