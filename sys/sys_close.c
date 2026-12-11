#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <unistd.h>
#include <errno.h>

/* Close a file.  */
int _close(int fd) {
  if (fd == STDIN_FILENO || fd == STDOUT_FILENO || fd == STDERR_FILENO) {
    return 0;
  }

  if (dramfs_check_fd(fd) < 0) {
    errno = EBADF;
    return -1;
  }

  // The fd is released even if closing fails, e.g. when flushing data
  // runs out of space
  int err = dramfs_free_fd(fd);
  if (err < 0) return dramfs_set_errno(err);

  return 0;
}
