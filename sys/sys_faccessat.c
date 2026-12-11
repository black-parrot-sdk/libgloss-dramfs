// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fdtable.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

/* access() relative to a directory descriptor  */
int _faccessat(int dirfd, const char *file, int mode, int flags) {
  if (flags & ~(AT_EACCESS | AT_SYMLINK_NOFOLLOW)) {
    errno = EINVAL;
    return -1;
  }

  if (dramfs_check_dirfd(dirfd, file) < 0) return -1;
  return access(file, mode);
}

int faccessat(int dirfd, const char *file, int mode, int flags) {
  return _faccessat(dirfd, file, mode, flags);
}
