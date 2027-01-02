## About

[PyQt5]{.idx} lets Python use Qt 5. GNU Radio, gr-osmosdr and pyqtgraph need it.

## Flags

- `--confirm-license` — otherwise the build waits for you to type `yes`.
- `--qmake /usr/lib/qt5/bin/qmake` — Qt 5's own.
- `--api-dir /usr/share/qt5/qsci/api/python` — word completion for editors that use QScintilla.
- `--disable QtBluetooth` — like the others, a Qt 5 module that is not a port.

## Patches

- `sip-minimum-abi.patch` — names the minimum ABI, 12.15, which the tree's sip demands; [python3-pyqt5-sip](#port-python3-pyqt5-sip) provides it.

## Notes

- sip-build leaves a module out without an error when its test fails. `build.sh` checks for each one.
  When you add a module, add it to that list and to `depends`.
- The tree's compiler flags arrive through `qt5-base-cflags.patch` of [qt5-qtbase](#port-qt5-qtbase).
  PyQt6 has to name them with `--qmake-setting`.
- The install runs with one job, because its rules race.
- The modules that link Qt 5's network library bring OpenSSL 3 into a Python that links OpenSSL 4. The
  process can crash.
