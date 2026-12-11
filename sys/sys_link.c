#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>
#include <stdint.h>

/* Establish a new name for an existing file.

   littlefs has no hard links, so the new name gets a copy of the file:
   later writes through one name do not show through the other. That is
   enough for newlib's rename(), which on this target is link() followed
   by unlink() of the old name.  */
int _link(const char *old_name, const char *new_name) {
  dramfs_fs_init();
  if (dramfs_empty_path(old_name) || dramfs_empty_path(new_name)) return -1;
  old_name = dramfs_path(old_name);
  new_name = dramfs_path(new_name);

  // No filesystem linked in, so there is no file to link
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  struct lfs_info info;
  int ret = lfs_stat(&dramfs_fs, old_name, &info);
  if (ret < 0) return dramfs_set_errno(ret);

  // POSIX link() does not have to support directories
  if (info.type == LFS_TYPE_DIR) {
    errno = EPERM;
    return -1;
  }

  lfs_file_t src, dst;
  ret = lfs_file_open(&dramfs_fs, &src, old_name, LFS_O_RDONLY);
  if (ret < 0) return dramfs_set_errno(ret);

  ret = lfs_file_open(&dramfs_fs, &dst, new_name,
                      LFS_O_WRONLY | LFS_O_CREAT | LFS_O_EXCL);
  if (ret < 0) {
    lfs_file_close(&dramfs_fs, &src);
    return dramfs_set_errno(ret);
  }

  uint8_t buf[64];
  lfs_ssize_t n;
  while ((n = lfs_file_read(&dramfs_fs, &src, buf, sizeof(buf))) > 0) {
    lfs_ssize_t w = lfs_file_write(&dramfs_fs, &dst, buf, n);
    if (w < 0) {
      n = w;
      break;
    }
  }

  int err = lfs_file_close(&dramfs_fs, &dst);
  lfs_file_close(&dramfs_fs, &src);
  if (n == 0 && err < 0) n = err;

  // Do not leave a partial copy behind
  if (n < 0) {
    lfs_remove(&dramfs_fs, new_name);
    return dramfs_set_errno(n);
  }

  return 0;
}
