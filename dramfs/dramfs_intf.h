
#ifndef DRAMFS_INTF_H
#define DRAMFS_INTF_H

#ifdef __cplusplus
extern "C" {
#endif

// Exit routine: exit() calls this routine
// Definition provided externally by user
extern void dramfs_exit(int);

// Utility to print a char to console
// Definition provided externally by user
extern void dramfs_sendchar(int);

// Return values of dramfs_getchar() other than a character
#define DRAMFS_GETCHAR_NONE (-1)  // no character is available yet
#define DRAMFS_GETCHAR_EOF  (-2)  // no more input will arrive

// Utility to get a char from console
// Returns a character (0-255), DRAMFS_GETCHAR_NONE or DRAMFS_GETCHAR_EOF
// Optional: the default returns DRAMFS_GETCHAR_EOF, so stdin reads see EOF
extern int dramfs_getchar(void);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif
