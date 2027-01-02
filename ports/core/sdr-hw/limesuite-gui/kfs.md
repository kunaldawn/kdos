## About
LimeSuiteGUI is the control panel for LimeSDR radios. It changes the radio's settings, updates its
firmware and shows the received spectrum. It is built from the tarball of
[limesuite](#port-limesuite) and uses that port's library.

## Notes
Bump it together with limesuite. The last line of `build.sh` names the library version, so change
that too.

Keep the desktop entry's file name, `LimeSuiteGUI.desktop`. It is the window's name, and KWin finds
the icon by it.
