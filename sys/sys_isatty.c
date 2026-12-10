/* Query whether a file descriptor is a terminal. The std fds are the
   console, which _fstat also reports as a character device.  */

#include <dramfs/dramfs_fdtable.h>
#include <errno.h>
#include <unistd.h>

int _isatty(int file) {
  if (file == STDIN_FILENO || file == STDOUT_FILENO || file == STDERR_FILENO) {
    return 1;
  }

  errno = (dramfs_check_fd(file) < 0) ? EBADF : ENOTTY;
  return 0;
}
