#include <stddef.h>
#include <errno.h>

extern char _end[];
static char *curbrk = _end;

void *_sbrk(ptrdiff_t incr)
{
    extern char __heap_end[];
    char *oldbrk = curbrk;

    // Compare sizes rather than pointers, so a huge incr cannot wrap
    // around; the heap may grow up to and including __heap_end
    if ((incr > __heap_end - oldbrk) || (incr < _end - oldbrk)) {
        errno = ENOMEM;
        return (void *)(-1);
    }

    curbrk = oldbrk + incr;
    return oldbrk;
}
