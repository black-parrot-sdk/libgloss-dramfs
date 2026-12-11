#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_intf.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>

/* Read from a file.  */
ssize_t _read(int fd, void *ptr, size_t len) {
  if (fd == STDIN_FILENO) {
    uint8_t *data = (uint8_t *)ptr;

    // Return early on len == 0
    if (len == 0) return (ssize_t)0;

    int ch;
    if (dramfs_nonblock_fd(fd) == 0) {
      // Block to read just 1 character to start
      while ((ch = dramfs_getchar()) == DRAMFS_GETCHAR_NONE);
    } else {
      ch = dramfs_getchar();
    }

    // Nothing to read now (non-blocking only)
    if (ch == DRAMFS_GETCHAR_NONE) {
      errno = EAGAIN;
      return -1;
    }

    // Nothing to read ever again
    if (ch < 0) return (ssize_t)0;

    // Keep reading while characters are immediately available
    int i = 0;
    do {
      data[i++] = ch;
      if (i == len) break;
    } while ((ch = dramfs_getchar()) >= 0);

    return (ssize_t)i;
  }

  // stdout/stderr are console output only; their table slots hold no file
  if (fd == STDOUT_FILENO || fd == STDERR_FILENO) {
    errno = EBADF;
    return -1;
  }

  // littlefs only asserts the open mode, and asserts are compiled out, so
  // a file opened write-only would otherwise be read
  if (dramfs_check_fd(fd) < 0 ||
      dramfs_fdtable[fd].accmode == O_WRONLY) {
    errno = EBADF;
    return -1;
  }

  lfs_file_t *fptr = dramfs_get_file(fd);
  lfs_ssize_t ret = lfs_file_read(&dramfs_fs, fptr, ptr, (lfs_size_t)len);
  if (ret < 0) return dramfs_set_errno(ret);
  return (ssize_t)ret;
}
