## About

Printrun is host software for 3D printers: the program on the computer that talks to the printer.
It works with printers that take G-code, the list of instructions a printer follows, over a
serial line, as most Marlin, Prusa and RepRap firmware does. With a slicer, the program that turns
a 3D model into G-code, it is what sends the job down the USB cable.

The port installs Printrun's console half, which has two parts:

- `pronsole` is an interactive console. It connects to the printer, sends a sliced job and reports
  progress and temperatures.
- `printcore` is the library and command under it. It streams a G-code file to a printer with no
  interface at all.

The printer's port is a USB serial device, which the `dialout` group opens; the `kdos` user is in
it through `fs/etc/group`.

## Flags

- `--no-build-isolation` — pip, Python's package installer, builds the package with the
  `setuptools` and `cython` already installed instead of fetching them into an isolated
  environment. Both are ports in `depends`
  ([python3-setuptools](#port-python3-setuptools), [python3-cython](#port-python3-cython)).
  Cython compiles the `printrun.gcoder_line` extension, the G-code line parser.
- `--no-deps`, `--no-index` — Install Printrun alone, with nothing resolved or downloaded. Its
  `requirements.txt` names the graphical front end's dependencies as well (wxPython, pyglet, numpy,
  lxml, puremagic, dbus-python). The console path imports only `serial`, `platformdirs` and
  `psutil`, which are ports in `depends`.

## Notes

- **The console imports no wx.** `wx` is wxPython, the toolkit the graphical front end is drawn
  with. `pronsole` imports its settings from `printrun/settings.py`, which upstream opens with
  `import wx`. The `ComboSetting` class in that file takes its default width from the GUI's
  `get_space` as a default argument, and Python evaluates a default argument when the class is
  defined. `no-wx-on-console.patch` makes the `wx` import optional and works the width out when
  the widget is built. The module then imports, and `pronsole` starts, with no wxPython installed.
  A call that builds a settings widget is the one place that still needs it.
- **The graphical front ends are removed.** `pronterface.py` and `plater.py`, with their compiled
  caches, desktop entries and AppStream files, are deleted from the package. Their 3D and projector
  views import pyglet and puremagic, which the tree does not carry. Left in, they would be commands
  on the `PATH`, and entries in Start, that fail on an import.
- **`pronsole` and `printcore` without the suffix.** Upstream installs its programs as the scripts
  `setup.py` lists, `pronsole.py` and `printcore.py`. The recipe adds `pronsole` and `printcore` as
  links to them, so both run by their bare names.
- **The desktop entry is the recipe's own.** `pronsole.desktop` is written in place of upstream's
  and runs `pronsole` in a terminal. Upstream's is named "Printer console", which the launcher's
  fuzzy search ranks first for "Printers", ahead of the Printers settings page. KDOS's says
  "3D Printing Console" and keeps "printer" out of every searched field.
- **The sleep inhibit is optional.** During a print `pronsole` asks `org.freedesktop.ScreenSaver`
  over D-Bus, the message bus desktop programs talk to each other on, to hold off the idle lock.
  The request sits inside a `try` that goes on without it. dbus-python is not in this port's
  `depends`, and without it `pronsole` prints with no inhibit.
- **The print runs at a raised priority.** psutil is used to raise the process's priority while
  it prints, as far as the `RLIMIT_NICE` limit allows.
