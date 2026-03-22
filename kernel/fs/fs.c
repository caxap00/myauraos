#include "fs.h"
#include "ata.h"
#include "string.h"
#include "types.h"

aurafs_dir_t g_fs_dir;
int          g_fs_ready = 0;

static uint8_t sector_buf[512];

void fs_init(void) {
    g_fs_ready = 0;
    g_fs_dir.num_files = 0;

    /* Read superblock */
    if (ata_read_sectors(AURAFS_SUPER_LBA, 1, sector_buf) < 0) return;
    if (k_memcmp(sector_buf, AURAFS_MAGIC, 8) != 0) return;

    /* Read directory (2 sectors, 32 entries x 32 bytes = 1024 bytes) */
    static uint8_t dir_buf[1024];
    if (ata_read_sectors(AURAFS_DIR_LBA, AURAFS_DIR_SECS, dir_buf) < 0) return;

    aurafs_dentry_t *entries = (aurafs_dentry_t *)dir_buf;
    int count = 0;
    for (int i = 0; i < AURAFS_MAX_FILES; i++) {
        if (entries[i].type == FS_TYPE_EMPTY) continue;
        g_fs_dir.entries[count++] = entries[i];
    }
    g_fs_dir.num_files = count;
    g_fs_ready = 1;
}

int fs_list(aurafs_dentry_t *out, int max) {
    if (!g_fs_ready) return 0;
    int n = g_fs_dir.num_files < max ? g_fs_dir.num_files : max;
    for (int i = 0; i < n; i++) out[i] = g_fs_dir.entries[i];
    return n;
}

int fs_find(const char *name, aurafs_dentry_t *out) {
    if (!g_fs_ready) return -1;
    for (int i = 0; i < g_fs_dir.num_files; i++) {
        if (k_strcmp(g_fs_dir.entries[i].name, name) == 0) {
            *out = g_fs_dir.entries[i];
            return 0;
        }
    }
    return -1;
}

int fs_read_file(const aurafs_dentry_t *entry, void *buf, uint32_t max_bytes) {
    uint32_t bytes = entry->size < max_bytes ? entry->size : max_bytes;
    uint32_t sectors = (bytes + 511) / 512;
    if (sectors > 255) sectors = 255;
    return ata_read_sectors(entry->start_lba, (uint8_t)sectors, buf);
}
