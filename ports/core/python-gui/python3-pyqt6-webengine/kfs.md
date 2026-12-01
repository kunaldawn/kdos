## About

[PyQt6-WebEngine]{.idx} is Riverbank's set of Python bindings for Qt WebEngine: the
`PyQt6.QtWebEngineCore`, `PyQt6.QtWebEngineWidgets` and `PyQt6.QtWebEngineQuick` modules, built
against [python3-pyqt6](#port-python3-pyqt6) by [SIP](#port-python3-sip). Calibre's viewer,
qutebrowser and Spyder's help pane import it.

## Notes

`series = 6.11` holds the port on the bindings for Qt WebEngine 6.11, the version
[qt6-qtwebengine](#port-qt6-qtwebengine) builds. PyQt-builder picks the bindings' version tag
from QtCore's version, not Qt WebEngine's, so a newer release built over Qt 6.12 enables
the bindings guarded by `QtWebEngine_6_12_0` (in `qwebengineprofile.sip`,
`qwebenginenavigationrequest.sip` and `qwebenginewebauthuxrequest.sip`), which name API the
6.11 headers lack, and does not compile. The hold moves with qt6-qtwebengine; see
[Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
