/* In-memory SD card for the FAT driver harnesses: the fuzz input is the disk
 * image, sectors past its end read as zeros (an all-zero sector, as a blank
 * card returns). Mirrors the contract of my_sdmmc_sdcard_readsector: copy the
 * sector bytes [startOffset, 512-endOffset) to the start of the buffer. */
#ifndef MAYHEM_DISK_BACKEND_H
#define MAYHEM_DISK_BACKEND_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define DISK_SECTOR 512
static const uint8_t *disk_data;
static size_t disk_size;
static uint8_t disk_wbuf[1 << 16]; /* writes land here, never in the const input */

static void disk_copy(uint32_t sector, uint8_t *dst, uint32_t off, uint32_t len) {
  uint64_t base = (uint64_t)sector * DISK_SECTOR + off;
  for (uint32_t i = 0; i < len; i++) {
    uint64_t p = base + i;
    dst[i] = p < disk_size ? disk_data[p] : 0;
  }
}
static bool disk_startup(void) { return disk_data != NULL; }
static bool disk_inserted(void) { return true; }
static bool disk_read_sector(uint32_t sector, void *buf, uint32_t startOffset, uint32_t endOffset) {
  if (startOffset + endOffset > DISK_SECTOR) return false;
  disk_copy(sector, (uint8_t *)buf, startOffset, DISK_SECTOR - startOffset - endOffset);
  return true;
}
static bool disk_read_sectors(uint32_t sector, uint32_t n, void *buf) {
  for (uint32_t i = 0; i < n; i++) disk_copy(sector + i, (uint8_t *)buf + (size_t)i * DISK_SECTOR, 0, DISK_SECTOR);
  return true;
}
static bool disk_read_nb(uint32_t sector, uint32_t n, void *buf) { return disk_read_sectors(sector, n, buf); }
static bool disk_check(int cmd) { (void)cmd; return true; }
static bool disk_write_sectors(uint32_t sector, uint32_t n, const void *buf) {
  (void)sector;
  for (uint32_t i = 0; i < n; i++) memcpy(disk_wbuf, (const uint8_t *)buf + (size_t)i * DISK_SECTOR, DISK_SECTOR);
  return true;
}
static bool disk_noop(void) { return true; }
#endif
