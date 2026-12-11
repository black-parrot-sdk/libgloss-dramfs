#include <dramfs/dramfs_intf.h>

// Default implementation of dramfs hooks
//
void __attribute__((weak)) dramfs_exit(int code) { while(1); }

void __attribute__((weak)) dramfs_sendchar(int ch) { return; }

// No console input: stdin reads return EOF instead of waiting forever
int __attribute__((weak)) dramfs_getchar(void) { return DRAMFS_GETCHAR_EOF; }
