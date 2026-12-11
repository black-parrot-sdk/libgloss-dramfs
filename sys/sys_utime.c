// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <sys/stat.h>
#include <utime.h>

/* Set a file's times. littlefs keeps no times, so this succeeds, changing
   nothing, for a file that exists.  */
int _utime(const char *path, const struct utimbuf *times) {
  struct stat st;
  (void)times;
  return stat(path, &st);
}

int utime(const char *path, const struct utimbuf *times) {
  return _utime(path, times);
}
