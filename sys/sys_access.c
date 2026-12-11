// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

/* Check that a file exists. littlefs has no permissions, so a file that
   exists can be read, written and executed.  */
int _access(const char *file, int mode) {
  struct stat st;

  if (mode & ~(R_OK | W_OK | X_OK)) {
    errno = EINVAL;
    return -1;
  }

  return stat(file, &st);
}

int access(const char *file, int mode) {
  return _access(file, mode);
}
