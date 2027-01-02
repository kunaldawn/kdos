## About

[QCAD]{.idx} is a 2D CAD program for drawings, plans and parts in DXF. This is the community
edition: DWG belongs to QCAD Professional.

## Patches

- `musl-fcloseall.patch` — Skips `fcloseall()`, a GNU call musl lacks, in the bundled openNURBS.
- `no-execinfo.patch` — Compiles the backtrace only where `<execinfo.h>` exists.

## Notes

- **Three sources, one version, built in order.** QCAD's menus and tools are scripts, and `qtjsapi`
  and `qcadjsapi` give them Qt and QCAD. Without the two, QCAD starts with no menus. They find each
  other at `../qcad` and `../qtjsapi`, so `build.sh` makes those links first.
- Keep `-DCMAKE_SKIP_RPATH=ON`. The programs are copied out of the build directory, and the lint
  refuses an RPATH into it.
- Everything stays in one directory, `/usr/lib/qcad`, because QCAD reads its fonts and plugins
  relative to itself. The `/usr/bin/qcad` wrapper sets `LD_LIBRARY_PATH`.
- [bash](#port-bash) is in `depends` for a script that lists the resources at build time.
- The desktop entry is named `org.QCAD.qcad-bin` after the window's app id, which Qt makes from
  QCAD's domain and its program name.
