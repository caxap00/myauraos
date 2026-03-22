#ifndef FS_H
#define FS_H
#include "types.h"

#define AURAFS_MAGIC     "AURAFS01"
#define AURAFS_SUPER_LBA  1024       /* superblock at LBA 1024 (after kernel) */
#define AURAFS_DIR_LBA    1025       /* directory at LBA 1025-1026 */
#define AURAFS_DIR_SECS   2          /* 2 sectors = 32 dir entries */
#define AURAFS_DATA_LBA   1027       /* file data starts at LBA 1027 */
#define AURAFS_MAX_FILES  32
#define AURAFS_NAME_LEN   20

#define FS_TYPE_EMPTY  0
#define FS_TYPE_FILE   1
#define FS_TYPE_DIR    2

typedef struct {
    char     name[AURAFS_NAME_LEN]; /* null-terminated filename */
    uint32_t start_lba;             /* absolute LBA of file data */
    uint32_t size;                  /* file size in bytes */
    uint32_t type;                  /* FS_TYPE_* */
    uint32_t reserved;
} __attribute__((packed)) aurafs_dentry_t;  /* 32 bytes */

typedef struct {
    int           num_files;
    aurafs_dentry_t entries[AURAFS_MAX_FILES];
} aurafs_dir_t;

void fs_init(void);
int  fs_list(aurafs_dentry_t *out, int max);   /* returns file count */
int  fs_find(const char *name, aurafs_dentry_t *out);
int  fs_read_file(const aurafs_dentry_t *entry, void *buf, uint32_t max_bytes);

extern aurafs_dir_t g_fs_dir;
extern int          g_fs_ready;

#endif
