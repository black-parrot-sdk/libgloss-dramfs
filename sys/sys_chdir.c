// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>
#include <string.h>

/* Change the working directory. There is no working directory other than
   the root, so this works only for a path to the root, and fails with
   ENOTSUP for any other directory.  */
int _chdir(const char *path) {
  struct lfs_info finfo;

  dramfs_fs_init();
  if (dramfs_empty_path(path)) return -1;
  path = dramfs_path(path);

  // No filesystem linked in, so dramfs_fs was never mounted
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  int ret = lfs_stat(&dramfs_fs, path, &finfo);
  if (ret < 0) return dramfs_set_errno(ret);

  if (finfo.type != LFS_TYPE_DIR) {
    errno = ENOTDIR;
    return -1;
  }

  // littlefs names the root "/", which no other entry can be called
  if (strcmp(finfo.name, "/") != 0) {
    errno = ENOTSUP;
    return -1;
  }

  return 0;
}

int chdir(const char *path) {
  return _chdir(path);
}
