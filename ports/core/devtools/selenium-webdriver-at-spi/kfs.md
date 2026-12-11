## About

This is KDE's WebDriver for AT-SPI2. WebDriver is the W3C protocol that test tools use to drive
a web browser from outside, and AT-SPI2 is the accessibility interface through which a program
describes its windows and controls as a tree. Put together, a test can read and operate a Qt
application through the same protocol.

The package has two kinds of part:

- A Flask service, `selenium-webdriver-at-spi.py`, answers the W3C WebDriver protocol by reading
  and operating Qt applications through their accessibility tree.
- Four small Qt programs do what the tree cannot. `selenium-webdriver-at-spi-inputsynth` types
  and clicks through KWin's fake-input protocol, `-screenshotter` takes a screenshot through
  KWin's ScreenShot2, and `-recorder` records through KPipeWire. `-appidlister` prints the
  process id and app id of every open window, which the service uses to tell whether an
  application is running and to stop it.

KDOS runs it in the rig's guest, the system running inside the test rig's virtual machine.
`testing/atspi/guest.sh --webdriver` serves it inside the Plasma session and dumps each KDOS
surface's tree through it (see [testing.md](../../../../docs/kdos/05-developer/testing.md)).

## Flags

- `-D BUILD_TESTING=OFF` — Build none of `autotests/`, upstream's own tests. They drive a nested
  KWin and need the Appium and Selenium client libraries, which are not ported.

## Notes

The source is a commit snapshot, because upstream tags no releases. The version is the commit's
date.

`find_pythonmodule()` in the configure step checks for the service's Python modules: flask,
pyatspi, lxml and gi. That makes them build dependencies as well as run-time ones. The service
also imports numpy and GTK 3's introspection data, which the configure step does not check; both
are in `depends`.

`selenium-webdriver-at-spi-run` is the Ruby wrapper that upstream's CI starts the service with.
It is installed and not used: KDOS starts the service in the running session with
`python3 -m flask`, and Ruby is not in `depends`.

The service's click runs a control's `Press` action whenever the control lists one, and a Qt
Quick check box answers `Press` without toggling. For that reason `testing/atspi/atspi.py` reads
the tree directly when it writes goldens, and toggles check boxes with `Toggle`.
