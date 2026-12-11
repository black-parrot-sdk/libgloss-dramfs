#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>
#include <unistd.h>

/* Remove an empty directory. newlib declares rmdir() but leaves it to the
   port.  */
int rmdir(const char *path) {
  dramfs_fs_init();
  if (dramfs_empty_path(path)) return -1;
  path = dramfs_path(path);

  // No filesystem linked in, so there is nothing to remove
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  struct lfs_info info;
  int ret = lfs_stat(&dramfs_fs, path, &info);
  if (ret < 0) return dramfs_set_errno(ret);

  // lfs_remove() would also remove a file
  if (info.type != LFS_TYPE_DIR) {
    errno = ENOTDIR;
    return -1;
  }

  ret = lfs_remove(&dramfs_fs, path);
  if (ret < 0) return dramfs_set_errno(ret);
  return 0;
}
