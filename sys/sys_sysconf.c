// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fdtable.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>

/* Configuration values  */
long _sysconf(int name) {
  switch (name) {
    case _SC_CLK_TCK:
      return CLOCKS_PER_SEC;
    case _SC_OPEN_MAX:
      // Without a filesystem only stdin, stdout and stderr exist
      return dramfs_fdtable ? dramfs_max_fds : STDERR_FILENO + 1;
  }

  errno = EINVAL;
  return -1;
}

long sysconf(int name) {
  return _sysconf(name);
}
