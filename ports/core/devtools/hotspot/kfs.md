## About

Hotspot is a window for [perf](#port-perf), the kernel's profiler. It records a program or opens a
`perf.data` file, and shows a flame graph, a timeline per thread, callers and callees, and the cost of
each source line.

## Flags

- `-D QT6_BUILD=ON` — The Qt 6 build; upstream's default is Qt 5.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QCustomPlot=ON` — No frequency tab: QCustomPlot is not a port.
- `-Wl,-z,stack-size=8388608` — Gives every thread 8 MiB of stack, as on glibc.

## Notes

- **Keep the stack size.** musl gives a thread 128 KiB. Hotspot walks call chains recursively in a worker
  thread, and a recording with 127 frames, the most `perf` keeps by default, crashes it there.
- **`build.sh` names the two targets it installs**, because upstream has no switch that leaves out the
  test programs.
- **Rust and D names stay mangled.** The build says that `librustc_demangle` and `libd_demangle` are
  missing; they are not ports.
