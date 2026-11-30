/* Fuzz the NitroFS reader (retail/arm9/source/nitrofs.c) on an attacker-supplied
 * .nds ROM image: romFSInit(path) reads the FNT/FAT offsets from the header,
 * then the rom:/ device callbacks (as libsysbase would call them for
 * opendir/readdir/fopen/fread/stat on "rom:/...") walk the filename table and
 * open, seek, read and stat each file found. The input is written to a private
 * temp file because romFSInit takes a path. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <nds/ndstypes.h>
#include "nitrofs.h"

extern FILE *ndsFile[2];
int AddDevice(const devoptab_t *device) { (void)device; return 0; }

static char path[4096];

#define MAXNAMES 32
#define NAMELEN NITROMAXPATHLEN

static void walk_dir(const char *dir, int depth) {
  struct _reent r = {0};
  struct nitroDIRStruct ds;
  DIR_ITER it = {0, &ds};
  memset(&ds, 0, sizeof ds);
  if (!bootFSDirOpen(&r, &it, dir)) return;
  static char names[4][MAXNAMES][NAMELEN];
  int isdir[MAXNAMES], n = 0;
  char name[NAMELEN];
  struct stat st;
  while (n < MAXNAMES && bootFSDirNext(&r, &it, name, &st) == 0) {
    if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
    snprintf(names[depth][n], NAMELEN, "%s%s%s", dir, dir[strlen(dir) - 1] == '/' ? "" : "/", name);
    isdir[n++] = (st.st_mode & S_IFDIR) != 0;
  }
  bootDirReset(&r, &it);
  nitroFSDirClose(&r, &it);
  for (int i = 0; i < n; i++) {
    char full[NAMELEN + 8];
    snprintf(full, sizeof full, "rom:%s", names[depth][i]);
    if (isdir[i]) {
      if (depth < 3) walk_dir(names[depth][i], depth + 1);
      bootFSChdir(&r, names[depth][i]);
      continue;
    }
    struct nitroFSStruct fs = {0};
    struct stat fst;
    bootFSstat(&r, full, &fst);
    if (bootFSOpen(&r, &fs, full, 0, 0) == 0) {
      char buf[512];
      bootFSRead(&r, &fs, buf, sizeof buf);
      bootFSSeek(&r, &fs, -16, SEEK_END);
      bootFSRead(&r, &fs, buf, 16);
      nitroFSFstat(&r, &fs, &fst);
      nitroFSClose(&r, &fs);
    }
  }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (!path[0]) {
    const char *d = getenv("TMPDIR");
    snprintf(path, sizeof path, "%s/fuzz_nitrofs_XXXXXX", d && *d ? d : "/tmp");
    int fd = mkstemp(path);
    if (fd < 0) abort();
    close(fd);
  }
  FILE *f = fopen(path, "wb");
  if (!f) abort();
  fwrite(data, 1, size, f);
  fclose(f);

  if (romFSInit(path)) {
    walk_dir("/", 0);
    struct _reent r = {0};
    bootFSChdir(&r, "/");
    fclose(ndsFile[1]);
    ndsFile[1] = NULL;
  }
  return 0;
}
