## About

[PyQt6-WebEngine]{.idx} lets a Python program show web pages with Qt WebEngine, the web browser
engine of the Qt toolkit. It is Riverbank's set of Python bindings for Qt WebEngine; a binding is
code that makes a library written in one language usable from another. The package holds the
`PyQt6.QtWebEngineCore`, `PyQt6.QtWebEngineWidgets` and `PyQt6.QtWebEngineQuick` modules, built
against [python3-pyqt6](#port-python3-pyqt6) by [SIP](#port-python3-sip). Calibre's viewer,
qutebrowser and Spyder's help pane import it.

## Notes

Riverbank numbers the bindings as Qt numbers Qt WebEngine, so the release for Qt WebEngine 6.140
is 6.140.x. `series = 6.140` holds the port on the bindings for the Qt WebEngine line
[qt6-qtwebengine](#port-qt6-qtwebengine) builds, and it moves when that port's line does.

The hold is needed because PyQt-builder picks the bindings' version tag from QtCore's version,
not Qt WebEngine's, and the bindings of a later line name API that an earlier Qt WebEngine lacks;
a release of another line than the engine beside it does not compile. See
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
