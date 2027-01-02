## About
[GNU Radio]{.idx} is a toolkit for software-defined radio: a library of signal-processing blocks for
Python, and GNU Radio Companion, which wires them together on screen. [gr-osmosdr](#port-gr-osmosdr)
and others build on it.

## Flags
- `-DENABLE_DEFAULT=OFF` — Build only what the recipe names, and stop when one of those cannot be
  built. The default builds whatever it can.
- `-DENABLE_GR_VIDEO_SDL=OFF` — It needs SDL 1.2.
- `-DGRC_XTERM_EXE=/usr/bin/konsole` — The terminal for a program without a window. configure would
  pick one from the build's `PATH`.
- `-DCMAKE_DISABLE_FIND_PACKAGE_JACK=ON`, `-DCMAKE_DISABLE_FIND_PACKAGE_OSS=ON` — Play sound through
  ALSA and PortAudio only.
- `-DENABLE_POSTINSTALL=OFF` — It would register the desktop entry on the build machine. `build.sh`
  installs the files.
- `-DENABLE_COMMON_PCH=OFF` — Build without a shared precompiled header.
- `-DPYTHON_INCLUDE_DIR`, `-DPYTHON_LIBRARY`, `-Dpybind11_DIR` — Give Python's own paths, so that
  CMake does not search.

## Notes
Keep the one-line `sip.py`. Programs with a Qt window run `import sip`, and PyQt5 has only
`PyQt5.sip`.

Keep `runtime = python3-mako`. A submodule imports it, which the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does not
read. Without the line a prebuilt Companion stops with `No module named 'mako'`.

The install has manual pages for programs that are not built. The loop removes them.
