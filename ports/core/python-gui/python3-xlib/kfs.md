## About
python-xlib lets a Python program act as a client of X11, the window system that predates
Wayland. It is the X11 client protocol written in Python: it talks to an X server, the program
that X11 applications connect to for their windows and input, over its socket with no C library
underneath. In KDOS [linuxcnc](#port-linuxcnc) imports it. Xwayland is the X server it reaches;
see
[No Xorg server](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Patches
- `no-pkg-resources.patch` — In `setup.py`, imports `setup` from setuptools and drops the check that setuptools is at least 30.3. That check imported `pkg_resources` only to parse the requirement. The setuptools this tree builds with ships no `pkg_resources`, so the unpatched `setup.py` stops on its first line.
