## About
[PyQt6]{.idx} lets a Python program use Qt 6, a toolkit for building graphical applications. It
is Riverbank's set of Python bindings for Qt 6; a binding is code that makes a library written
in one language usable from another. There is one extension module, a compiled Python module, per
Qt module: `PyQt6.QtCore`, `PyQt6.QtWidgets` and the rest. [SIP](#port-python3-sip) generates
them and [PyQt-builder](#port-python3-pyqt-builder) builds them. Calibre, Picard, Spyder and the
other Python applications written in Qt 6 import it. The bindings for Qt WebEngine are the
separate [python3-pyqt6-webengine](#port-python3-pyqt6-webengine) port.

The package also carries:

- the `pyuic6` and `pylupdate6` tools;
- the Qt Designer plugin that lets Designer load widgets written in Python;
- the qmlscene plugin that lets QML import types written in Python;
- the `dbus.mainloop.pyqt6` module, which runs [dbus-python](#port-python3-dbus) on Qt's event
  loop.

## Flags
- `--confirm-license` — Accept the GPL terms without the interactive prompt. The prompt would
  otherwise wait on standard input for `yes`.
- `--qmake /usr/lib/qt6/bin/qmake` — Names the qmake, Qt's build tool, whose Qt the bindings are
  built against. Qt 6 keeps its tools under `/usr/lib/qt6/bin` and puts its `qmake` on `$PATH`
  only as `qmake6` (see [qt6-qtbase](#port-qt6-qtbase)). The plain `qmake` that sip-build would
  otherwise find is Qt 5's.
- `--qmake-setting "QMAKE_CFLAGS_RELEASE = $CFLAGS"` — Passed with the matching
  `QMAKE_CXXFLAGS_RELEASE` and `QMAKE_LFLAGS_RELEASE`. Together they replace the release flags of
  qmake's own mkspec, its file of compiler settings, with the tree's. The extension modules are
  then compiled and linked like every other port.
- `--qmake-setting "QMAKE_RPATHDIR ="` — Empty the list of run-time search paths qmake links into
  each module, so none carries an `RPATH` entry (see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).
  An `RPATH` is a list of library search directories recorded in a binary.
- `--api-dir /usr/share/qt6/qsci/api/python` — Also generate `PyQt6.api`, the QScintilla API
  file that a QScintilla editor reads for Python autocompletion. The file goes into the directory
  where [qscintilla](#port-qscintilla) looks for it. Without the switch no file is generated.
- `--disable QtPdf` — Passed with `--disable QtPdfWidgets`. Together they leave out the bindings
  for Qt PDF. Qt PDF is built by [qt6-qtwebengine](#port-qt6-qtwebengine), in the same phase but
  not in `depends`. sip-build builds the bindings of every Qt module it finds, so without these
  switches whether they were in the package would depend on build order.
- `--no-make` — Only generate the build directory. `build.sh` runs `make` there itself.

## Notes
sip-build runs a small configuration test for each Qt module. It leaves out, without an error,
the bindings of any module whose test fails.

So after the install, `build.sh` checks that each module the package is meant to carry, from
`QtCore` to `QtNfc`, has its extension in `site-packages/PyQt6`, and that the dbus main-loop
module is there. A Qt module missing from the build root then stops the build instead of shipping
a smaller PyQt6. Every Qt module checked is in `depends` for that reason.
