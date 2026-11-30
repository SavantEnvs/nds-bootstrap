/* NitroFS half of the mayhem/test.sh driver: list rom:/ recursively, printing
 * "<path> <size>" for each file followed by its contents read via bootFSRead. */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <nds/ndstypes.h>
#include "nitrofs.h"

int AddDevice(const devoptab_t *device) { (void)device; return 0; }

static int list(const char *dir) {
  struct _reent r = {0};
  struct nitroDIRStruct ds;
  DIR_ITER it = {0, &ds};
  char name[NITROMAXPATHLEN], full[2 * NITROMAXPATHLEN];
  struct stat st;
  if (!bootFSDirOpen(&r, &it, dir)) return 1;
  while (bootFSDirNext(&r, &it, name, &st) == 0) {
    if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
    snprintf(full, sizeof full, "%s%s", dir, name);
    if (st.st_mode & S_IFDIR) {
      struct nitroDIRStruct save = ds;
      strcat(full, "/");
      printf("%s\n", full);
      if (list(full)) return 1;
      ds = save;
      continue;
    }
    printf("%s %ld\n", full, (long)st.st_size);
    struct nitroFSStruct fs = {0};
    char rom[2 * NITROMAXPATHLEN + 8], buf[256];
    snprintf(rom, sizeof rom, "rom:%s", full);
    if (bootFSOpen(&r, &fs, rom, 0, 0) != 0) { printf("open failed\n"); return 1; }
    ssize_t n = bootFSRead(&r, &fs, buf, sizeof buf);
    if (n > 0) fwrite(buf, 1, n, stdout);
    printf("\n");
  }
  return 0;
}

int nitro_selftest(const char *rom) {
  if (!romFSInit(rom)) return 1;
  return list("/");
}
