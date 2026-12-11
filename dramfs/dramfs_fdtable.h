#ifndef DRAMFS_FDTABLE_H
#define DRAMFS_FDTABLE_H

#include <littlefs/lfs.h>

#ifdef __cplusplus
extern "C" {
#endif

// Default fd table size used by dramfs_mklfs. The actual size is
// dramfs_max_fds, which dramfs_mklfs emits alongside the table, so the
// prebuilt library never assumes a compile-time size.
#define DRAMFS_MAX_FDS 128

typedef struct dramfs_fd_entry {
  int used;
  int nonblock;
  int accmode;  // O_RDONLY, O_WRONLY or O_RDWR from open()
  lfs_file_t file;
} dramfs_fd_entry_t;

extern dramfs_fd_entry_t *dramfs_fdtable;
extern int dramfs_max_fds;

int dramfs_check_fd(int fd);

int dramfs_nonblock_fd(int fd);

// Make reads from fd non-blocking (nonblock = 1) or blocking (0); returns -1
// if fd is not open. This stands in for fcntl(fd, F_SETFL, O_NONBLOCK):
// RISC-V newlib's fcntl() always fails with ENOSYS. Only stdin is affected,
// since reading a file never waits.
int dramfs_set_nonblock_fd(int fd, int nonblock);

int dramfs_reserve_fd(void);

int dramfs_free_fd(int fd);

lfs_file_t *dramfs_get_file(int fd);

// For the *at() calls: 0 if path can be looked up from dirfd, else -1 with
// errno set. There is no current directory and no descriptor that names a
// directory, so a relative path needs dirfd AT_FDCWD, which is the root.
int dramfs_check_dirfd(int dirfd, const char *path);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // DRAMFS_FDTABLE_H
