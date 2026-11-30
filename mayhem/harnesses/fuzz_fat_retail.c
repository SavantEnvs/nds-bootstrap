/* Fuzz the retail bootloader's FAT12/16/32 driver (retail/common/source/my_fat.c)
 * with an attacker-supplied SD card image.
 *
 * Input layout: <disk image bytes> <9-byte trailer>
 *   trailer[0]    flags: bit0 = open by cluster number instead of by name,
 *                        bit1 = also fileWrite the same range,
 *                        bit2 = buildFatTableCache first (the bootloader does
 *                               this for the ROM file, bootloader/main.arm7.c),
 *                        bit3 = read with fileReadNonBLocking + resumeFileRead
 *                               (the cardengine's async ROM read path)
 *   trailer[1..4] start offset (LE)   trailer[5..8] length (LE, capped at 64 KiB)
 * The driver is used exactly as the bootloader does: FAT_InitFiles(true), then
 * getBootFileCluster(&f, "BOOT.NDS") (or getFileFromCluster), then fileRead.
 * The read buffer is allocated at exactly `length` so any overrun is caught. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "my_fat.h"
#include "card.h"
#include "disk_backend.h"

NEW_DISC_INTERFACE __myio_dsisd = {
  0, 0, disk_startup, disk_inserted, disk_read_sector, disk_read_sectors,
  disk_read_nb, disk_check, disk_write_sectors, disk_noop, disk_noop,
};

/* Driver globals that cache the previous input's sectors/clusters: reset per
 * input so each run depends only on its own image. */
extern int prevNextClust, prevFirstClust, prevSect, prevClust, discBytePerSec;

/* The cluster cache lives at a fixed main-RAM address (my_fat.c: CLUSTER_CACHE
 * 0x2700000, 512 KiB) and the driver handles it as u32 addresses, so the same
 * range is mapped here. Its cursor/usage globals are reset and the used part
 * zeroed on every input. */
#define CACHE_ADDR 0x2700000u
#define CACHE_SIZE 0x80000u
extern u32 *lastClusterCacheUsed;
extern u32 currentClusterCacheSize;
static int cache_mapped;
static void map_cache(void) {
  if (cache_mapped) return;
  void *p = mmap((void *)(uintptr_t)CACHE_ADDR, CACHE_SIZE, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  if (p != (void *)(uintptr_t)CACHE_ADDR) abort();
  cache_mapped = 1;
}

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 9 + 512) return -1; /* need at least the boot sector */
  const uint8_t *t = data + size - 9;
  disk_data = data;
  disk_size = size - 9;
  prevNextClust = 0; prevFirstClust = -1; prevSect = -1; prevClust = -1; discBytePerSec = 0;
  map_cache();
  /* buildFatTableCache adds 4 to currentClusterCacheSize per entry written */
  memset((void *)(uintptr_t)CACHE_ADDR, 0, currentClusterCacheSize < CACHE_SIZE ? currentClusterCacheSize : CACHE_SIZE);
  lastClusterCacheUsed = (u32 *)(uintptr_t)CACHE_ADDR;
  currentClusterCacheSize = 0;

  if (!FAT_InitFiles(true)) return 0;
  aFile f;
  memset(&f, 0, sizeof f);
  if (t[0] & 1) getFileFromCluster(&f, le32(t + 1) & 0x0FFFFFFF);
  else getBootFileCluster(&f, "BOOT.NDS");

  uint32_t off = (t[0] & 1) ? 0 : le32(t + 1);
  uint32_t len = le32(t + 5) & 0xFFFF;
  char *buf = malloc(len ? len : 1);
  if (t[0] & 4) buildFatTableCache(&f);
  if (t[0] & 8) {
    if (!fileReadNonBLocking(buf, &f, off, len))
      while (!resumeFileRead()) {}
  } else {
    fileRead(buf, &f, off, len);
  }
  if (t[0] & 2) fileWrite(buf, &f, off, len);
  free(buf);
  return 0;
}
