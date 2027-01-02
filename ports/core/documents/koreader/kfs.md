## About
[KOReader]{.idx} is a reader for EPUB, PDF, DjVu, FB2, MOBI and comic books, made for e-ink devices. This
is its desktop build, with its own interface in an SDL3 window. Its `base` tree builds the libraries it
needs, and they are installed under `/usr/lib/koreader`.

## Flags
- `TARGET=` — empty means the desktop build, which upstream calls the emulator.
- `KODEBUG=` — empty means a release build; the default is a debug one.
- `TARGET_CFLAGS=` — removes `-march=native`.
- `QFLAGS=-fstack-clash-protection` — with `COMPAT_LDFLAGS`, brings in the tree's hardening, because
  `base` sets its own flags.
- `unset PKG_CONFIG_PATH` — without it k2pdfopt finds the system's Tesseract and Leptonica instead of
  the patched copies, and does not compile.

## Patches
- `koreader-sh-enable-ko-multiuser.patch` — keeps settings in `~/.config/koreader`, because the install directory is read-only.
- `koreader-sdl-app-id.patch` — sets the window's app id, which would otherwise be `luajit`.

## Notes
The second source is every download of `base`, packed by hand after
`make TARGET= KODEBUG= download-all`. Make it again for each version; see
[A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).

Translations are in `l10n`, which kpkg does not prune, so `build.sh` deletes them.

Upstream's desktop entry claims PNG, ZIP and HTML files. `build.sh` writes one that claims nothing.
