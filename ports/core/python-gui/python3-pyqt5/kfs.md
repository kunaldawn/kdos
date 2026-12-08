## About
[PyQt5]{.idx} lets a Python program use Qt 5, a toolkit for building graphical applications. It
is Riverbank's set of Python bindings for Qt 5; a binding is code that makes a library written
in one language usable from another. There is one extension module, a compiled Python module, per
Qt 5 module: `PyQt5.QtCore`, `PyQt5.QtWidgets` and the rest. [SIP](#port-python3-sip) generates
them and [PyQt-builder](#port-python3-pyqt-builder) builds them. In the tree, GNU Radio,
gr-osmosdr and pyqtgraph depend on it.

The package also carries:

- `pyuic5`, `pyrcc5` and `pylupdate5`, PyQt's command-line tools;
- the Qt Designer plugin for widgets written in Python;
- the qmlscene plugin that lets QML import types written in Python;
- the `dbus.mainloop.pyqt5` module, which runs [dbus-python](#port-python3-dbus) on Qt's event
  loop.

## Flags
- `--confirm-license` — Accept the GPL terms without the interactive prompt. The prompt would
  otherwise wait on standard input for `yes`.
- `--qmake /usr/lib/qt5/bin/qmake` — Names the qmake, Qt's build tool, whose Qt the bindings are
  built against. This one is Qt 5's, under its own prefix (see [qt5-qtbase](#port-qt5-qtbase)).
- `--api-dir /usr/share/qt5/qsci/api/python` — Also generate `PyQt5.api`, the QScintilla API file
  that a QScintilla editor reads for Python autocompletion. The file goes into `qsci/api/python`
  under Qt 5's data directory, where a Qt 5 build of QScintilla looks for it. The tree's
  [qscintilla](#port-qscintilla) is built for Qt 6. Without the switch no file is generated.
- `--disable QtBluetooth` — Passed with the same switch for `QtNfc`, `QtLocation`,
  `QtPositioning`, `QtSensors`, `QtWebChannel`, `QtRemoteObjects`, `QtTextToSpeech`,
  `QtXmlPatterns`, `QtQuick3D`, `QtWebKit` and `QtWebKitWidgets`. Each one asks for no bindings
  for a Qt 5 module the tree does not port, so sip-build does not test for them.
- `--no-make` — Only generate the build directory. `build.sh` runs `make` there itself.

## Patches
- `sip-minimum-abi.patch` — Adds `%MinimumABIVersion "12.15"` to `sip/QtCore/QtCoremod.sip`, which every other module imports. The sip in the tree refuses to generate a module that targets a sip ABI major version without a `%MinimumABIVersion` naming it, and [python3-pyqt5-sip](#port-python3-pyqt5-sip) provides that ABI.

## Notes
Unlike [python3-pyqt6](#port-python3-pyqt6), this port needs no `--qmake-setting` for the
compiler flags, for two reasons. Qt 5's mkspecs, qmake's files of compiler settings, read
`CFLAGS`, `CXXFLAGS` and `LDFLAGS` from the environment through a patch of `qt5-qtbase`'s. And
Qt 5 is built with no `RPATH`, the list of library search directories recorded in a binary.

sip-build leaves out, without an error, the bindings of any Qt module whose configuration test
fails. So after the install, `build.sh` checks that each module the package is meant to carry,
from `QtCore` to `QtXml`, has its extension in `site-packages/PyQt5`, and that the dbus main-loop
module is there. Every Qt 5 module checked is in `depends` for that reason.
