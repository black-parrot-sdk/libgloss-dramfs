#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

int _fstat(int file, struct stat *st) {
  memset(st, 0, sizeof(*st));

  if (file == STDIN_FILENO || file == STDOUT_FILENO || file == STDERR_FILENO) {
    st->st_mode = S_IFCHR;
    return 0;
  }

  if (dramfs_check_fd(file) < 0) {
    errno = EBADF;
    return -1;
  }

  lfs_file_t *fptr = dramfs_get_file(file);

  // lfs_file_size counts data written but not yet flushed; fptr->size does not
  lfs_soff_t size = lfs_file_size(&dramfs_fs, fptr);
  if (size < 0) return dramfs_set_errno(size);

  st->st_mode = S_IFREG;
  st->st_size = (off_t)size;
  st->st_blksize = (blksize_t)dramfs_fs_cfg.block_size;
  st->st_blocks = (blkcnt_t)((size + 511) / 512);  // 512-byte units
  return 0;
}
