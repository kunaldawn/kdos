## About

CPython is the Python 3 interpreter, the program that runs Python code. The package holds it with
its standard library and the shared `libpython`, the interpreter as a library that other programs
can link. It is one of the tools `30_foundation` installs before any shelf (see
[the pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run)), because so much of
the build runs on it:

- [meson](#port-meson) is a Python program.
- Many build systems run Python scripts to generate code.
- Every `python3-*` port is built and installed with it.

Its `depends` line is the set of C libraries its standard extension modules link. An extension
module is a part of the library written in C rather than in Python. Each module and its library:

- `_ctypes`: [libffi](#port-libffi)
- `_decimal`: [mpdecimal](#port-mpdecimal)
- `_sqlite3`: [sqlite](#port-sqlite)
- `pyexpat`: [expat](#port-expat)
- `_ssl` and `_hashlib`: [openssl](#port-openssl)
- the compression modules: [zlib](#port-zlib), [bzip2](#port-bzip2), [xz](#port-xz) and
  [zstd](#port-zstd)
- `_curses`: [ncurses](#port-ncurses)
- `readline`: [readline](#port-readline)
- `_gdbm` and `_dbm`: [gdbm](#port-gdbm)
- `_uuid`: [util-linux](#port-util-linux)'s libuuid

The package has no Tk binding. `python3` is built in `30_foundation`, long before Tk exists, so
`_tkinter` is turned off and the Tk-only parts of the standard library are deleted after the
install. [python3-tkinter](#port-python3-tkinter) configures the same tarball again once Tk is
installed. It packages that module with the Tk-only parts: the `tkinter` package, `turtle`,
`turtledemo`, `idlelib` and the `idle3` command. Both recipes carry `group = python3` so the
version checker offers them as one bump, as
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source)
describes.

The system Python's `site-packages`, the directory installed Python packages live in, belongs to
kpkg. `build.sh` writes the PEP 668 `EXTERNALLY-MANAGED` marker, so `pip install` outside a
virtual environment is refused; see
[Files kpkg keeps to itself](../../../../docs/kdos/03-architecture/packaging.md#files-kpkg-keeps-to-itself).
pip itself is not part of this package. It is [python3-pip](#port-python3-pip), which also puts the
pip wheel where `python3 -m venv` looks for it.

## Flags

- `--enable-optimizations` — turns on profile-guided optimisation. The interpreter is built once
  with profiling instrumentation and runs a training workload from its own test suite
  (`-m test --pgo`). It is then rebuilt using the profile. The profile differs from one build to
  the next, and so does the package; see the Notes.
- `--with-lto` — turns on link-time optimisation of the interpreter and the built-in modules, which
  lets the compiler optimise across source files when it links. configure adds
  `-flto -fuse-linker-plugin -ffat-lto-objects` to the flags it keeps for the build alone, not to
  the ones it records for extension modules.
- `--enable-shared` — builds `libpython` as a shared library, the versioned one and the
  `libpython3.so` of the stable ABI, and links `python3` against it. A program that embeds Python
  then links the same library. The static `libpython*.a` under `config-*` is installed as well.
- `--with-computed-gotos` — makes the evaluation loop dispatch bytecode with GCC's computed `goto`
  rather than a `switch`. configure turns it on for a compiler that supports it in any case.
- `--enable-ipv6` — builds IPv6 into the `socket` module. This is also configure's default where
  IPv6 is supported.
- `--enable-loadable-sqlite-extensions` — lets `sqlite3.Connection.enable_load_extension()` load
  SQLite extension libraries. Without the flag the method does not exist.
- `--with-system-expat` — builds `pyexpat` against [expat](#port-expat)'s `libexpat` instead of the
  copy of expat in CPython's `Modules/expat`.
- `--with-system-libmpdec` — builds `_decimal` against [mpdecimal](#port-mpdecimal)'s `libmpdec`
  instead of the copy in `Modules/_decimal/libmpdec`. A missing library does not stop configure;
  see the Notes.
- `--with-readline=readline` — builds the `readline` module on GNU readline rather than editline.
- `--with-ensurepip=no` — stops `make install` running `ensurepip`, which would install pip into
  the system `site-packages` from the wheel CPython ships. `build.sh` also deletes that wheel,
  `ensurepip/_bundled`.
- `--with-wheel-pkg-dir=/usr/share/python-wheels` — names the directory `ensurepip` takes its pip
  wheel from before falling back to `_bundled`. With `_bundled` deleted, it is the only source, and
  [python3-pip](#port-python3-pip) installs the wheel there. Without that wheel, `python3 -m venv`
  fails unless it is given `--without-pip`.
- `--with-tzpath=/usr/share/zoneinfo` — sets the time-zone search path `zoneinfo` uses, in place of
  upstream's default search list. [tzdata](#port-tzdata) installs its zones there.
- `--disable-test-modules` — builds no `_test*` extension modules and installs no `test` package
  (`Lib/test` and `idlelib/idle_test`). The `rm -rf` of `test` after the install is a second guard
  for the same thing.
- `ac_cv_header_bluetooth_bluetooth_h=no` — with `ac_cv_header_bluetooth_h=no`, answers configure's
  checks for the Bluetooth headers in advance. The `socket` module is then built without
  `AF_BLUETOOTH` whether or not [bluez](#port-bluez)'s headers are installed when python3 builds.
  BlueZ is a port of `41_system`.
- `ac_cv_lib_intl_textdomain=no` — answers configure's check for `textdomain` in `-lintl` in
  advance, so `libpython` does not link [libintl](#port-libintl), which the recipe does not
  declare. musl's C library carries the gettext functions the `locale` module calls. The image's
  link check (`testing/linkcheck.py`, run by `087_gates.sh` in `70_image`) fails as `undeclared`
  any library that needs a package outside its transitive `depends`, as a `libpython` naming
  `libintl.so.8` would.
- `py_cv_module__tkinter=n/a` — marks `_tkinter` as not available, so configure never builds it,
  even when a rebuild finds Tcl and Tk installed. [python3-tkinter](#port-python3-tkinter) builds
  it.
- `ac_cv_prog_cc_g=no` — tells configure the compiler takes no `-g`, the flag that asks for
  debugging information. Neither configure's default `OPT` nor its link-time-optimisation flags
  (to which it adds `-g` otherwise) then carry debugging information.
- `OPT="-O3 -Wall"` — the optimisation and warning flags configure would choose itself for GCC, less
  the `-g`. Given on the command line, it stops configure computing `OPT`. It also stops configure
  setting `CFLAGS_ALIASING`, which is set in the same place; see the next switch.
- `CFLAGS_ALIASING=-fno-strict-aliasing` — the flag configure sets for GCC when it computes `OPT`.
  `Python/dtoa.c` must be compiled without strict aliasing to be correct, so with `OPT` given by
  hand the flag has to be given too.
- `CPPFLAGS` — adds `-DOPENSSL_NO_SSL3`, `-DOPENSSL_NO_SSL3_METHOD`, `-DOPENSSL_NO_TLS1_METHOD`,
  `-DOPENSSL_NO_TLS1_1_METHOD` and `-DOPENSSL_NO_TLS1_2_METHOD`. The tree's [openssl](#port-openssl)
  has no SSLv3 and no per-version method constructors, and declares no `OPENSSL_NO_*` guard for
  either. `_ssl.c` declares `SSLv3_method()`, `TLSv1_method()` and the rest itself unless the
  matching guard is defined. Without the guards the module refers to functions the library does
  not have and fails to import.
- `EXTRA_CFLAGS` — on both `make` lines, set to the tree's `CFLAGS`. The Makefile puts
  `EXTRA_CFLAGS` last in `PY_CFLAGS`, after `OPT`; see the Notes for what that does to the
  optimisation level.

## Notes

The interpreter is compiled at `-O2`, not `-O3`. `PY_CFLAGS` is `OPT` followed by the tree's
`CFLAGS` three times over: once as recorded by configure, once from the environment of `make` and
once as `EXTRA_CFLAGS`. GCC takes the last `-O` it is given. The recorded value is in
`sysconfig.get_config_var('PY_CFLAGS')`. A C extension built later compiles with the recorded
`CFLAGS` followed by the exported ones, and so at `-O2` as well; see
[Python, Perl, Haskell, Node and OCaml modules](../../../../docs/kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).

`--with-system-libmpdec` does not make a missing mpdecimal an error. configure warns, "no system
libmpdec found; falling back to bundled libmpdec", and builds the copy from its own source. The
`depends` line names mpdecimal, so it is installed before python3 builds. To confirm the build
used it, run `readelf -d` on `_decimal`'s `.so` under `lib-dynload`: it shows a `NEEDED` entry for
`libmpdec` when it did. `--with-system-expat` has no such fallback. configure links `pyexpat` with
`-lexpat` without checking, so a missing expat fails the build.

`ctypes.util.find_library()` looks in the directories musl's loader searches when ldconfig, a C
compiler and `ld` have given it nothing, which is every call on a machine with no compiler.
Without that, a module that loads a C library by name, such as pyudev or pyusb, does not import
there, while the same import works in the build tree. Test such a module on the image.

After the install, `build.sh` does three things:

- It removes `tkinter`, `idlelib`, `turtledemo`, `turtle.py` with its bytecode in `__pycache__`
  and the `idle3` commands. These need Tk, and [python3-tkinter](#port-python3-tkinter) ships them.
- It links `python` to `python3`, and its manual page, so that both names work.
- It writes the `EXTERNALLY-MANAGED` file.

The package is not reproducible. The optimised build compiles from the execution counts of the
training run, and those move from run to run with the string hash seed, the address-space layout,
the build's own parallel freezing and `sysconfig` steps, and the test cases that start threads or
subprocesses or read the clock; GCC's random names for the LTO sections in `libpython3.14.a` and
`python.o` add to it. Two builds of the recipe in the same tree differ in `libpython3.14.so.1.0`,
`libpython3.14.a`, `python.o` and extension modules under `lib-dynload`, and every port whose
`depends` closure reaches python3 gets a new
[package store](../../../../docs/kdos/03-architecture/packaging.md#the-package-store)
key whenever python3 is rebuilt. What pinning those inputs achieves, and what it leaves, is in
[python3 differs between two builds of the same tree](../../../../docs/kdos/06-reference/known-gaps.md#python3-differs-between-two-builds-of-the-same-tree).

The installed `config-3.14-*/Makefile` also depends on what the tree holds when python3 builds.
configure records as `PYTHON_FOR_REGEN` the first of `python3.14`, `python3.15`, `python3.13` and
so on down to `python3` and `python` that it finds on `PATH`, and `python3` when it finds none: so
`python3` in a build from empty, where `30_foundation` has no Python yet, and `python3.14` when
python3 is rebuilt over itself.

`series = 3.14`, on both recipes of the group, keeps the tree on Python 3.14. Python 3.15 removes
`PyWeakref_GetObject()`, `PyWeakref_GET_OBJECT()` and the `Py_GetPath()` family from its C API.
[python3-pyqt5](#port-python3-pyqt5) 5.15.11, the last PyQt5 release, calls
`PyWeakref_GetObject()` and does not build against 3.15, and the limited API it would need in its
place breaks its other casts. [python3-pyqt6](#port-python3-pyqt6) needs 6.12.1 with sip 6.17.

A 3.15 build also fails its own profile run in the build chroot, whose `/dev/pts` is empty: the
sqlite3 command-line completion tests, new in 3.15, open a pseudo-terminal. The port is listed in
`ports/holds-v0.3`.
