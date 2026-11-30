/* Fuzz LZX_DecodeFromFile (retail/arm9/source/lzx.c), the LZ11/LZ40 decoder
 * nds-bootstrap runs on a compressed SDAT read from the ROM (conf_sd.cpp).
 * As there, the output size comes from header bytes 1..3 (LZ77_GetLength)
 * and the output buffer is exactly that size. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

bool LZX_DecodeFromFile(unsigned char *raw, FILE *file, unsigned int raw_len);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 4) return -1;
  unsigned int raw_len = data[1] | data[2] << 8 | data[3] << 16;
  /* conf_sd.cpp only decodes when the result fits below 0x02280000 in main RAM
   * (bssEnd + sdatSize < 0x02280000), i.e. well under 2.5 MiB. */
  if (raw_len > 0x280000) return -1;
  FILE *f = fmemopen((void *)data, size, "rb");
  if (!f) return 0;
  unsigned char *raw = malloc(raw_len ? raw_len : 1);
  LZX_DecodeFromFile(raw, f, raw_len);
  free(raw);
  fclose(f);
  return 0;
}
