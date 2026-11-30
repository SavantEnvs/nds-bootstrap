/* Fuzz the homebrew (hb) bootloader's FAT driver (hb/common/source/my_fat.c),
 * an older, separate copy of the retail driver, with an SD card image.
 *
 * Input layout: <disk image bytes> <9-byte trailer>
 *   trailer[0]    flags: bit0 = open by cluster number instead of by name,
 *                        bit1 = also fileWrite the same range,
 *                        bit3 = read with fileReadNonBLocking + resumeFileRead
 * (bit2, buildFatTableCache in the retail harness, is not used here: this copy
 * keeps its cache cursor in a static that cannot be reset between inputs.)
 *   trailer[1..4] start offset (LE)   trailer[5..8] length (LE, capped at 64 KiB) */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "my_fat.h"
#include "card.h"
#include "disk_backend.h"

DISC_INTERFACE __myio_dsisd = {
  0, 0, disk_startup, disk_inserted, disk_read_sector, disk_read_sectors,
  disk_read_nb, disk_check, disk_write_sectors, disk_noop, disk_noop,
};

extern int discBytePerSec;

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 9 + 512) return -1;
  const uint8_t *t = data + size - 9;
  disk_data = data;
  disk_size = size - 9;
  discBytePerSec = 0;

  if (!FAT_InitFiles(true)) return 0;
  aFile f = (t[0] & 1) ? getFileFromCluster(le32(t + 1) & 0x0FFFFFFF) : getBootFileCluster("BOOT.NDS");
  uint32_t off = (t[0] & 1) ? 0 : le32(t + 1);
  uint32_t len = le32(t + 5) & 0xFFFF;
  char *buf = malloc(len ? len : 1);
  if (t[0] & 8) {
    if (!fileReadNonBLocking(buf, &f, off, len))
      while (!resumeFileRead()) {}
  } else {
    fileRead(buf, f, off, len);
  }
  if (t[0] & 2) fileWrite(buf, f, off, len);
  free(buf);
  return 0;
}
