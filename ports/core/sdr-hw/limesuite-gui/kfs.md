## About

LimeSuiteGUI is the graphical utility for LimeSDR boards, a family of software-defined radios. It:

- reads and writes the transceiver's registers, the settings held in the radio chip;
- loads and saves board configurations;
- updates firmware and gateware (gateware is the design loaded into a board's programmable logic
  chip);
- shows the received spectrum.

It is built from [limesuite](#port-limesuite)'s tarball. `build.sh` builds the `LimeSuiteGUI`
target alone, and the program links the library that port installs.

## Notes

Upstream's desktop entry, the file that puts the program in the application menu, is installed as
`LimeSuiteGUI.desktop`, not under its own name `lime-suite.desktop`. The program uses the
wxWidgets toolkit on GTK 3, whose window takes the program name, `LimeSuiteGUI`, as its Wayland
app id, the name that tells the compositor which application a window belongs to. KWin finds a
Wayland window's icon only in the entry whose file name is that app id.

`build.sh` fails the build if a copy of `libLimeSuite.so` reaches the package, and checks that
the program needs the `libLimeSuite.so.23.11-1` the `limesuite` package installs.
