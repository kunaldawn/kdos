## About

[PyQt6]{.idx} lets Python use Qt 6. Calibre, Picard and Spyder need it.

## Flags

- `--confirm-license` — otherwise the build waits for a `yes`.
- `--qmake /usr/lib/qt6/bin/qmake` — the plain `qmake` is Qt 5's.
- `--qmake-setting "QMAKE_RPATHDIR ="` — no `RPATH`, which the lint refuses.
- `--disable QtPdf` — otherwise the build order decides whether it is there.

## Notes

- sip-build leaves a module out without an error when its test fails. `build.sh` checks for each; add a
  new one to that list and to `depends`.
- The install races, hence `-j1`.
