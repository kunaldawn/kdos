## About

[PyQt6-WebEngine]{.idx} lets a Python program show web pages with Qt WebEngine, the web browser
engine of the Qt toolkit. It is Riverbank's set of Python bindings for Qt WebEngine; a binding is
code that makes a library written in one language usable from another. The package holds the
`PyQt6.QtWebEngineCore`, `PyQt6.QtWebEngineWidgets` and `PyQt6.QtWebEngineQuick` modules, built
against [python3-pyqt6](#port-python3-pyqt6) by [SIP](#port-python3-sip). Calibre's viewer,
qutebrowser and Spyder's help pane import it.

## Notes

`series = 6.11` holds the port on the bindings for Qt WebEngine 6.11, the version
[qt6-qtwebengine](#port-qt6-qtwebengine) builds.

The hold is needed because PyQt-builder picks the bindings' version tag from QtCore's version,
not Qt WebEngine's. A newer release built over Qt 6.12 therefore enables the bindings guarded by
`QtWebEngine_6_12_0`, which are in `qwebengineprofile.sip`, `qwebenginenavigationrequest.sip` and
`qwebenginewebauthuxrequest.sip`. Those bindings name API that the 6.11 headers lack, so the
release does not compile.

The hold moves with qt6-qtwebengine; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
