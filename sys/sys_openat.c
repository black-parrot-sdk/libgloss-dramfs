// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fdtable.h>
#include <fcntl.h>
#include <stdarg.h>

int _open(const char *name, int flags, int mode);

/* open() relative to a directory descriptor  */
int _openat(int dirfd, const char *name, int flags, int mode) {
  if (dramfs_check_dirfd(dirfd, name) < 0) return -1;
  return _open(name, flags, mode);
}

int openat(int dirfd, const char *name, int flags, ...) {
  int mode = 0;

  if (flags & O_CREAT) {
    va_list ap;
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
  }

  return _openat(dirfd, name, flags, mode);
}
