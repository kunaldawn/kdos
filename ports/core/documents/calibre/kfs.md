## About
[calibre]{.idx} manages a library of e-books: it converts between formats, fetches metadata and sends
books to readers. The port installs the library, the viewer, the editor and the command-line tools. It
is Python on PyQt6. The modules that only calibre needs are in the vendor bundle.

## Flags
- `XXHASH_LINK_SO=1` — links the [xxhash](#port-xxhash) port, not the module's own copy.
- `CFLAGS="${CFLAGS/-std=gnu11/}"` — calibre gives `CFLAGS` to its C++ extensions too.
- `CALIBRE_CONFIG_DIRECTORY="$SRC_ROOT/calibre-config"` — importing calibre creates this directory, by
  default in `/tmp`.
- `--staging-root="$PKG/usr"` — without it the install writes into the build root's `/usr`.
- `--no-postinstall` — upstream's step runs xdg-utils and writes an uninstaller.

## Patches
- `0001-calibre-no-update.patch` — never checks for a new calibre or plugin release.
- `0002-calibre-use-make.patch` — asks CMake for makefiles, because the next step runs `make`.
- `netifaces-msghdr.patch` — fills `struct msghdr` by field name; musl's has padding, and the positional form does not compile.

## Notes
apsw's version follows the [sqlite](#port-sqlite) port: bump its pin in `pypackages` with it. `build.sh`
deletes `setup.apsw`, which would download and compile another SQLite.

Copy the bundled modules after `setup.py install`, which empties `/usr/lib/calibre` first.

Keep `runtime = fonttools`. calibre imports it inside functions, where kpkg does not see it, and
embedding fonts in a book fails without it.

[onnxruntime](#port-onnxruntime) is required by the grammar checker's extension. Reading aloud goes
through [speech-dispatcher](#port-speech-dispatcher); piper is patched out because the
[espeak-ng](#port-espeak-ng) release lacks a function it calls.

Only the viewer's desktop entry claims e-book types.
