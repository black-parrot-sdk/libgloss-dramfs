// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* The working directory. There is no chdir() to anywhere but the root,
   so it is always "/". As in glibc, a NULL buf is allocated with malloc,
   size bytes or, if size is 0, as many as needed.  */
char *_getcwd(char *buf, size_t size) {
  if (!buf) {
    if (size == 0) size = 2;
    if (size < 2) {
      errno = ERANGE;
      return NULL;
    }
    buf = malloc(size);
    if (!buf) return NULL;  // malloc sets ENOMEM
  } else if (size == 0) {
    errno = EINVAL;
    return NULL;
  } else if (size < 2) {
    errno = ERANGE;
    return NULL;
  }

  return strcpy(buf, "/");
}

char *getcwd(char *buf, size_t size) {
  return _getcwd(buf, size);
}
