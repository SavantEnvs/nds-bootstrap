/* Host stand-in for devkitARM newlib's <sys/iosupport.h> (devoptab_t, DIR_ITER,
 * struct _reent), with the callback types nitrofs.h declares. */
#ifndef MAYHEM_STUB_IOSUPPORT_H
#define MAYHEM_STUB_IOSUPPORT_H
#include <sys/types.h>
#include <sys/stat.h>
#include <stddef.h>
struct _reent { int _errno; };
typedef struct { int device; void *dirStruct; } DIR_ITER;
typedef struct {
  const char *name;
  size_t structSize;
  int (*open_r)(struct _reent *r, void *fileStruct, const char *path, int flags, int mode);
  int (*close_r)(struct _reent *r, void *fd);
  ssize_t (*write_r)(struct _reent *r, void *fd, const char *ptr, size_t len);
  ssize_t (*read_r)(struct _reent *r, void *fd, char *ptr, size_t len);
  off_t (*seek_r)(struct _reent *r, void *fd, off_t pos, int dir);
  int (*fstat_r)(struct _reent *r, void *fd, struct stat *st);
  int (*stat_r)(struct _reent *r, const char *file, struct stat *st);
  int (*link_r)(struct _reent *r, const char *existing, const char *newLink);
  int (*unlink_r)(struct _reent *r, const char *name);
  int (*chdir_r)(struct _reent *r, const char *name);
  int (*rename_r)(struct _reent *r, const char *oldName, const char *newName);
  int (*mkdir_r)(struct _reent *r, const char *path, int mode);
  size_t dirStateSize;
  DIR_ITER *(*diropen_r)(struct _reent *r, DIR_ITER *dirState, const char *path);
  int (*dirreset_r)(struct _reent *r, DIR_ITER *dirState);
  int (*dirnext_r)(struct _reent *r, DIR_ITER *dirState, char *filename, struct stat *filestat);
  int (*dirclose_r)(struct _reent *r, DIR_ITER *dirState);
} devoptab_t;
int AddDevice(const devoptab_t *device);
#endif
