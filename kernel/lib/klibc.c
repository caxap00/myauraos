/*
 * klibc.c – Bare-metal C runtime for AuraOS doomgeneric port
 *
 * Provides: malloc/free/realloc/calloc, string functions, stdio FILE
 *           (FILE* backed by ATA WAD reads), printf/sprintf/vsnprintf,
 *           atoi/strtol/qsort/rand, errno.
 *
 * Bump-allocator pool: physical 0x1000000 – 0x2000000 (16 MB).
 * FILE*: any request for a doom-WAD filename maps to ATA LBA 4096.
 */

#include "types.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "stdarg.h"

/* ── Forward declarations of ATA/WAD functions ──────────────────────────── */
extern int  ata_read_sectors(uint32_t lba, uint8_t count, void *buf);

/* WAD is embedded at LBA 4096 in the 64-MB disk image */
#define WAD_DISK_LBA    4096u
#define WAD_DISK_BYTES  (WAD_DISK_LBA * 512u)
#define WAD_MAX_SIZE    (14u * 1024u * 1024u)  /* 14 MB upper bound */

/* ── errno ───────────────────────────────────────────────────────────────── */
int errno = 0;

/* ═══════════════════════════════════════════════════════════════════════════
 *  BUMP-ALLOCATOR  (16 MB at physical 0x1000000)
 * ═══════════════════════════════════════════════════════════════════════════ */
#define HEAP_BASE  0x1000000u
#define HEAP_SIZE  (16u * 1024u * 1024u)

/*
 * Each allocation has a 12-byte header:
 *   uint32_t magic   0xA110CA7E if allocated, 0xFEEEFEEE if freed
 *   uint32_t size    payload bytes (not including header)
 *   uint32_t pad     alignment padding to align payload to 8 bytes
 */
#define ALLOC_MAGIC  0xA110CA7Eu
#define FREE_MAGIC   0xFEEEFEEEu

typedef struct {
    uint32_t magic;
    uint32_t size;
    uint32_t _pad;
} alloc_hdr_t;

static uint8_t  *heap_next  = (uint8_t *)HEAP_BASE;
static uint32_t  heap_used  = 0;

void *malloc(size_t size)
{
    uint8_t     *p;
    alloc_hdr_t *h;

    if (size == 0) size = 1;
    /* 8-byte align size */
    size = (size + 7u) & ~7u;

    if (heap_used + sizeof(alloc_hdr_t) + size > HEAP_SIZE) {
        errno = 12; /* ENOMEM */
        return (void *)0;
    }

    p = heap_next;
    h = (alloc_hdr_t *)p;
    h->magic = ALLOC_MAGIC;
    h->size  = (uint32_t)size;
    h->_pad  = 0;

    heap_next += sizeof(alloc_hdr_t) + size;
    heap_used += sizeof(alloc_hdr_t) + size;

    return (void *)(p + sizeof(alloc_hdr_t));
}

void *calloc(size_t nmemb, size_t size)
{
    size_t total = nmemb * size;
    void  *p     = malloc(total);
    if (p) {
        uint8_t *b = (uint8_t *)p;
        size_t   i;
        for (i = 0; i < total; i++) b[i] = 0;
    }
    return p;
}

void free(void *ptr)
{
    alloc_hdr_t *h;
    if (!ptr) return;
    h = (alloc_hdr_t *)((uint8_t *)ptr - sizeof(alloc_hdr_t));
    if (h->magic == ALLOC_MAGIC)
        h->magic = FREE_MAGIC;
    /* bump allocator: we don't actually reclaim memory */
}

