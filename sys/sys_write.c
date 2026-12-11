#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_intf.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>

/* Write to a file.  */
ssize_t _write(int fd, const void *ptr, size_t len) {
  // write to console if it's stdout
  if (fd == STDOUT_FILENO || fd == STDERR_FILENO) {
    for (int i = 0; i < len; i++) {
      char *cp = (char *)ptr;
      dramfs_sendchar(cp[i]);
    }
    return len;
  }

  // stdin is console input only; its table slot holds no file
  if (fd == STDIN_FILENO) {
    errno = EBADF;
    return -1;
  }

  // littlefs only asserts the open mode, and asserts are compiled out, so
  // a file opened read-only would otherwise be written
  if (dramfs_check_fd(fd) < 0 ||
      dramfs_fdtable[fd].accmode == O_RDONLY) {
    errno = EBADF;
    return -1;
  }

  lfs_file_t *fptr = dramfs_get_file(fd);
  lfs_ssize_t ret = lfs_file_write(&dramfs_fs, fptr, ptr, (lfs_size_t)len);
  if (ret < 0) return dramfs_set_errno(ret);
  return (ssize_t)ret;
}
