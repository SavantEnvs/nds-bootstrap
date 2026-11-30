/* Fuzz upstream's LZSS host tool (lzss.c, built with -Dmain=lzss_tool_main)
 * through its own per-file entry points, exactly as its main() calls them:
 *   lzss-decode:  LZS_Decode(path)          ("lzss -d <file>")
 *   lzss-encode:  LZS_Encode(path, mode)    ("lzss -e{v,w}{n,f,o} <file>")
 * Both read the file and rewrite it in place, so each input is written to one
 * private scratch file (mkstemp under $TMPDIR, created once) before the call;
 * the file is truncated and rewritten on every input. The tool's other state
 * (ring/dad/lson/rson, pos_ring/len_ring, lzs_vram) is set up by LZS_Encode /
 * LZS_InitTree on every call and is not read by LZS_Decode.
 *
 * Encode: the first input byte picks one of the six command-line modes the tool
 * accepts (allow-listed, as in main()); the rest is the file to compress. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void LZS_Decode(char *filename);
void LZS_Encode(char *filename, int mode);

static char path[4096];

int LLVMFuzzerInitialize(int *argc, char ***argv) {
  (void)argc; (void)argv;
  const char *tmp = getenv("TMPDIR");
  if (!tmp || !*tmp) tmp = "/tmp";
  snprintf(path, sizeof path, "%s/fuzz_lzss_XXXXXX", tmp);
  int fd = mkstemp(path);
  if (fd < 0) { perror("mkstemp"); abort(); }
  close(fd);
  return 0;
}

static void put_file(const uint8_t *data, size_t size) {
  FILE *f = fopen(path, "wb");
  if (!f || fwrite(data, 1, size, f) != size || fclose(f) != 0) { perror(path); abort(); }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
#ifdef LZSS_ENCODE
  /* -evn -ewn -evf -ewf -evo -ewo, in main()'s order */
  static const int modes[6] = { 0x01, 0x00, 0x81, 0x80, 0x41, 0x40 };
  if (size < 1) return -1;
  /* Load(filename, &raw_len, RAW_MINIM, RAW_MAXIM): the tool exit()s on a file
   * larger than RAW_MAXIM (0x00FFFFFF). */
  if (size - 1 > 0x00FFFFFF) return -1;
  put_file(data + 1, size - 1);
  LZS_Encode(path, modes[data[0] % 6]);
#else
  /* Load(filename, &pak_len, LZS_MINIM, LZS_MAXIM): the tool exit()s on a file
   * outside [4, 0x01400000] bytes (a header is 4 bytes). */
  if (size < 4 || size > 0x01400000) return -1;
  put_file(data, size);
  LZS_Decode(path);
#endif
  return 0;
}
