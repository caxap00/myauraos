#ifndef _SYS_STAT_H
#define _SYS_STAT_H
#include "sys/types.h"
struct stat {
    dev_t   st_dev;
    ino_t   st_ino;
    mode_t  st_mode;
    nlink_t st_nlink;
    uid_t   st_uid;
    gid_t   st_gid;
    off_t   st_size;
};
static inline int mkdir(const char *path, mode_t mode) { (void)path; (void)mode; return -1; }
static inline int stat(const char *path, struct stat *s) { (void)path; (void)s; return -1; }
#endif
