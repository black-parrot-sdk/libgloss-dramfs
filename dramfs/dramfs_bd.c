#include <dramfs/dramfs_bd.h>
#include <string.h>

int dramfs_bd_read(const struct lfs_config *c, lfs_block_t block,
                   lfs_off_t off, void *buffer, lfs_size_t size) {
  memcpy(buffer, lfs_ptr + (block * c->block_size) + off, size);
  return 0;
}

int dramfs_bd_prog(const struct lfs_config *c, lfs_block_t block,
                   lfs_off_t off, const void *buffer, lfs_size_t size) {
  memcpy(lfs_ptr + (block * c->block_size) + off, buffer, size);
  return 0;
}

// RAM needs no erase: littlefs never relies on the contents of an erased
// block, so leaving the old data saves rewriting the whole block
int dramfs_bd_erase(const struct lfs_config *c, lfs_block_t block) {
  (void)c;
  (void)block;
  return 0;
}

int dramfs_bd_sync(const struct lfs_config *c) {
  (void)c;
  return 0;
}
