#include "asm.h"

/*
 * Releases the harts parked in _dramfs_start (crt0.S) once the boot hart
 * has run the constructors. Linked after crtend.o, so its .init_array
 * entry is the last one: entries without a priority run in link order,
 * after all prioritized ones.
 */
    .section .init_array, "aw"
    .align LOG_REGBYTES
    .dc.a __dramfs_release_harts

    .text
    .type __dramfs_release_harts, @function
__dramfs_release_harts:
    BARRIER_PASS __boot_sync
    ret
    .size __dramfs_release_harts, .-__dramfs_release_harts
