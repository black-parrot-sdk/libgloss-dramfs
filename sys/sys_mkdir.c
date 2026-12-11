#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>
#include <sys/stat.h>

/* Create a directory. newlib declares mkdir() but leaves it, like _mkdir,
   to the port. littlefs has no permissions, so mode is ignored.  */
int _mkdir(const char *path, mode_t mode) {
  (void)mode;

  dramfs_fs_init();
  if (dramfs_empty_path(path)) return -1;
  path = dramfs_path(path);

  // No filesystem linked in, so there is nowhere to create it
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  int ret = lfs_mkdir(&dramfs_fs, path);
  if (ret < 0) return dramfs_set_errno(ret);
  return 0;
}

int mkdir(const char *path, mode_t mode) {
  return _mkdir(path, mode);
}
