#ifndef DRAMFS_PATH_H
#define DRAMFS_PATH_H

#include <errno.h>
#include <string.h>

// POSIX fails an empty path with ENOENT, where littlefs would give
// LFS_ERR_INVAL. Returns nonzero, with errno set, if path is empty.
static inline int dramfs_empty_path(const char* path) {
  if (*path) return 0;
  errno = ENOENT;
  return 1;
}

// The part of path that littlefs can resolve.
//
// In POSIX, ".." at the root is the root itself, but littlefs fails with
// LFS_ERR_INVAL when a ".." climbs above the root. Such a ".." leaves the
// path at the root, so what follows the last one is the same path.
// littlefs handles every other ".." and ".".
static inline const char* dramfs_path(const char* path) {
  const char* resolved = path;
  int depth = 0;

  for (const char* p = path; *p;) {
    p += strspn(p, "/");
    size_t len = strcspn(p, "/");
    if (len == 2 && p[0] == '.' && p[1] == '.') {
      if (depth == 0) {
        resolved = p + len;
      } else {
        depth--;
      }
    } else if (len > 0 && !(len == 1 && p[0] == '.')) {
      depth++;
    }
    p += len;
  }

  // ".." alone, for example, leaves nothing; the root is "/"
  return (*resolved || resolved == path) ? resolved : "/";
}

#endif  // DRAMFS_PATH_H
