## About
[GNU Radio]{.idx} is a toolkit for software-defined radio, where a program does the work of a
radio set using the raw signal a radio device hands to the computer. It is a library of
signal-processing blocks: small parts, such as a filter or a demodulator, that each do one job.
Every block has Python bindings, so you can use it from a Python program.

It also brings GNU Radio Companion (`gnuradio-companion`, GRC). GRC is a graphical editor that
wires blocks into a flow graph, the chain a signal passes through, and generates the Python
program that runs it.

In KDOS it is the base the other GNU Radio ports build on, [gr-osmosdr](#port-gr-osmosdr) among
them. It reaches radio hardware through [SoapySDR](#port-soapysdr), [UHD](#port-uhd) and
[libiio](#port-libiio).

## Flags
- `-DENABLE_DEFAULT=OFF` — starts with every component off, so that only the components the
  recipe names are built. Upstream's default turns on every component whose dependencies
  configure finds. A component named `ON` whose dependency is missing stops configure ("user
  force-enabled …"). A missing dependency therefore fails the build instead of producing a
  smaller GNU Radio.
- `-DENABLE_GR_QTGUI=ON` — and the other `ENABLE_GR_*` components after `ENABLE_GNURADIO_RUNTIME`:
  these turn on each block library by name. gr-qtgui is the Qt 5 widget set
  ([qt5-qtbase](#port-qt5-qtbase), [qwt-qt5](#port-qwt-qt5),
  [python3-pyqt5](#port-python3-pyqt5)); GRC itself is a GTK 3 program. gr-uhd reaches Ettus
  radios. gr-iio reaches the Analog Devices ones through [libad9361](#port-libad9361). gr-soapy
  reaches everything SoapySDR drives. gr-zeromq sends streams and messages over ZeroMQ.
  gr-vocoder builds the codec2, FreeDV and GSM 06.10 blocks.
- `-DENABLE_UHD_RFNOC=ON` — builds gr-uhd's RFNoC blocks, which need UHD 4.0 or later.
- `-DENABLE_GR_VIDEO_SDL=OFF` — leaves out gr-video-sdl, the video sink written to the SDL 1.2
  API.
- `-DENABLE_GR_CTRLPORT=ON` — with `-DENABLE_CTRLPORT_THRIFT=ON`: builds ControlPort, the
  interface through which a running flow graph's parameters are read and set from outside it.
  ControlPort is carried over [thrift](#port-thrift), and its clients import Thrift's Python
  module.
- `-DENABLE_JSONYAML_BLOCKS=ON` — builds the JSON and YAML configuration blocks, which validate
  their input with [python3-jsonschema](#port-python3-jsonschema). Configure turns the component
  on only when `import jsonschema` succeeds.
- `-DGRC_XTERM_EXE=/usr/bin/konsole` — names the terminal GRC opens to run a flow graph that has
  no graphical interface. The value is written into `/etc/gnuradio/conf.d/grc.conf` as
  `xterm_executable`. Left to configure, it is the first of `x-terminal-emulator`,
  `gnome-terminal`, `konsole` and the rest found on the build's `PATH`. When none is found it is
  the name `x-terminal-emulator`, a command KDOS does not have. [Konsole](#port-konsole) takes
  the `-e` GRC passes, and is in `depends`.
- `-DCMAKE_DISABLE_FIND_PACKAGE_JACK=ON` — with `-DCMAKE_DISABLE_FIND_PACKAGE_OSS=ON`: stops
  gr-audio from ever looking for JACK or OSS, two other sound systems. Its backends are then ALSA
  and PortAudio, both carried to [PipeWire](#port-pipewire), and they do not change with whatever
  the build root holds.
- `-DENABLE_POSTINSTALL=OFF` — skips the install step that runs `xdg-utils` to register the
  desktop entry, icons and MIME type on the machine doing the build. `build.sh` installs those
  files into the package itself.
- `-DENABLE_MANPAGES=ON` — with `-DENABLE_DOXYGEN=OFF`: builds the manual pages, which configure
  fills in from the `.1.in` templates in `docs/man`, and no Doxygen HTML reference.
- `-DENABLE_NATIVE=OFF` — builds without `-march=native`, a compiler option that would tie the
  libraries to the build machine's processor. This is upstream's default, and the recipe
  states it explicitly (see
  [`-march` measured per machine](../../../../docs/kdos/01-philosophy/decisions.md#-march-measured-per-machine-not-chosen-for-a-population)).
- `-DENABLE_COMMON_PCH=OFF` — builds without the shared precompiled-header library the block
  libraries can be compiled against.
- `-DENABLE_EXAMPLES=ON` — installs the example flow graphs, which GRC's `examples_path` points
  at. This is upstream's default, and the recipe states it explicitly.
- `-DCMAKE_POLICY_DEFAULT_CMP0167=NEW` — makes `find_package(Boost)` read [Boost](#port-boost)'s
  own CMake package. The old `FindBoost` module looks for a `libboost_system` library, and
  Boost.System is header-only, so there is no such library to find.
- `-DPYTHON_INCLUDE_DIR` — with `-DPYTHON_LIBRARY`: give Python's header directory and shared
  library, as `sysconfig` reports them for `/usr/bin/python3`. `GrPython.cmake` calls
  `find_package(PythonLibs … EXACT)` for the interpreter's version. With both cache variables set,
  CMake's `FindPythonLibs` takes these paths instead of searching for them.
- `-Dpybind11_DIR` — gives the CMake package directory of
  [python3-pybind11](#port-python3-pybind11), as `python3 -m pybind11 --cmakedir` prints it. The
  Python bindings are built with it.

## Notes
`docs/man` installs one fixed list of manual pages whichever components are built. `build.sh`
therefore removes each page whose command is not in the package.

With the post-install step off, `build.sh` copies the desktop entry, the `.grc` MIME type, the
AppStream file and the icons from `grc/scripts/freedesktop`. A desktop entry is the file that
lists a program in the application menu, and a MIME type is the name of a file format. kpkg
rebuilds the MIME database on the installed system. GRC's window's app_id, the name a window
gives so the desktop can match it to its entry, is the script's name, `gnuradio-companion`. The
entry's `StartupWMClass` names it.

Three pieces of code each run `import sip`, which asks Python for a top-level module called
`sip`:

- gr-qtgui's auto-correlator sink;
- ControlPort's plotter;
- the code GRC generates for a flow graph with a Qt sink.

PyQt5 carries that module only as `PyQt5.sip`, and no port installs a top-level `sip` module. So
`build.sh` writes a one-line `sip.py` into site-packages, the directory Python loads installed
modules from, that re-exports `PyQt5.sip`. Without it such a flow graph stops at its imports.

The last lines of `build.sh` stop the build when `gnuradio-companion`, the `konsole` line in
`grc.conf`, or the compiled Python modules of `gnuradio.gr` and `gnuradio.qtgui` are missing from
the package.

`runtime = python3-mako`: GRC renders every block's generated code from Mako templates, and
`grc/core/blocks/_templates.py` imports `mako` when `gnuradio-companion` starts. Two things
would otherwise hide that need. The import sits in a submodule, which the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does
not read. And [python3-mako](#port-python3-mako) is a build-only port. Without the `runtime =`
word a prebuilt install would leave it out, and GRC would stop at start with
`No module named 'mako'`.
