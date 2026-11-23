
// Default implementation of dramfs hooks
//
void __attribute__((weak)) dramfs_exit(int code) { while(1); }

void __attribute__((weak)) dramfs_sendchar(int ch) { return; }

// dramfs_getchar intentionally has no default: _read() treats a missing
// definition as "no console input" and returns EOF instead of spinning.

