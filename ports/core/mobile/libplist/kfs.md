## About

libplist is a library that reads and writes Apple [property lists]{.idx}, the structured files
Apple software keeps settings and data in, often called plists. It handles all four forms: binary,
XML, JSON and OpenStep. Its `plistutil` command converts a plist from one form to another.

In KDOS it is the bottom of the iPhone stack (libimobiledevice, usbmuxd and ifuse). It is also
linked by libgpod, kodi, gvfs and KDE's Solid and kio-extras.

## Flags

- `--without-cython` — Build no Python binding. The configure script builds the Cython module
  whenever `cython` is installed, and it is: [python3-cython](#port-python3-cython) is built in
  `40_lang`, before this phase.
- `--without-tests` — Build no test suite.