void *realloc(void *ptr, size_t size)
{
    alloc_hdr_t *h;
    void        *np;
    size_t       copy_sz;

    if (!ptr)       return malloc(size);
    if (size == 0) { free(ptr); return (void *)0; }

    h = (alloc_hdr_t *)((uint8_t *)ptr - sizeof(alloc_hdr_t));
    copy_sz = (h->size < size) ? h->size : size;

    np = malloc(size);
    if (np) {
        uint8_t *d = (uint8_t *)np;
        uint8_t *s = (uint8_t *)ptr;
        size_t   i;
        for (i = 0; i < copy_sz; i++) d[i] = s[i];
        free(ptr);
    }
    return np;
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  STRING FUNCTIONS
 * ═══════════════════════════════════════════════════════════════════════════ */

void *memset(void *s, int c, size_t n)
{
    uint8_t *p = (uint8_t *)s;
    size_t   i;
    for (i = 0; i < n; i++) p[i] = (uint8_t)c;
    return s;
}

void *memcpy(void *dst, const void *src, size_t n)
{
    uint8_t       *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t         i;
    for (i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
    uint8_t       *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t         i;
    if (d < s) {
        for (i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (i = n; i > 0; i--) d[i-1] = s[i-1];
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *p = (const uint8_t *)a;
    const uint8_t *q = (const uint8_t *)b;
    size_t i;
    for (i = 0; i < n; i++) {
        if (p[i] != q[i]) return (int)p[i] - (int)q[i];
    }
    return 0;
}

void *memchr(const void *s, int c, size_t n)
{
    const uint8_t *p = (const uint8_t *)s;
    size_t i;
    for (i = 0; i < n; i++) {
        if (p[i] == (uint8_t)c) return (void *)(p + i);
    }
    return (void *)0;
}

size_t strlen(const char *s)
{
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) return (unsigned char)a[i] - (unsigned char)b[i];
        if (!a[i]) return 0;
    }
    return 0;
}

char *strcpy(char *dst, const char *src)
{
    char *d = dst;
    while ((*d++ = *src++));
    return dst;
}

char *strncpy(char *dst, const char *src, size_t n)
{
    size_t i;
    for (i = 0; i < n && src[i]; i++) dst[i] = src[i];
    for (; i < n; i++) dst[i] = 0;
    return dst;
}

char *strcat(char *dst, const char *src)
{
    char *d = dst + strlen(dst);
    while ((*d++ = *src++));
    return dst;
}

char *strncat(char *dst, const char *src, size_t n)
{
    char  *d = dst + strlen(dst);
    size_t i;
    for (i = 0; i < n && src[i]; i++) d[i] = src[i];
    d[i] = 0;
    return dst;
}

char *strchr(const char *s, int c)
{
    while (*s) {
        if (*s == (char)c) return (char *)s;
        s++;
    }
    return ((char)c == 0) ? (char *)s : (char *)0;
}

char *strrchr(const char *s, int c)
{
    const char *last = (char *)0;
    while (*s) {
        if (*s == (char)c) last = s;
        s++;
    }
    if ((char)c == 0) return (char *)s;
    return (char *)last;
}

char *strstr(const char *hay, const char *needle)
{
    size_t nl = strlen(needle);
    if (!nl) return (char *)hay;
    while (*hay) {
        if (strncmp(hay, needle, nl) == 0) return (char *)hay;
        hay++;
    }
    return (char *)0;
}

static char *strtok_save = (char *)0;

char *strtok(char *str, const char *delim)
{
    char *s;
    size_t span;
    if (str) strtok_save = str;
    if (!strtok_save) return (char *)0;
    s = strtok_save;
    /* skip leading delimiters */
    while (*s && strchr(delim, *s)) s++;
    if (!*s) { strtok_save = (char *)0; return (char *)0; }
    strtok_save = s;
    /* find end of token */
    span = strcspn(s, delim);
    strtok_save = s + span;
    if (*strtok_save) *strtok_save++ = 0;
    else strtok_save = (char *)0;
    return s;
}

char *strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char  *d = (char *)malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

size_t strspn(const char *s, const char *accept)
{
    size_t n = 0;
    while (s[n] && strchr(accept, s[n])) n++;
    return n;
}

size_t strcspn(const char *s, const char *reject)
{
    size_t n = 0;
    while (s[n] && !strchr(reject, s[n])) n++;
    return n;
}

char *strpbrk(const char *s, const char *accept)
{
    while (*s) {
        if (strchr(accept, *s)) return (char *)s;
        s++;
    }
    return (char *)0;
}

int strcasecmp(const char *a, const char *b)
{
    while (*a && *b) {
        int ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncasecmp(const char *a, const char *b, size_t n)
{
    size_t i;
    for (i = 0; i < n && a[i] && b[i]; i++) {
        int ca = (unsigned char)a[i], cb = (unsigned char)b[i];
        if (ca >= 'A' && ca <= 'Z') ca += 'a' - 'A';
        if (cb >= 'A' && cb <= 'Z') cb += 'a' - 'A';
        if (ca != cb) return ca - cb;
    }
    return (i < n) ? ((unsigned char)a[i] - (unsigned char)b[i]) : 0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  NUMERIC CONVERSIONS
 * ═══════════════════════════════════════════════════════════════════════════ */

/* skip_ws + sign + digits */
static const char *skip_ws(const char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    return s;
}

long strtol(const char *s, char **endptr, int base)
{
    long     val = 0;
    int      neg = 0;
    const char *p = skip_ws(s);

    if (*p == '-') { neg = 1; p++; }
    else if (*p == '+') p++;

    if (base == 0) {
        if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) { base = 16; p += 2; }
        else if (p[0] == '0') { base = 8; p++; }
        else base = 10;
    } else if (base == 16 && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
    }

    while (*p) {
        int d;
        char c = *p;
        if      (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
        else break;
        if (d >= base) break;
        val = val * base + d;
        p++;
    }
    if (endptr) *endptr = (char *)p;
    return neg ? -val : val;
}

unsigned long strtoul(const char *s, char **endptr, int base)
{
    return (unsigned long)strtol(s, endptr, base);
}

int atoi(const char *s)   { return (int)strtol(s, (char **)0, 10); }
long atol(const char *s)  { return strtol(s, (char **)0, 10); }

double atof(const char *s)
{
    double val   = 0.0, frac = 0.1;
    int    neg   = 0;
    const char *p = skip_ws(s);
    if (*p == '-') { neg = 1; p++; }
    else if (*p == '+') p++;
    while (*p >= '0' && *p <= '9') { val = val * 10.0 + (*p - '0'); p++; }
    if (*p == '.') {
        p++;
        while (*p >= '0' && *p <= '9') { val += (*p - '0') * frac; frac *= 0.1; p++; }
    }
    /* ignore exponent for now */
    return neg ? -val : val;
}

double strtod(const char *s, char **endptr)
{
    double r = atof(s);
    if (endptr) {
        const char *p = skip_ws(s);
        if (*p == '-' || *p == '+') p++;
        while (*p >= '0' && *p <= '9') p++;
        if (*p == '.') { p++; while (*p >= '0' && *p <= '9') p++; }
        *endptr = (char *)p;
    }
    return r;
}

int  abs(int x)  { return x < 0 ? -x : x; }
long labs(long x){ return x < 0 ? -x : x; }

/* ═══════════════════════════════════════════════════════════════════════════
 *  RANDOM
 * ═══════════════════════════════════════════════════════════════════════════ */

static unsigned int s_rand_seed = 12345u;

int rand(void)
{
    s_rand_seed = s_rand_seed * 1664525u + 1013904223u;
    return (int)((s_rand_seed >> 16) & 0x7FFF);
}

void srand(unsigned int seed) { s_rand_seed = seed; }

/* ═══════════════════════════════════════════════════════════════════════════
 *  QSORT  (simple insertion sort – correct, fast enough for doom's use)
 * ═══════════════════════════════════════════════════════════════════════════ */

void qsort(void *base, size_t nmemb, size_t size,
           int (*cmp)(const void *, const void *))
{
    uint8_t *b = (uint8_t *)base;
    uint8_t *tmp = (uint8_t *)malloc(size);
    size_t   i, j;
    if (!tmp) return;
    for (i = 1; i < nmemb; i++) {
        memcpy(tmp, b + i * size, size);
        j = i;
        while (j > 0 && cmp(b + (j-1)*size, tmp) > 0) {
            memcpy(b + j*size, b + (j-1)*size, size);
            j--;
        }
        memcpy(b + j * size, tmp, size);
    }
    free(tmp);
}

void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*cmp)(const void *, const void *))
{
    const uint8_t *b  = (const uint8_t *)base;
    size_t lo = 0, hi = nmemb;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int    r   = cmp(key, b + mid * size);
        if      (r < 0) hi  = mid;
        else if (r > 0) lo  = mid + 1;
        else            return (void *)(b + mid * size);
    }
    return (void *)0;
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  PROCESS
 * ═══════════════════════════════════════════════════════════════════════════ */

void exit(int status)
{
    (void)status;
    /* Keep interrupts enabled so PIT/mouse ISRs keep firing.
     * The hlt spins waking on each interrupt, which is harmless. */
    for (;;) __asm__ volatile ("hlt");
}

void abort(void) { exit(1); }

char *getenv(const char *name) { (void)name; return (char *)0; }
int   system(const char *cmd)  { (void)cmd;  return -1; }

/* ═══════════════════════════════════════════════════════════════════════════
 *  FILE  (ATA WAD-backed I/O)
 * ═══════════════════════════════════════════════════════════════════════════ */

/*
 * We keep a small pool of FILE slots.
 * fopen of any doom*.wad / DOOM*.WAD maps to the embedded WAD at LBA 4096.
 * All other filenames return NULL (nothing to config-save to disk).
 */

#define MAX_FILES 8
static FILE file_pool[MAX_FILES];

/* Scratch sector buffer for WAD reads (512 bytes, re-used) */
static uint8_t wad_io_buf[512];

/*
 * Read [len] bytes from byte-offset [off] within the WAD file into [buf].
 * Uses ATA PIO; handles unaligned/partial sectors.
 */
static int wad_read_bytes(uint32_t off, void *buf, uint32_t len)
{
    uint8_t *dst = (uint8_t *)buf;
    while (len > 0) {
        uint32_t disk_byte = WAD_DISK_BYTES + off;
        uint32_t lba       = disk_byte / 512u;
        uint32_t sector_off= disk_byte % 512u;
        uint32_t can_read  = 512u - sector_off;
        if (can_read > len) can_read = len;

        if (ata_read_sectors(lba, 1, wad_io_buf) != 0) return -1;

        uint32_t i;
        for (i = 0; i < can_read; i++) dst[i] = wad_io_buf[sector_off + i];
        dst += can_read;
        off += can_read;
        len -= can_read;
    }
    return 0;
}

/* Check whether a filename looks like a DOOM WAD */
static int is_wad_name(const char *path)
{
    const char *p = path;
    /* skip leading path components */
    const char *sep;
    const char *basename = path;
    while (*p) { if (*p == '/' || *p == '\\') basename = p + 1; p++; }
    return (strncasecmp(basename, "doom", 4) == 0 ||
            strncasecmp(basename, "doom1", 5) == 0 ||
            strncasecmp(basename, "doom2", 5) == 0 ||
            strncasecmp(basename, "freedoom", 8) == 0 ||
            strncasecmp(basename, "heretic", 7) == 0 ||
            strncasecmp(basename, "hexen", 5) == 0 ||
            strncasecmp(basename, "strife", 6) == 0);
}

FILE *stdin_impl  = (FILE *)0;
FILE *stdout_impl = (FILE *)0;
FILE *stderr_impl = (FILE *)0;
FILE *stdin  = (FILE *)0;
FILE *stdout = (FILE *)0;
FILE *stderr = (FILE *)0;

FILE *fopen(const char *path, const char *mode)
{
    int i;
    (void)mode;

    if (!is_wad_name(path)) return (FILE *)0;

    /* Find a free slot */
    for (i = 0; i < MAX_FILES; i++) {
        if (!file_pool[i].valid) {
            file_pool[i].pos   = 0;
            file_pool[i].size  = WAD_MAX_SIZE;
            file_pool[i].valid = 1;
            return &file_pool[i];
        }
    }
    return (FILE *)0;
}

int fclose(FILE *fp)
{
    if (!fp) return EOF;
    fp->valid = 0;
    return 0;
}

size_t fread(void *buf, size_t size, size_t count, FILE *fp)
{
    uint32_t bytes = (uint32_t)(size * count);
    if (!fp || !fp->valid) return 0;
    if (fp->pos >= fp->size) return 0;
    if (fp->pos + bytes > fp->size) bytes = fp->size - fp->pos;
    if (wad_read_bytes(fp->pos, buf, bytes) != 0) return 0;
    fp->pos += bytes;
    return bytes / (uint32_t)size;
}

size_t fwrite(const void *buf, size_t size, size_t count, FILE *fp)
{
    /* No write support for WAD/bare-metal */
    (void)buf; (void)size; (void)count; (void)fp;
    return 0;
}

int fseek(FILE *fp, long offset, int whence)
{
    long newpos;
    if (!fp || !fp->valid) return -1;
    if      (whence == 0 /* SEEK_SET */) newpos = offset;
    else if (whence == 1 /* SEEK_CUR */) newpos = (long)fp->pos + offset;
    else if (whence == 2 /* SEEK_END */) newpos = (long)fp->size + offset;
    else return -1;
    if (newpos < 0) return -1;
    fp->pos = (uint32_t)newpos;
    return 0;
}

long ftell(FILE *fp)
{
    if (!fp || !fp->valid) return -1L;
    return (long)fp->pos;
}

int feof(FILE *fp)
{
    if (!fp || !fp->valid) return 1;
    return fp->pos >= fp->size;
}

void rewind(FILE *fp) { if (fp && fp->valid) fp->pos = 0; }
int  fflush(FILE *fp) { (void)fp; return 0; }

/* M_FileLength is provided by m_misc.c in the doom source */

int fgetc(FILE *fp)
{
    uint8_t c;
    if (fread(&c, 1, 1, fp) != 1) return EOF;
    return (int)c;
}

int fputc(int c, FILE *fp) { (void)fp; return c; }
int fputs(const char *s, FILE *fp) { (void)s; (void)fp; return 0; }
int getchar(void) { return EOF; }

int remove(const char *path)  { (void)path;          return -1; }
int rename(const char *o, const char *n) { (void)o; (void)n; return -1; }

/* ═══════════════════════════════════════════════════════════════════════════
 *  VSNPRINTF  (minimal printf formatter)
 * ═══════════════════════════════════════════════════════════════════════════ */

static int fmt_uint(char *out, size_t avail, unsigned long val, int base,
                    int upper, int width, int pad_zero, int left_align)
{
    char  tmp[32];
    int   n = 0, i, total;
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";

    if (val == 0) { tmp[n++] = '0'; }
    else { while (val) { tmp[n++] = digits[val % base]; val /= base; } }

    total = (n < width) ? width : n;
    if (avail == 0) return total;

    i = 0;
    if (!left_align && n < width) {
        int pad = width - n;
        while (pad-- > 0 && i < (int)avail - 1) out[i++] = pad_zero ? '0' : ' ';
    }
    while (n-- > 0 && i < (int)avail - 1) out[i++] = tmp[n];
    if (left_align) {
        int pad = width - (i - (pad_zero ? 0 : (width - (int)strlen(tmp))));
        while (pad-- > 0 && i < (int)avail - 1) out[i++] = ' ';
    }
    out[i] = 0;
    return i;
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    int         written = 0;
    const char *f       = fmt;
    size_t      avail   = (size > 0) ? size - 1 : 0;

#define PUTC(c) do { if ((size_t)written < avail) buf[written] = (char)(c); written++; } while(0)

    while (*f) {
        if (*f != '%') { PUTC(*f++); continue; }
        f++;
        if (!*f) break;
        if (*f == '%') { PUTC('%'); f++; continue; }

        /* Flags */
        int left_align = 0, pad_zero = 0, plus = 0, space = 0;
        while (*f == '-' || *f == '0' || *f == '+' || *f == ' ') {
            if (*f == '-') left_align = 1;
            if (*f == '0') pad_zero   = 1;
            if (*f == '+') plus       = 1;
            if (*f == ' ') space      = 1;
            f++;
        }
        (void)plus; (void)space;

        /* Width */
        int width = 0;
        if (*f == '*') { width = va_arg(ap, int); if (width < 0) { left_align = 1; width = -width; } f++; }
        else while (*f >= '0' && *f <= '9') { width = width * 10 + (*f - '0'); f++; }

        /* Precision */
        int prec = -1;
        if (*f == '.') {
            f++;
            prec = 0;
            if (*f == '*') { prec = va_arg(ap, int); f++; }
            else while (*f >= '0' && *f <= '9') { prec = prec * 10 + (*f - '0'); f++; }
        }

        /* Length modifier */
        int is_long = 0;
        if (*f == 'l') { is_long = 1; f++; if (*f == 'l') { f++; } }
        else if (*f == 'h') { f++; if (*f == 'h') f++; }
        else if (*f == 'z') { is_long = 1; f++; }

        char spec = *f++;

        switch (spec) {
        case 'd': case 'i': {
            long v = is_long ? va_arg(ap, long) : va_arg(ap, int);
            int  neg = (v < 0);
            unsigned long uv = neg ? (unsigned long)(-v) : (unsigned long)v;
            char tmp[24]; int n = 0;
            if (uv == 0) tmp[n++] = '0';
            else { while (uv) { tmp[n++] = '0' + uv % 10; uv /= 10; } }
            int total = n + neg;
            int pad = (width > total) ? width - total : 0;
            if (!left_align && !pad_zero) while (pad-- > 0) PUTC(' ');
            if (neg) PUTC('-');
            if (!left_align && pad_zero) while (pad-- > 0) PUTC('0');
            while (n-- > 0) PUTC(tmp[n]);
            if (left_align) { int p2 = (width > total) ? width - total : 0; while (p2-- > 0) PUTC(' '); }
            break;
        }
        case 'u': {
            unsigned long uv = is_long ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            char tmp[24]; int n = 0;
            if (uv == 0) tmp[n++] = '0';
            else { while (uv) { tmp[n++] = '0' + uv % 10; uv /= 10; } }
            int pad = (width > n) ? width - n : 0;
            if (!left_align && !pad_zero) while (pad-- > 0) PUTC(' ');
            if (!left_align && pad_zero)  while (pad-- > 0) PUTC('0');
            while (n-- > 0) PUTC(tmp[n]);
            if (left_align) { int p2 = (width > n+1) ? width-(n+1) : 0; (void)p2; }
            break;
        }
        case 'x': case 'X': {
            unsigned long uv = is_long ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            const char *hexd = (spec == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";
            char tmp[24]; int n = 0;
            if (uv == 0) tmp[n++] = '0';
            else { while (uv) { tmp[n++] = hexd[uv & 0xF]; uv >>= 4; } }
            int pad = (width > n) ? width - n : 0;
            if (!left_align && !pad_zero) while (pad-- > 0) PUTC(' ');
            if (!left_align && pad_zero)  while (pad-- > 0) PUTC('0');
            while (n-- > 0) PUTC(tmp[n]);
            if (left_align) { while (pad-- > 0) PUTC(' '); }
            break;
        }
        case 'o': {
            unsigned long uv = is_long ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            char tmp[24]; int n = 0;
            if (uv == 0) tmp[n++] = '0';
            else { while (uv) { tmp[n++] = '0' + (uv & 7); uv >>= 3; } }
            while (n-- > 0) PUTC(tmp[n]);
            break;
        }
        case 'c': {
            int c = va_arg(ap, int);
            if (!left_align) { int pad = width - 1; while (pad-- > 0) PUTC(' '); }
            PUTC(c);
            if (left_align)  { int pad = width - 1; while (pad-- > 0) PUTC(' '); }
            break;
        }
        case 's': {
            const char *s = va_arg(ap, const char *);
            int slen, pad;
            if (!s) s = "(null)";
            slen = (int)strlen(s);
            if (prec >= 0 && slen > prec) slen = prec;
            pad = (width > slen) ? width - slen : 0;
            if (!left_align) while (pad-- > 0) PUTC(' ');
            { int i; for (i = 0; i < slen; i++) PUTC(s[i]); }
            if (left_align)  while (pad-- > 0) PUTC(' ');
            break;
        }
        case 'p': {
            unsigned long uv = (unsigned long)va_arg(ap, void *);
            PUTC('0'); PUTC('x');
            const char *hexd = "0123456789abcdef";
            char tmp[16]; int n = 0;
            if (uv == 0) tmp[n++] = '0';
            else { while (uv) { tmp[n++] = hexd[uv & 0xF]; uv >>= 4; } }
            while (n-- > 0) PUTC(tmp[n]);
            break;
        }
        case 'f': case 'g': case 'e': {
            /* Minimal float formatting */
            double v = va_arg(ap, double);
            char tmp[64];
            int  dec = (prec >= 0) ? prec : 6;
            int  neg = 0, n = 0, i;
            long long iv;
            double   fv;
            if (v < 0.0) { neg = 1; v = -v; }
            iv = (long long)v;
            fv = v - (double)iv;
            /* integer part */
            if (iv == 0) tmp[n++] = '0';
            else {
                char itmp[24]; int in = 0;
                long long t = iv;
                while (t) { itmp[in++] = '0' + (int)(t % 10); t /= 10; }
                while (in-- > 0) tmp[n++] = itmp[in];
            }
            if (dec > 0) {
                tmp[n++] = '.';
                for (i = 0; i < dec; i++) {
                    fv *= 10.0;
                    int d = (int)fv;
                    tmp[n++] = '0' + d;
                    fv -= d;
                }
            }
            tmp[n] = 0;
            {
                int total = n + neg;
                int pad   = (width > total) ? width - total : 0;
                if (!left_align) while (pad-- > 0) PUTC(' ');
                if (neg) PUTC('-');
                for (i = 0; i < n; i++) PUTC(tmp[i]);
                if (left_align) while (pad-- > 0) PUTC(' ');
            }
            break;
        }
        default:
            PUTC(spec);
            break;
        }
    }
#undef PUTC

    if (size > 0) buf[(size_t)written < size ? (size_t)written : size - 1] = 0;
    return written;
}

int vsprintf(char *buf, const char *fmt, va_list ap)
{
    return vsnprintf(buf, 0x7FFFFFFF, fmt, ap);
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap; int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return r;
}

int sprintf(char *buf, const char *fmt, ...)
{
    va_list ap; int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, 0x7FFFFFFF, fmt, ap);
    va_end(ap);
    return r;
}

/* COM1 serial output — QEMU -serial stdio maps COM1 (0x3F8) to stdout */
static void serial_init(void)
{
    outb(0x3F9, 0x00); /* disable interrupts */
    outb(0x3FB, 0x80); /* DLAB on */
    outb(0x3F8, 0x03); /* baud divisor lo: 38400 */
    outb(0x3F9, 0x00); /* baud divisor hi */
    outb(0x3FB, 0x03); /* 8N1, DLAB off */
    outb(0x3FA, 0xC7); /* FIFO on */
    outb(0x3FC, 0x03); /* RTS+DTR */
}

static int s_serial_ready = 0;

static void serial_putc(char c)
{
    if (!s_serial_ready) { serial_init(); s_serial_ready = 1; }
    while (!(inb(0x3FD) & 0x20)) ; /* wait TX empty */
    outb(0x3F8, (uint8_t)c);
}

static void serial_puts_buf(const char *buf, int len)
{
    for (int i = 0; i < len; i++) {
        if (buf[i] == '\n') serial_putc('\r');
        serial_putc(buf[i]);
    }
}

int vfprintf(FILE *fp, const char *fmt, va_list ap)
{
    char buf[512];
    int r = vsnprintf(buf, sizeof(buf), fmt, ap);
    (void)fp;
    serial_puts_buf(buf, r < 511 ? r : 511);
    return r;
}

int fprintf(FILE *fp, const char *fmt, ...)
{
    va_list ap; int r;
    va_start(ap, fmt);
    r = vfprintf(fp, fmt, ap);
    va_end(ap);
    return r;
}

int printf(const char *fmt, ...)
{
    va_list ap; int r;
    va_start(ap, fmt);
    r = vfprintf(stdout, fmt, ap);
    va_end(ap);
    return r;
}

int putchar(int c) { char ch = (char)c; serial_puts_buf(&ch, 1); return c; }
int puts(const char *s)
{
    if (!s) return 0;
    int i = 0;
    while (s[i]) i++;
    serial_puts_buf(s, i);
    serial_putc('\r'); serial_putc('\n');
    return 0;
}

/* M_snprintf / M_vsnprintf / M_FileLength are defined in m_misc.c (doom).
 * The declarations remain in stdio.h for headers that include it before m_misc.h. */

/* sscanf – minimal implementation for doom's use (mostly %d %s %x) */
int sscanf(const char *buf, const char *fmt, ...)
{
    va_list ap;
    int     count = 0;
    const char *b = buf;
    const char *f = fmt;

    va_start(ap, fmt);

    while (*f && *b) {
        if (*f == '%') {
            f++;
            /* skip width */
            while (*f >= '0' && *f <= '9') f++;

            if (*f == 'd' || *f == 'i') {
                int *out = va_arg(ap, int *);
                while (*b == ' ' || *b == '\t') b++;
                *out = (int)strtol(b, (char **)&b, 10);
                count++;
            } else if (*f == 'u') {
                unsigned *out = va_arg(ap, unsigned *);
                while (*b == ' ' || *b == '\t') b++;
                *out = (unsigned)strtoul(b, (char **)&b, 10);
                count++;
            } else if (*f == 'x' || *f == 'X') {
                unsigned *out = va_arg(ap, unsigned *);
                while (*b == ' ' || *b == '\t') b++;
                *out = (unsigned)strtoul(b, (char **)&b, 16);
                count++;
            } else if (*f == 's') {
                char *out = va_arg(ap, char *);
                while (*b == ' ' || *b == '\t') b++;
                while (*b && *b != ' ' && *b != '\t' && *b != '\n') *out++ = *b++;
                *out = 0;
                count++;
            } else if (*f == 'c') {
                char *out = va_arg(ap, char *);
                *out = *b++;
                count++;
            }
            f++;
        } else if (*f == *b) {
            f++; b++;
        } else {
            break;
        }
    }

    va_end(ap);
    return count;
}
