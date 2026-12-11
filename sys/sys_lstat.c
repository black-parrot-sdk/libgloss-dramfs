// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <sys/stat.h>

/* Status of a file without following a symbolic link. littlefs has no
   symbolic links, so this is stat().  */
int _lstat(const char *file, struct stat *st) {
  return stat(file, st);
}

int lstat(const char *file, struct stat *st) {
  return _lstat(file, st);
}
