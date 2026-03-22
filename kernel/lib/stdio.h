#ifndef _STDIO_H
#define _STDIO_H

#include "types.h"
#include "stdarg.h"

/* ── FILE type backed by ATA WAD reads ──────────────────────────────────── */
typedef struct {
    uint32_t pos;    /* current byte position within the file */
    uint32_t size;   /* file size in bytes                     */
    int      valid;  /* 1 if this slot is open                 */
} FILE;

#define EOF     (-1)
#define SEEK_SET  0
#define SEEK_CUR  1
#define SEEK_END  2

#define BUFSIZ    512

/* Standard streams (bare-metal stubs – writes go nowhere visible) */
extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

/* ── File I/O ────────────────────────────────────────────────────────────── */
FILE   *fopen(const char *path, const char *mode);
int     fclose(FILE *fp);
size_t  fread(void *buf, size_t size, size_t count, FILE *fp);
size_t  fwrite(const void *buf, size_t size, size_t count, FILE *fp);
int     fseek(FILE *fp, long offset, int whence);
long    ftell(FILE *fp);
int     feof(FILE *fp);
void    rewind(FILE *fp);
int     fflush(FILE *fp);

/* ── Formatted output ────────────────────────────────────────────────────── */
int     vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
int     vsprintf(char *buf, const char *fmt, va_list ap);
int     snprintf(char *buf, size_t size, const char *fmt, ...);
int     sprintf(char *buf, const char *fmt, ...);
int     vfprintf(FILE *fp, const char *fmt, va_list ap);
int     fprintf(FILE *fp, const char *fmt, ...);
int     printf(const char *fmt, ...);

/* ── Formatted input ─────────────────────────────────────────────────────── */
int     sscanf(const char *buf, const char *fmt, ...);

/* ── Character I/O stubs ─────────────────────────────────────────────────── */
int     putchar(int c);
int     puts(const char *s);
int     fputs(const char *s, FILE *fp);
int     fgetc(FILE *fp);
int     fputc(int c, FILE *fp);
int     getchar(void);

/* M_snprintf/M_vsnprintf/M_FileLength are declared in m_misc.h (doom) */

/* ── File path utilities ─────────────────────────────────────────────────── */
int     remove(const char *path);
int     rename(const char *old, const char *newname);

#endif /* _STDIO_H */
