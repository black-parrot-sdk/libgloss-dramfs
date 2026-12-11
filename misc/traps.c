
#include <stdint.h>
#include <unistd.h>

/*
 * Default trap handler: ends the program with an exit code that a normal
 * exit does not use by convention, and that survives platforms that keep
 * only the low 8 bits (BlackParrot's bp_finish, Dromajo):
 *   128 + exception code (128-191), 192 + interrupt code (192-255)
 *
 * It calls _exit, not exit: after a fault, atexit handlers and stdio
 * buffers may be what is broken, and a fault while running them would
 * trap again.
 */
void __attribute__((weak)) handle_trap(uintptr_t epc, uintptr_t cause, uintptr_t tval, uintptr_t regs[32])
{
    int is_interrupt = (intptr_t)cause < 0;
    int code = cause & 0x3f;  // exception and interrupt codes are below 64

    _exit((is_interrupt ? 192 : 128) + code);
}
