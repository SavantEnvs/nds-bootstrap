/* Host implementation of tonccpy/__toncset (the DS build's VRAM-safe memcpy/memset). */
#include <string.h>
#include <stdint.h>
void tonccpy(void *dst, const void *src, unsigned int size) { memmove(dst, src, size); }
void __toncset(void *dst, uint32_t fill, unsigned int size) {
  uint8_t *d = dst;
  for (unsigned int i = 0; i < size; i++) d[i] = (uint8_t)(fill >> (8 * (i & 3)));
}
