#include <dramfs/dramfs_fs.h>
#include <errno.h>
#include <sys/stat.h>

/* Status of a file (by name).  */

int _stat(const char *file, struct stat *st) {
  struct lfs_info finfo;

  dramfs_fs_init();

  // No filesystem linked in, so dramfs_fs was never mounted
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  int ret = lfs_stat(&dramfs_fs, file, &finfo);
  if (ret < 0) {
    return dramfs_set_errno(ret);
  } else {
    st->st_mode = S_IFREG;
    st->st_size = (off_t)finfo.size;
    st->st_blksize = (blksize_t)dramfs_fs_cfg.block_size;
    st->st_blocks = (blkcnt_t)dramfs_fs_cfg.block_count;
    return 0;
  }
}
