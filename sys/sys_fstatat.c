// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fdtable.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

/* stat() relative to a directory descriptor. littlefs has no symbolic
   links, so AT_SYMLINK_NOFOLLOW changes nothing.  */
int _fstatat(int dirfd, const char *file, struct stat *st, int flags) {
  if (flags & ~AT_SYMLINK_NOFOLLOW) {
    errno = EINVAL;
    return -1;
  }

  if (dramfs_check_dirfd(dirfd, file) < 0) return -1;
  return stat(file, st);
}

int fstatat(int dirfd, const char *file, struct stat *st, int flags) {
  return _fstatat(dirfd, file, st, flags);
}
