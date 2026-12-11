#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

/* Set position in a file.  */
off_t _lseek(int file, off_t ptr, int dir) {
  if (file == STDIN_FILENO || file == STDOUT_FILENO || file == STDERR_FILENO) {
    errno = ESPIPE;
    return -1;
  }

  if (dramfs_check_fd(file) < 0) {
    errno = EBADF;
    return -1;
  }

  lfs_file_t *fptr = dramfs_get_file(file);
  lfs_soff_t ret = lfs_file_seek(&dramfs_fs, fptr, (lfs_soff_t)ptr, dir);
  if (ret < 0) return dramfs_set_errno(ret);
  return (off_t)ret;
}
