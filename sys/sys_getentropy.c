// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <errno.h>
#include <stddef.h>

/* Random bytes for newlib's getentropy() and arc4random(). There is no
   source of entropy, so this always fails.  */
int _getentropy(void *buf, size_t len) {
  (void)buf;
  (void)len;
  errno = ENOSYS;
  return -1;
}
