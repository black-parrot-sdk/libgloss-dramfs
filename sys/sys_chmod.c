// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <sys/stat.h>

/* Change a file's mode. littlefs has no permissions, so this succeeds,
   changing nothing, for a file that exists.  */
int _chmod(const char *path, mode_t mode) {
  struct stat st;
  (void)mode;
  return stat(path, &st);
}

int chmod(const char *path, mode_t mode) {
  return _chmod(path, mode);
}
