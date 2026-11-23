#include <dramfs/dramfs_fdtable.h>
#include <dramfs/dramfs_fs.h>
#include <fcntl.h>
#include <littlefs/bd/lfs_bd.h>
#include <littlefs/lfs.h>
#include <unistd.h>
#include <stdlib.h>

// Globals used by internal dramfs structures
__attribute__((weak,used)) uint8_t *lfs_ptr = NULL;
__attribute__((weak,used)) lfs_t dramfs_fs = {0};
__attribute__((weak,used)) struct lfs_config dramfs_fs_cfg = {0};

// Init routine for Newlib FS
//
// Runs as a constructor; startup code that does not run constructors may call
// it explicitly, so it is safe to call more than once
void dramfs_fs_init(void) {
  static int mounted = 0;
  if (mounted) return;
  mounted = 1;

  // mount the file system if present
  if (lfs_ptr) {
    if (lfs_mount(&dramfs_fs, &dramfs_fs_cfg) < 0) {
      exit(-1);
    }
  }
}

