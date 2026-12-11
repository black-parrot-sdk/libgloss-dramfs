#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>

/* Status of a file (by name).  */

int _stat(const char *file, struct stat *st) {
  struct lfs_info finfo;

  dramfs_fs_init();
  if (dramfs_empty_path(file)) return -1;
  file = dramfs_path(file);

  // No filesystem linked in, so dramfs_fs was never mounted
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  int ret = lfs_stat(&dramfs_fs, file, &finfo);
  if (ret < 0) {
    return dramfs_set_errno(ret);
  }

  memset(st, 0, sizeof(*st));
  st->st_mode = (finfo.type == LFS_TYPE_DIR) ? S_IFDIR : S_IFREG;
  st->st_size = (off_t)finfo.size;
  st->st_blksize = (blksize_t)dramfs_fs_cfg.block_size;
  st->st_blocks = (blkcnt_t)((finfo.size + 511) / 512);  // 512-byte units
  return 0;
}
