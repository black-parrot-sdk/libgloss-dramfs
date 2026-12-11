// -std=c11 hides the POSIX declarations, AT_FDCWD and the like
#define _DEFAULT_SOURCE

#include <sys/stat.h>
#include <unistd.h>

/* Change a file's owner. littlefs has no owners, so this succeeds,
   changing nothing, for a file that exists.  */
int _chown(const char *path, uid_t owner, gid_t group) {
  struct stat st;
  (void)owner;
  (void)group;
  return stat(path, &st);
}

int chown(const char *path, uid_t owner, gid_t group) {
  return _chown(path, owner, group);
}
