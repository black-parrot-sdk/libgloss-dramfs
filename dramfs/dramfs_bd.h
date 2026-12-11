// Block device for littlefs that keeps the filesystem image in memory
// (lfs_ptr), e.g. the array that dramfs_mklfs generates

#ifndef DRAMFS_BD_H
#define DRAMFS_BD_H

#include <littlefs/lfs.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Address of the filesystem image
extern uint8_t *lfs_ptr;

int dramfs_bd_read(const struct lfs_config *c, lfs_block_t block,
                   lfs_off_t off, void *buffer, lfs_size_t size);

int dramfs_bd_prog(const struct lfs_config *c, lfs_block_t block,
                   lfs_off_t off, const void *buffer, lfs_size_t size);

int dramfs_bd_erase(const struct lfs_config *c, lfs_block_t block);

int dramfs_bd_sync(const struct lfs_config *c);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // DRAMFS_BD_H
