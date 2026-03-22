#ifndef ATA_H
#define ATA_H

#include "types.h"

/* ATA PIO mode — primary bus (0x1F0-0x1F7), master drive */
void ata_init(void);
int  ata_read_sectors(uint32_t lba, uint8_t count, void *buf);
int  ata_write_sectors(uint32_t lba, uint8_t count, const void *buf);

#endif
