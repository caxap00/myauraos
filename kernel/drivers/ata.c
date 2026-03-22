#include "ata.h"
#include "types.h"

/* Primary ATA bus ports */
#define ATA_DATA     0x1F0
#define ATA_ERROR    0x1F1
#define ATA_SECCOUNT 0x1F2
#define ATA_LBA0     0x1F3
#define ATA_LBA1     0x1F4
#define ATA_LBA2     0x1F5
#define ATA_DRVHEAD  0x1F6
#define ATA_STATUS   0x1F7
#define ATA_CMD      0x1F7

#define ATA_CMD_READ  0x20
#define ATA_CMD_WRITE 0x30
#define ATA_SR_BSY    0x80
#define ATA_SR_DRDY   0x40
#define ATA_SR_DRQ    0x08
#define ATA_SR_ERR    0x01

static void ata_wait_bsy(void) {
    while (inb(ATA_STATUS) & ATA_SR_BSY) ;
}

/* 400 ns delay: read alternate status register 4× (standard ATA requirement
 * after issuing a command, before polling status).                          */
static void ata_delay400(void) {
    inb(0x3F6); inb(0x3F6); inb(0x3F6); inb(0x3F6);
}

/* Wait for DRQ (data request): first wait BSY to clear, then check DRQ.
 * This two-phase wait matches the ATA-3 PIO protocol precisely.            */
static int ata_wait_drq(void) {
    int timeout = 500000;
    uint8_t st;
    /* Phase 1: wait for BSY to clear */
    do {
        st = inb(ATA_STATUS);
        if (st & ATA_SR_ERR) return -1;
        if (!(st & ATA_SR_BSY)) break;
    } while (--timeout > 0);
    if (timeout <= 0) return -1;
    /* Phase 2: BSY is clear – DRQ should be set */
    st = inb(ATA_STATUS);
    if (st & ATA_SR_ERR) return -1;
    if (st & ATA_SR_DRQ) return 0;
    return -1;
}

void ata_init(void) {
    /* Software reset via control register */
    outb(0x3F6, 0x04);  /* assert SRST */
    outb(0x3F6, 0x00);  /* deassert */
    ata_wait_bsy();
}

int ata_read_sectors(uint32_t lba, uint8_t count, void *buf) {
    ata_wait_bsy();
    outb(ATA_DRVHEAD, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F))); /* LBA mode, master */
    outb(ATA_SECCOUNT, count);
    outb(ATA_LBA0, (uint8_t)( lba        & 0xFF));
    outb(ATA_LBA1, (uint8_t)((lba >>  8) & 0xFF));
    outb(ATA_LBA2, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_CMD, ATA_CMD_READ);
    ata_delay400();   /* mandatory 400 ns settling time */

    uint16_t *ptr = (uint16_t *)buf;
    for (int s = 0; s < count; s++) {
        if (ata_wait_drq() < 0) return -1;
        for (int i = 0; i < 256; i++)
            ptr[i] = inw(ATA_DATA);
        ptr += 256;
        ata_delay400();   /* let drive prepare next sector */
    }
    return 0;
}

int ata_write_sectors(uint32_t lba, uint8_t count, const void *buf) {
    ata_wait_bsy();
    outb(ATA_DRVHEAD, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
    outb(ATA_SECCOUNT, count);
    outb(ATA_LBA0, (uint8_t)( lba        & 0xFF));
    outb(ATA_LBA1, (uint8_t)((lba >>  8) & 0xFF));
    outb(ATA_LBA2, (uint8_t)((lba >> 16) & 0xFF));
    outb(ATA_CMD, ATA_CMD_WRITE);
    ata_delay400();

    const uint16_t *ptr = (const uint16_t *)buf;
    for (int s = 0; s < count; s++) {
        if (ata_wait_drq() < 0) return -1;
        for (int i = 0; i < 256; i++)
            outw(ATA_DATA, ptr[i]);
        ptr += 256;
        ata_delay400();
    }
    return 0;
}
