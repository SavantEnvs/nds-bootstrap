/* Functional test driver for mayhem/test.sh (built with normal flags, no
 * sanitizers): exercises the same upstream parsers the fuzz targets cover and
 * prints what they produce, so test.sh can diff it against known answers.
 *   selftest fat <disk.img> <NAME.EXT> <offset> <len>   -> file bytes on stdout
 *   selftest lzx <file.lz>                              -> decoded bytes on stdout
 *   selftest nitro <rom.nds>                            -> "path size" lines + file contents */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "my_fat.h"
#include "card.h"
#include "disk_backend.h"
int nitro_selftest(const char *rom); /* selftest_nitro.c */

NEW_DISC_INTERFACE __myio_dsisd = {
  0, 0, disk_startup, disk_inserted, disk_read_sector, disk_read_sectors,
  disk_read_nb, disk_check, disk_write_sectors, disk_noop, disk_noop,
};
bool LZX_DecodeFromFile(unsigned char *raw, FILE *file, unsigned int raw_len);

static uint8_t *slurp(const char *p, size_t *n) {
  FILE *f = fopen(p, "rb");
  if (!f) { perror(p); exit(2); }
  fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t *b = malloc(*n + 1);
  if (fread(b, 1, *n, f) != *n) exit(2);
  fclose(f);
  return b;
}

int main(int argc, char **argv) {
  if (argc >= 6 && !strcmp(argv[1], "fat")) {
    size_t n; disk_data = slurp(argv[2], &n); disk_size = n;
    if (!FAT_InitFiles(true)) { puts("init failed"); return 1; }
    aFile f; memset(&f, 0, sizeof f);
    getBootFileCluster(&f, argv[3]);
    uint32_t off = strtoul(argv[4], 0, 0), len = strtoul(argv[5], 0, 0);
    char *buf = calloc(1, len + 1);
    uint32_t got = fileRead(buf, &f, off, len);
    fwrite(buf, 1, got, stdout);
    return 0;
  }
  if (argc >= 3 && !strcmp(argv[1], "lzx")) {
    size_t n; uint8_t *d = slurp(argv[2], &n);
    unsigned int raw_len = d[1] | d[2] << 8 | d[3] << 16;
    unsigned char *raw = calloc(1, raw_len + 1);
    FILE *f = fopen(argv[2], "rb");
    if (!LZX_DecodeFromFile(raw, f, raw_len)) { puts("not lzx"); return 1; }
    fwrite(raw, 1, raw_len, stdout);
    return 0;
  }
  if (argc >= 3 && !strcmp(argv[1], "nitro")) {
    return nitro_selftest(argv[2]);
  }
  fprintf(stderr, "usage: selftest fat|lzx|nitro ...\n");
  return 2;
}
