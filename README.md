# libgloss-dramfs

This is a minimalistic libgloss port for RISC-V that implements bare-metal I/O and filesystem support entirely in RAM, with zero host code.

See [bsg\_newlib\_dramfs](https://github.com/bespoke-silicon-group/bsg_newlib_dramfs) for a full explanation.

bsg\_newlib\_dramfs initially required newlib patching. Instead, this libgloss porting structure was heavily inspired by [libgloss-htif](https://github.com/ucb-bar/libgloss-htif).

## Installation

    $ mkdir build
    $ cd build
    $ ../configure --prefix=${RISCV}/riscv64-unknown-elf --host=riscv64-unknown-elf
    $ make
    $ make install

**Note**: The installation prefix must be chosen such that the `libdir`
variable matches one of the library search paths of the RISC-V compiler.
For a typical cross-compiler toolchain, the prefix would generally be
the sysroot directory (`riscv64-unknown-elf-gcc -print-sysroot`).
Use the `--libdir` configure option to adjust the location if the final
directory component is not `/lib`.

`CFLAGS` and `CPPFLAGS` go to the RISC-V compiler that builds the library,
so they may hold target-only options such as `-march=` or `-misa-spec=`.
`dramfs_mklfs` runs on the build machine and is compiled with `CC_FOR_BUILD`
(default `gcc`), `CFLAGS_FOR_BUILD` (default `-g -O2`) and
`CPPFLAGS_FOR_BUILD` instead:

    $ ../configure --prefix=... --host=riscv64-unknown-elf \
          CFLAGS="-O2 -misa-spec=20191213" CFLAGS_FOR_BUILD="-O2"

When the prefix is a toolchain's target directory, as above, `make install`
also links `${RISCV}/bin/riscv64-unknown-elf-dramfs_mklfs` to the installed
`dramfs_mklfs`.

The toolchain's newlib and libgcc must be built with `-mcmodel=medany` to link
at `0x80000000` on RV64, and with `-mstrict-align` if the core traps on
misaligned accesses.

`make check` builds the test programs in `tests/` against the library just
built and runs them on Spike and Dromajo, which must be on `PATH`.

## Porting

Porting libgloss-dramfs takes the following steps:
1. Implement `void dramfs_exit(int)` (routine to exit the execution environment).
   The default spins forever.
2. (optional) Implement `void dramfs_sendchar(int)` (routine to output non-file I/O (for debugging etc)).
3. (optional) Implement `int dramfs_getchar(void)` (routine to input non-file I/O (for debugging etc)).
   Return a character, `DRAMFS_GETCHAR_NONE` (-1) if none is available yet, or
   `DRAMFS_GETCHAR_EOF` (-2) if no more input will arrive. Without it, stdin reads return EOF.
4. (optional) Create a C-array-based filesystem using the provided dramfs\_mklfs utility
5. (optional) Create a C-array-based argc/argv implementation

Include `<dramfs/dramfs_intf.h>` in the file that implements the hooks, so they
keep C linkage when it is compiled as C++.

`<dramfs/encoding.h>` defines the RISC-V CSR bits and numbers that the
startup code uses, and `read_csr()`/`write_csr()`.

### Console input

Reads from stdin block until `dramfs_getchar` returns a character. After
`dramfs_set_nonblock_fd(STDIN_FILENO, 1)` (from `<dramfs/dramfs_fdtable.h>`),
a read that finds no character fails with `EAGAIN` instead. RISC-V newlib's
`fcntl()` always fails with `ENOSYS`, so `fcntl(F_SETFL, O_NONBLOCK)` cannot
do this.

### Program arguments

`main` gets `argc` and `argv` from the symbols `__argc` (a `long long`) and
`__argv` (an array of `argc` strings followed by `NULL`). The defaults give
`argc` 1 and `argv[0]` `"panicroom"`. Define both to override them, as
[tests/args.c](tests/args.c) does. `envp` is empty.

## Filesystem

The filesystem is [littlefs](https://github.com/littlefs-project/littlefs)
v2, used unmodified from upstream (the `littlefs` submodule). Its image lives
in RAM: `dramfs_mklfs` builds it on the host from files and directories and
writes it out as a C file to link into the program:

    $ dramfs_mklfs [-n <max_fds>] <block_size> <block_count> [files or directories] > lfs.c

- `block_size` must be a multiple of 32 and at least 128. Larger blocks make
  reading and writing large files faster (1 KiB blocks read about 4 times
  faster than 128-byte ones), but each directory takes at least two blocks.
- The image is `block_size * block_count` bytes, all of it free space for the
  program to use beyond the files it starts with.
- Each file or directory keeps the path it is given, relative to the root of
  the image, except that a `..` that would climb above the root is dropped:
  `../data/x.txt` is stored as `data/x.txt`.
- `-n` sets how many files can be open at once, counting stdin, stdout and
  stderr (default 128).
- An `lfs.c` made for an on-disk format that the library's littlefs cannot
  mount, such as one from littlefs v1, fails to compile: regenerate it.

The program reads and writes the filesystem with newlib's stdio or the POSIX
calls: `open`, `openat`, `read`, `write`, `lseek`, `close`, `stat`, `fstat`,
`lstat`, `fstatat`, `access`, `faccessat`, `unlink`, `remove`, `rename`,
`link`, `mkdir` and `rmdir`. Paths may be absolute or relative to the root,
and `..` at the root is the root, as in POSIX. Some behaviours differ from
POSIX:
- There is no current directory other than the root: `getcwd()` returns `/`,
  `chdir()` works only for the root, and the `*at()` calls take a relative
  path only with `AT_FDCWD`.
- littlefs has no hard links, so `link()` copies the file.
- newlib's `rename()` is a `link()` followed by an `unlink()`, so it fails if
  the new name exists and cannot rename directories.
- There are no permissions, owners, times or symbolic links: `access()`
  checks only that the file exists, `chmod()`, `chown()` and `utime()`
  succeed and change nothing, and `lstat()` is `stat()`. newlib declares
  neither `lstat()` nor `utime()` for RISC-V, so a program that calls them
  must declare them itself.
- There is no `opendir()`/`readdir()`. To list a directory, call
  `dramfs_fs_init()` and then littlefs's `lfs_dir_open()`, `lfs_dir_read()`
  and `lfs_dir_close()` on `dramfs_fs`, all from `<dramfs/dramfs_fs.h>`.
  Any direct use of `dramfs_fs` needs `dramfs_fs_init()` first, as the
  filesystem is not mounted until then.

`sysconf()` answers `_SC_OPEN_MAX` (the `-n` of `dramfs_mklfs`) and
`_SC_CLK_TCK`. There is no source of randomness, so a program that calls
`getentropy()` or newlib's `arc4random()` fails to link.

## Startup

`dramfs.specs` links two startup objects around the toolchain's own newlib
`crt0.o`. Every hart starts at `_dramfs_start`, the ELF entry point, which
`dramfs.ld` places first at `__dram_base`. The order is:

1. `_dramfs_start` (`dramfs_crt0.o`), on every hart, in machine mode:
   zeroes the registers, enables the FPU and vector state, sets `gp`, sets
   `sp` and `tp` from `mhartid` (each hart gets its own stack and TLS block),
   points `mtvec` at the trap handler, and initializes TLS.
2. The other harts wait. The boot hart (`__boot_hart`) pushes `argc`, `argv`
   and an empty `envp` onto its stack, as a loader would, and jumps to
   newlib's `_start`.
3. newlib's `_start` clears `.bss`, registers the destructors
   (`__libc_fini_array`) and runs the constructors. The filesystem is not
   mounted here: `open()`, `stat()` and the other path calls mount it on
   first use, so a program that uses no files does not pay for the mount.
   The first such call reads every metadata block of the image and
   allocates littlefs's buffers from the heap; a program that times only
   part of its run sees that cost in its first file call.
4. The last constructor (`dramfs_crtend.o`) releases the other harts, which
   call `__main(argc, argv)`. The default `__main` sleeps in `wfi`; a
   multi-hart program defines its own. newlib is built without locks, so
   only one hart at a time may call into libc (`malloc`, stdio and so on).
5. The boot hart calls `main` and then `exit`, which runs the destructors,
   flushes stdio and calls `dramfs_exit`.

A trap calls the weak `handle_trap(epc, cause, tval, regs)`. The default
ends the program with `_exit`, without running `atexit` handlers or flushing
stdio, so a partial line of buffered output is lost. Its exit code is 128 plus
the exception code (128-191), or 192 plus the interrupt code (192-255): it
survives platforms that keep only the low 8 bits, and programs by convention
exit with 0-127.

Hart IDs must run from 0 to N-1, since each hart's stack is found by
indexing from `__stack_start` with `mhartid`.

### Memory layout

`dramfs.ld` places everything in one region of RAM that the program is
loaded into: code, data, `.bss`, then the heap, then one stack per hart.
These symbols adjust it; set them with `-Wl,--defsym,name=value`:

| Symbol | Default | Meaning |
|---|---|---|
| `__dram_base` | `0x80000000` | Load and start address |
| `__heap_size` | `128K` | Heap size for `malloc` |
| `__stack_size_min` | `24K` | Minimum stack per hart; it is rounded up, together with the TLS block, to a power of two |
| `__boot_hart` | `0` | Hart that runs `main` |

The linker does not know how much RAM there is or how many harts run, so
nothing checks that the stacks fit.

### Using your own startup code or linker script

To keep the startup above, a custom linker script must start with
`ENTRY(_dramfs_start)`, place `.text.init` at the reset address, and define
the symbols that `dramfs.ld` does: `__global_pointer$`, `__bss_start`,
`_end`, `__heap_end`, `__tdata_start`, `__tdata_size`, `__tbss_offset`,
`__tbss_size`, `__stack_start`, `__stack_shift`, `__stack_size`,
`__boot_hart` and the `.init_array`/`.fini_array` bounds.

To use only the library with your own startup code, link with `-nostartfiles`
and `-Wl,--start-group -lc -lgloss_dramfs -Wl,--end-group`. Your linker
script must define `_end` and `__heap_end`, the bounds of the heap. The
filesystem mounts itself on first use of a file, so it needs no setup
unless the program uses littlefs's API directly.

## Example Usage

    $ # runs an example with printf capabilities
    $ riscv64-unknown-elf-gcc -specs=dramfs.specs -o hello hello.c dramfs_intf_spike.c
    $ spike hello
        Hello world from printf
        argc: 1
        argv[0]: 0x80037fe8 panicroom

    $ # runs an example with printf and FS capabilities
    $ dramfs_mklfs 128 64 hello.txt > hello_lfs.c
    $ riscv64-unknown-elf-gcc -specs=dramfs.specs -o hello_fs hello.c dramfs_intf_spike.c hello_lfs.c
    $ spike hello_fs
        Hello world from printf

        Hello! This is Little FS!
        argc: 1
        argv[0]: 0x8003cfe8 panicroom

    $ # runs an example with printf and argc/argv capabilities
    $ riscv64-unknown-elf-gcc -specs=dramfs.specs -o hello_argv hello.c dramfs_intf_spike.c args.c
    $ spike hello_argv
        Hello world from printf
        argc: 2
        argv[0]: 0x80037fd8 custom1
        argv[1]: 0x80037fe0 custom2
