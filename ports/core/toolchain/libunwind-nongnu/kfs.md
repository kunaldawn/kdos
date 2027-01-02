## About
Reads the call chain of a process, another process or a core file. [htop](#port-htop),
[gstreamer](#port-gstreamer) and [samba](#port-samba) use it. LLVM's library of the same name is
[libunwind](#port-libunwind).

## Flags
- `--disable-unwind-header` — GCC and clang have their own `unwind.h`.
- `--enable-minidebuginfo`, `--enable-zlibdebuginfo` — Read compressed symbol tables.

## Notes
latex2man is not a port, so configure skips the manual pages. `build.sh` installs the ready ones from `doc/`.
