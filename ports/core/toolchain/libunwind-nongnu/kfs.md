## About
[libunwind]{.idx} (the nongnu.org project) works out a program's call chain: the list of
functions that are running at one moment, each called by the one before it. Three of its
libraries each read the chain from a different place:

- `libunwind` walks the stack of the calling process;
- `libunwind-ptrace` walks the stack of another process through `ptrace`, the kernel call a
  debugger uses to inspect a running program;
- `libunwind-coredump` walks the stack saved in a core file, the memory image left by a program
  that crashed.

[htop](#port-htop)'s backtrace screen, [gstreamer](#port-gstreamer)'s and
[libcamera](#port-libcamera)'s traces and [samba](#port-samba)'s crash report use it.

It is distinct from LLVM's libunwind, the C++ unwinder of the same name, which the tree keeps
under a private prefix. `/usr/include/libunwind.h`, `libunwind.so` and the `libunwind*.pc` files
are this port's. See
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
- `--disable-unwind-header` — Does not install libunwind's `unwind.h`. GCC and clang each
  provide a header of that name in their own include directories, for the C++ exception
  runtime.
- `--enable-ptrace`, `--enable-coredump`, `--enable-setjmp` — Build `libunwind-ptrace`,
  `libunwind-coredump` and `libunwind-setjmp`. By default configure detects whether each can be
  built. Named, each is built, and `--enable-ptrace` makes configure stop if the target has no
  `sys/ptrace.h` instead of leaving the library out.
- `--enable-minidebuginfo` — Reads symbol tables, which map addresses to function names, from
  the LZMA-compressed `.gnu_debugdata` section (MiniDebugInfo), with [xz](#port-xz)'s liblzma.
  configure stops if liblzma is missing.
- `--enable-zlibdebuginfo` — Reads symbol tables from zlib-compressed sections, with
  [zlib](#port-zlib). configure stops if it is missing.

## Notes
The manual pages are generated from LaTeX sources by latex2man. That tool is not a port, so
configure skips the documentation directory with a warning. The source also carries the pages
already rendered as `doc/*.man`, and the loop at the end of `build.sh` installs each as a
section 3 page.
