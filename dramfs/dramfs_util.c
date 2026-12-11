// Newlib utility functions
//
// Bandhav Veluri
// 08/15/2019

#include <dirent.h>
#include <dramfs/dramfs_path.h>
#include <dramfs/dramfs_util.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int is_file(const char* path) {
  struct stat s;
  return stat(path, &s) == 0 && S_ISREG(s.st_mode);
}

int is_dir(const char* path) {
  struct stat s;
  return stat(path, &s) == 0 && S_ISDIR(s.st_mode);
}

// Create a directory in lfs; one that already exists is fine
static int lfs_mkdir_exist_ok(lfs_t* lfs, const char* path) {
  int err = lfs_mkdir(lfs, path);
  if (err < 0 && err != LFS_ERR_EXIST) {
    fprintf(stderr, "LFS COPY: Error creating directory %s in lfs (%d)\n",
            path, err);
    return -1;
  }
  return 0;
}

// Create the parent directories of path in lfs, like mkdir -p
static int lfs_mkdir_parents(const char* path, lfs_t* lfs) {
  char* dir = strdup(path);
  if (!dir) {
    fprintf(stderr, "LFS COPY: out of memory\n");
    return -1;
  }

  int ret = 0;
  // Skip leading slashes: "/" itself is the root
  for (char* p = dir + strspn(dir, "/"); (p = strchr(p, '/')); p++) {
    *p = '\0';
    ret = lfs_mkdir_exist_ok(lfs, dir);
    *p = '/';
    if (ret < 0) break;
  }

  free(dir);
  return ret;
}

int cp_file_to_lfs(const char* path, lfs_t* lfs) {
  if (!is_file(path)) {
    return -1;
  }

  // The path in lfs, without any ".." above the root: "../x" is "x"
  const char* lfs_path = dramfs_path(path);
  if (lfs_mkdir_parents(lfs_path, lfs) < 0) {
    return -1;
  }

  // open input file for reading
  FILE* infile = fopen(path, "rb");
  if (infile == NULL) {
    fprintf(stderr, "Error opening input file %s\n", path);
    return -1;
  }

  // create a lfs file for writing; one that exists came from another input
  // with the same path in the image, such as x and ../x
  lfs_file_t lfs_file;
  int open_err = lfs_file_open(lfs, &lfs_file, lfs_path,
                               LFS_O_WRONLY | LFS_O_CREAT | LFS_O_EXCL);
  if (open_err < 0) {
    if (open_err == LFS_ERR_EXIST) {
      fprintf(stderr, "dramfs_mklfs: %s is in the image already, as /%s\n",
              path, lfs_path + strspn(lfs_path, "/"));
    } else {
      fprintf(stderr, "LFS file open error %s (%d)\n", path, open_err);
    }
    fclose(infile);
    return -1;
  }

  int ret = 0;
  unsigned char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), infile)) > 0) {
    lfs_ssize_t w = lfs_file_write(lfs, &lfs_file, buf, (lfs_size_t)n);
    if (w < 0 || (size_t)w != n) {
      fprintf(stderr, "LFS write error %s (%d)%s\n", path, (int)w,
              w == LFS_ERR_NOSPC ? ": the image is too small" : "");
      ret = -1;
      break;
    }
  }

  if (ferror(infile)) {
    fprintf(stderr, "Error reading input file %s\n", path);
    ret = -1;
  }

  fclose(infile);

  // Closing flushes the last data, so it can fail for lack of space too
  int err = lfs_file_close(lfs, &lfs_file);
  if (err < 0 && ret == 0) {
    fprintf(stderr, "LFS close error %s (%d)%s\n", path, err,
            err == LFS_ERR_NOSPC ? ": the image is too small" : "");
    ret = -1;
  }

  return ret;
}

int lfs_cp(const char* path, lfs_t* lfs) {
  if (is_file(path)) {
    return cp_file_to_lfs(path, lfs);
  } else if (is_dir(path)) {
    DIR* dir;
    struct dirent* ent;

    if ((dir = opendir(path))) {
      const char* lfs_path = dramfs_path(path);
      if (lfs_mkdir_parents(lfs_path, lfs) < 0 || lfs_mkdir_exist_ok(lfs, lfs_path) < 0) {
        closedir(dir);
        return -1;
      }

      int ret = 0;
      while (ret == 0 && (ent = readdir(dir))) {
        if ((strcmp(ent->d_name, ".") == 0) ||
            (strcmp(ent->d_name, "..") == 0)) {
          continue;
        }

        // Build the full path of file or dir
        char* ent_full_path = (char*)malloc(strlen(path) + 1 + strlen(ent->d_name) + 1);
        if (!ent_full_path) {
          fprintf(stderr, "LFS COPY: out of memory\n");
          ret = -1;
          break;
        }
        strcpy(ent_full_path, path);
        strcat(ent_full_path, "/");
        strcat(ent_full_path, ent->d_name);

        // stat() rather than d_type, which some filesystems leave DT_UNKNOWN
        if (is_file(ent_full_path) || is_dir(ent_full_path)) {
          // Recursively copy the file or dir
          ret = lfs_cp(ent_full_path, lfs);
        }

        free(ent_full_path);
      }

      closedir(dir);
      return ret;
    } else {
      fprintf(stderr, "LFS COPY: Error opening directory %s\n", path);
      return -1;
    }
  }

  fprintf(stderr, "LFS COPY: %s should be a file or directory\n", path);
  return -1;
}
