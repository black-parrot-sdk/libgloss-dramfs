#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <dramfs/dramfs_path.h>
#include <fcntl.h>
#include <errno.h>

/* Open a file.  */
int _open(const char *name, int flags, int mode) {
  int lfs_flags;

  dramfs_fs_init();
  if (dramfs_empty_path(name)) return -1;
  name = dramfs_path(name);

  // File open flags mapping; O_RDONLY is 0, so the access mode must be
  // compared rather than tested bit by bit
  switch (flags & O_ACCMODE) {
    case O_RDONLY: lfs_flags = LFS_O_RDONLY; break;
    case O_WRONLY: lfs_flags = LFS_O_WRONLY; break;
    case O_RDWR:   lfs_flags = LFS_O_RDWR;   break;
    default:
      errno = EINVAL;
      return -1;
  }
  lfs_flags |= (flags & O_APPEND) ? LFS_O_APPEND : 0;
  lfs_flags |= (flags & O_CREAT) ? LFS_O_CREAT : 0;
  lfs_flags |= (flags & O_TRUNC) ? LFS_O_TRUNC : 0;
  lfs_flags |= (flags & O_EXCL) ? LFS_O_EXCL : 0;

  int fd = dramfs_reserve_fd();
  if (fd < 0) {
    // No table means no filesystem was linked in
    errno = dramfs_fdtable ? EMFILE : ENOENT;
    return -1;
  }

  // The slot may have been used before
  dramfs_fdtable[fd].nonblock = (flags & O_NONBLOCK) != 0;
  dramfs_fdtable[fd].accmode = flags & O_ACCMODE;

  lfs_file_t *fptr = dramfs_get_file(fd);

  int ret = lfs_file_open(&dramfs_fs, fptr, name, lfs_flags);

  if (ret < 0) {
    // Release the slot reserved above; the file was never opened, so
    // dramfs_free_fd() (which closes it) must not be used here
    dramfs_fdtable[fd].used = 0;
    return dramfs_set_errno(ret);
  }

  return fd;
}
