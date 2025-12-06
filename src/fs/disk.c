#include "../include/kernel.h"

#define ATA_PRIMARY_IO 0x1F0
#define ATA_PRIMARY_CONTROL 0x3F6
#define ATA_SECONDARY_IO 0x170
#define ATA_SECONDARY_CONTROL 0x376

// Simplified disk I/O - assumes primary master ATA drive

static void ata_wait_bsy(void) {
  for (int i = 0; i < 100000; i++) {
    uint8_t status = inb(ATA_PRIMARY_IO + 7);
    if (!(status & 0x80))
      return;
  }
}

static void ata_wait_drq(void) {
  for (int i = 0; i < 100000; i++) {
    uint8_t status = inb(ATA_PRIMARY_IO + 7);
    if (status & 0x08)
      return;
  }
}

static void ata_delay(void) {
  for (volatile int i = 0; i < 10000; i++)
    ;
}

void disk_read_sector(uint32_t lba, uint8_t *buffer) {
  // Wait for drive to be ready
  ata_wait_bsy();
  ata_delay();

  outb(ATA_PRIMARY_IO + 6, 0xE0 | ((lba >> 24) & 0x0F));
  outb(ATA_PRIMARY_IO + 2, 1);
  outb(ATA_PRIMARY_IO + 3, (uint8_t)lba);
  outb(ATA_PRIMARY_IO + 4, (uint8_t)(lba >> 8));
  outb(ATA_PRIMARY_IO + 5, (uint8_t)(lba >> 16));
  outb(ATA_PRIMARY_IO + 7, 0x20); // READ SECTORS command

  ata_wait_drq();

  // Read 256 words (512 bytes) using proper 16-bit reads
  uint16_t *buf16 = (uint16_t *)buffer;
  for (int i = 0; i < 256; i++) {
    buf16[i] = inw(ATA_PRIMARY_IO);
  }
}

void disk_write_sector(uint32_t lba, const uint8_t *buffer) {
  // Wait for drive to be ready
  ata_wait_bsy();
  ata_delay();

  outb(ATA_PRIMARY_IO + 6, 0xE0 | ((lba >> 24) & 0x0F));
  outb(ATA_PRIMARY_IO + 2, 1);
  outb(ATA_PRIMARY_IO + 3, (uint8_t)lba);
  outb(ATA_PRIMARY_IO + 4, (uint8_t)(lba >> 8));
  outb(ATA_PRIMARY_IO + 5, (uint8_t)(lba >> 16));
  outb(ATA_PRIMARY_IO + 7, 0x30); // WRITE SECTORS command

  // CRITICAL: Wait for DRQ before writing data!
  ata_wait_drq();

  // Write 256 words (512 bytes) using proper 16-bit writes
  const uint16_t *buf16 = (const uint16_t *)buffer;
  for (int i = 0; i < 256; i++) {
    outw(ATA_PRIMARY_IO, buf16[i]);
  }

  // CRITICAL: Flush cache and wait for completion
  ata_wait_bsy();                 // Wait for write to complete
  outb(ATA_PRIMARY_IO + 7, 0xE7); // CACHE FLUSH command
  ata_wait_bsy();                 // Wait for flush to complete

  // Extra delay to ensure write is committed
  for (volatile int i = 0; i < 100000; i++)
    ;
}
