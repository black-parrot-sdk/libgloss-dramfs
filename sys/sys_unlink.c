#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <errno.h>

/* Remove a file's directory entry.  */
int _unlink(const char *name) {
  dramfs_fs_init();
  if (dramfs_empty_path(name)) return -1;
  name = dramfs_path(name);

  // No filesystem linked in, so there is nothing to remove
  if (!lfs_ptr) {
    errno = ENOENT;
    return -1;
  }

  // Also removes an empty directory: newlib's remove() is unlink()
  int ret = lfs_remove(&dramfs_fs, name);
  if (ret < 0) return dramfs_set_errno(ret);
  return 0;
}
