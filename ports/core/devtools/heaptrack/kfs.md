## About

Heaptrack records every heap allocation of a program with its call chain, and shows what leaked, what the
peak held, and which code allocates most often. `heaptrack <program>` records, and `heaptrack_gui` shows
the result.

## Flags

- `-D HEAPTRACK_USE_QT6=ON` — The window on Qt 6; upstream's default is Qt 5.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6=ON` — Stops the configure when a KDE Frameworks module is missing,
  which otherwise drops the whole window without a word. The switch for `KChart6` does the same for the
  charts.

## Notes

The recorder is a library loaded into the program, so it must be built against that program's C library.
This one records programs built for KDOS, and not one inside a glibc box.

Attaching to a running process (`-p`) needs [gdb](#port-gdb), which is not in `depends`, and
`kernel.yama.ptrace_scope` at 0.
