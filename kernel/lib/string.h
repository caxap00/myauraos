#ifndef STRING_H
#define STRING_H
#include "types.h"

/* ── AuraOS-prefixed internal functions ───────────────────────────────────── */
int     k_strlen(const char *s);
int     k_strcmp(const char *a, const char *b);
int     k_strncmp(const char *a, const char *b, int n);
void    k_strcpy(char *dst, const char *src);
void    k_strncpy(char *dst, const char *src, int n);
char   *k_strchr(const char *s, char c);
void    k_memset(void *dst, uint8_t val, size_t n);
void    k_memcpy(void *dst, const void *src, size_t n);
int     k_memcmp(const void *a, const void *b, size_t n);
void    k_itoa(uint32_t n, char *buf);       /* decimal */
void    k_itoa_hex(uint32_t n, char *buf);   /* hex, no prefix */
void    k_cat(char *dst, const char *src);

/* ── Standard C string/memory interface (implemented in klibc.c) ─────────── */
void   *memset(void *s, int c, size_t n);
void   *memcpy(void *dst, const void *src, size_t n);
void   *memmove(void *dst, const void *src, size_t n);
int     memcmp(const void *a, const void *b, size_t n);
void   *memchr(const void *s, int c, size_t n);

size_t  strlen(const char *s);
int     strcmp(const char *a, const char *b);
int     strncmp(const char *a, const char *b, size_t n);
char   *strcpy(char *dst, const char *src);
char   *strncpy(char *dst, const char *src, size_t n);
char   *strcat(char *dst, const char *src);
char   *strncat(char *dst, const char *src, size_t n);
char   *strchr(const char *s, int c);
char   *strrchr(const char *s, int c);
char   *strstr(const char *haystack, const char *needle);
char   *strtok(char *str, const char *delim);
char   *strdup(const char *s);
size_t  strspn(const char *s, const char *accept);
size_t  strcspn(const char *s, const char *reject);
char   *strpbrk(const char *s, const char *accept);
int     strcasecmp(const char *a, const char *b);
int     strncasecmp(const char *a, const char *b, size_t n);
/* Windows/MSVC compatibility aliases */
#define stricmp  strcasecmp
#define strnicmp strncasecmp

#endif /* STRING_H */
