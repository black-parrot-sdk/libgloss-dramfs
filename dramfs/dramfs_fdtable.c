// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

dramfs_fd_entry_t *dramfs_fdtable __attribute__((weak,used)) = NULL;
int dramfs_max_fds __attribute__((weak,used)) = 0;  // non-const: must not be constant-folded

// Valid index into dramfs_fdtable (std fds have no table-backed state)
static int dramfs_fd_in_table(int fd) {
  return dramfs_fdtable && fd >= 0 && fd < dramfs_max_fds;
}

int dramfs_check_fd(int fd) {
  if (fd == STDIN_FILENO || fd == STDOUT_FILENO || fd == STDERR_FILENO) {
    return 0;
  }

  if (!dramfs_fd_in_table(fd) || !dramfs_fdtable[fd].used) {
    return -1;
  }

  return 0;
}

// O_NONBLOCK of the std fds, kept here since they work without a filesystem
// (and so without a table)
static int dramfs_std_nonblock[STDERR_FILENO + 1];

int dramfs_nonblock_fd(int fd) {
  if (fd >= 0 && fd <= STDERR_FILENO) {
    return dramfs_std_nonblock[fd];
  }

  return dramfs_fd_in_table(fd) && dramfs_fdtable[fd].nonblock;
}

int dramfs_set_nonblock_fd(int fd, int nonblock) {
  if (fd >= 0 && fd <= STDERR_FILENO) {
    dramfs_std_nonblock[fd] = nonblock;
    return 0;
  }

  if (!dramfs_fd_in_table(fd) || !dramfs_fdtable[fd].used) {
    return -1;
  }

  dramfs_fdtable[fd].nonblock = nonblock;
  return 0;
}

int dramfs_reserve_fd(void) {
  if (!dramfs_fdtable) {
    return -1;
  }

  for (int fd = STDERR_FILENO + 1; fd < dramfs_max_fds; fd++) {
    if (dramfs_fdtable[fd].used == 0) {
      dramfs_fdtable[fd].used = 1;
      return fd;
    }
  }

  return -1;
}

int dramfs_free_fd(int fd) {
  if (!dramfs_fd_in_table(fd)) {
    return -1;
  }

  if (dramfs_fdtable[fd].used == 1) {
    lfs_file_t *fptr = dramfs_get_file(fd);
    dramfs_fdtable[fd].used = 0;
    return lfs_file_close(&dramfs_fs, fptr);
  } else {
    return 0;
  }
}

lfs_file_t *dramfs_get_file(int fd) {
  if (!dramfs_fd_in_table(fd)) {
    return NULL;
  }
  return &dramfs_fdtable[fd].file;
}

int dramfs_check_dirfd(int dirfd, const char *path) {
  if (path[0] == '/' || dirfd == AT_FDCWD) {
    return 0;
  }

  errno = (dramfs_check_fd(dirfd) == 0) ? ENOTDIR : EBADF;
  return -1;
}
