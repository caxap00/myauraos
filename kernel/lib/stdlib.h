#ifndef _STDLIB_H
#define _STDLIB_H

#include "types.h"

/* ── Memory allocation ───────────────────────────────────────────────────── */
void  *malloc(size_t size);
void  *calloc(size_t nmemb, size_t size);
void  *realloc(void *ptr, size_t size);
void   free(void *ptr);

/* ── Process control ─────────────────────────────────────────────────────── */
void   exit(int status);
void   abort(void);

/* ── Numeric conversions ─────────────────────────────────────────────────── */
int    atoi(const char *s);
long   atol(const char *s);
double atof(const char *s);
long   strtol(const char *s, char **endptr, int base);
unsigned long strtoul(const char *s, char **endptr, int base);
double strtod(const char *s, char **endptr);

/* ── Arithmetic ──────────────────────────────────────────────────────────── */
int    abs(int x);
long   labs(long x);

/* ── Sorting and searching ───────────────────────────────────────────────── */
void   qsort(void *base, size_t nmemb, size_t size,
             int (*cmp)(const void *, const void *));
void  *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
               int (*cmp)(const void *, const void *));

/* ── Random numbers ──────────────────────────────────────────────────────── */
int    rand(void);
void   srand(unsigned int seed);
#define RAND_MAX 32767

/* ── Environment ─────────────────────────────────────────────────────────── */
char  *getenv(const char *name);
int    system(const char *cmd);

/* ── Utility ─────────────────────────────────────────────────────────────── */
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1

#endif /* _STDLIB_H */
