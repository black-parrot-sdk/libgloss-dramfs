#include <stddef.h>
#include <errno.h>

extern char _end[];
// Optional: linker scripts other than dramfs.ld may not define it, in which
// case the heap is unbounded above
extern char __heap_end[] __attribute__((weak));
static char *curbrk = _end;

void *_sbrk(ptrdiff_t incr)
{
    char *newbrk;
    char *oldbrk;

    oldbrk = curbrk;
    newbrk = oldbrk + incr;
    if ((newbrk < _end) || (__heap_end && newbrk >= __heap_end)) {
        errno = ENOMEM;
        return (void *)(-1);
    }

    curbrk = newbrk;
    return oldbrk;
}

