## About
[calibre]{.idx} manages a library of e-books. It catalogues them, converts between formats such as
EPUB, AZW3, MOBI and PDF, fetches news and metadata, and sends books to readers.

The port installs calibre's three windows: the library (`calibre`), the `ebook-viewer` and the
`ebook-edit` editor. It also installs calibre's command-line tools (`ebook-convert`, `calibredb`
and the rest).

calibre is written in Python on PyQt6, the Python interface to the Qt 6 toolkit, with extensions
in C and C++. Some of the Python modules it needs are not ports of their own in the tree. Those
come from a
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), an archive of
dependencies made in advance so that the build needs no network.

## Flags
- `XXHASH_LINK_SO=1` — An environment variable read by the bundled `xxhash` module's `setup.py`.
  It tells the module to link the system [xxhash](#port-xxhash) library instead of compiling the
  copy of that library's C source the module carries.
- `CALIBRE_CONFIG_DIRECTORY="$SRC_ROOT/calibre-config"` — Says where calibre keeps its
  configuration directory. The build imports calibre, and calibre creates that directory on
  import. This setting keeps the directory inside the work tree rather than at
  `/tmp/calibre-install-config`, where `setup/install.py` puts it when the variable is unset.
- `QT_QPA_PLATFORM=offscreen` — Runs Qt with no display during the build.
- `CFLAGS="${CFLAGS/-std=gnu11/}"` — Removes the tree's C standard from `CFLAGS` for
  `setup.py install`. calibre's `setup/build.py` adds the environment's `CFLAGS` to the flags of
  every extension it compiles, the C++ ones included, and `-std=gnu11` is not a valid standard
  for C++. See
  [C flags handed to the C++ compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#c-flags-handed-to-the-c-compiler).
- `--staging-root="$PKG/usr"` — Writes the files under the package directory, laid out for
  `--prefix=/usr`. Without it `setup/install.py` takes the prefix itself as the staging root and
  writes into `/usr` of the build root.
- `--no-postinstall` — Skips upstream's post-install step. That step writes shell completions,
  installs desktop entries, icons and MIME types through xdg-utils, and writes an uninstaller
  script. `build.sh` installs the entries, icons and MIME types into the package itself.

## Patches
- `0001-calibre-no-update.patch` — Empties the loop of the background thread in `src/calibre/gui2/update.py` that checks for a new calibre release and for plugin updates, so neither check is ever made. The thread still runs, and only waits.
- `0002-calibre-use-make.patch` — In `setup/build.py`, adds `-GUnix Makefiles` to the CMake command that configures calibre's headless Qt platform plugin. The step runs `make` straight after that command, and without the switch the generator would follow `CMAKE_GENERATOR` from the environment.
- `netifaces-msghdr.patch` — Applied to the bundled `netifaces` module, not to calibre. It initialises a `struct msghdr` in `netifaces.c` by field name instead of by position. musl's `msghdr` has padding members that glibc's does not have, so the positional form puts the values in the wrong fields and does not compile.

## Notes
**The vendor bundle.** The bundle, `calibre-vendor-<version>.tar.xz`, holds source distributions
only. The recipe sets `vendoring = python` with `pyrequirements = no`, `pyruntime = no` and an
explicit `pypackages` list. With those settings `ports/fetch` downloads the modules named in the
list without resolving their runtime dependencies (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).
It also adds the build backends those source distributions declare.

The modules that more than one program uses are ports instead: lxml, Pillow, psutil, Pygments,
dateutil, six, html5lib, fontTools, PyQt6 and the rest in `depends`. So are the build backends.
pip runs with `--no-build-isolation` and builds with the installed backends, not the copies in
the bundle. html5-parser is a source of its own, pinned in the recipe's `_html5parser`.

**Two modules are changed first.** `build.sh` unpacks two of the bundled modules and changes them
before it installs them:

- apsw's `setup.apsw` is deleted. That file tells apsw's build to download the matching SQLite
  source and compile it in. Without the file, apsw links the [sqlite](#port-sqlite) port. apsw's
  version names the SQLite release it is written for, so its pin in `pypackages` follows the
  `sqlite` port's version.
- netifaces gets the patch above.

**Reading aloud.** calibre reads aloud through Qt Speech and [speech-dispatcher](#port-speech-dispatcher).
`0003-calibre-disable-piper.patch` leaves out `piper`, calibre's built-in neural text-to-speech.
`piper` calls `espeak_TextToPhonemesWithTerminator()`, which the release of
[espeak-ng](#port-espeak-ng) the tree builds does not declare, and its voices are downloaded on
first use. The patch also keeps `piper`'s module out of the import test when `SKIP_SPEECH_TESTS`
is set.

**The grammar checker.** The `seq2seq` extension is the model runner behind calibre's grammar
checker. It links [onnxruntime](#port-onnxruntime), which `pkg-config` finds as
`libonnxruntime`. The extension is on the list of extensions the build requires, so `onnxruntime`
is in `depends`.

**Where the bundled modules go.** They are installed with `--target` into a directory of the
build's own. That directory is then put on `PYTHONPATH` for `setup.py install`, because its `gui`
step imports calibre and calibre imports the modules. `setup.py install` empties calibre's
library directory, `/usr/lib/calibre`, before it fills it, so the modules are copied into that
directory afterwards. calibre's launchers put `/usr/lib/calibre` first on `sys.path`, the list
of directories Python searches for modules, so calibre finds them there. None of these modules
is a path in `site-packages` that another package could also own.

Bytecode, the compiled form Python caches in `.pyc` files, is compiled once at the end, with
`compileall -s "$PKG" -p /`, so each `.pyc` records the path it is installed at.

**Nothing reaches the network.** The release tarball already carries the generated resources the
install needs: the compiled viewer and editor scripts, MathJax, the hyphenation dictionaries, the
iso-codes tables and fonts. `setup.py install` runs only its `build` and `gui` steps.

**The desktop entries.** `build.sh` writes the three desktop entries. Each program sets its
Wayland app id from its entry's name, and the entries' `StartupWMClass` lines match that id. Only
the viewer claims the e-book MIME types, so a book opens in the viewer and PDF stays with the
document viewer.

**`runtime = fonttools`.** calibre subsets the fonts it embeds in a converted book:
`calibre/utils/fonts/subset.py` and `metadata.py` import `fontTools`. They do so inside
functions, which the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
record does not read. [fonttools](#port-fonttools) is a build-only port. Without the word in
`runtime`, a prebuilt install would leave it out and a conversion that embeds fonts would fail.
