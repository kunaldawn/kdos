## About

[BRLTTY]{.idx} is the screen reader of the text console: it drives a braille display, speaks through
eSpeak NG, or both. Orca reaches a braille display through its BrlAPI. See
[Braille and speech at a text console](../../../../docs/kdos/02-user-guide/accessibility.md#braille-and-speech-at-a-text-console).

## Flags

- `--enable-liblouis` — contracted braille, such as Grade 2, comes from liblouis tables.
- `--with-curses=ncurses` — `ncursesw` would include from a `<ncursesw/>` directory that this tree's ncurses lacks.
- `--without-espeak` — espeak-ng's compatibility header would otherwise register the old eSpeak driver.
- `ac_cv_header_eci_h=no` — the ViaVoice driver has no switch of its own.
- `ac_cv_lib_intl_main=no` — keeps libintl out when it happens to be installed.
- `--with-screen-driver=lx,em,tx,-all` — `-all` leaves out FileViewer, which links a `-ltinfo` that does not exist here.
- `--with-speech-driver=eSpeak-NG` — the name is case-sensitive.

## Notes

- Use the release archive from brltty.app. The GitHub tag has no `configure`. That script calls the
  GNU `expr length`, so coreutils is in `depends`.
- `--enable-python-bindings`, `--enable-icu`, `--enable-polkit` and `--enable-expat` only warn when
  their library is missing. `depends` keeps them, and `build.sh` checks for the Python module.
- The makefiles read `INSTALL_ROOT`. With `DESTDIR` the install writes into the live root.
- `CONFLIBDIR=:` stops the install from running `/sbin/ldconfig`.
- BrlAPI refuses every client without the polkit rule and the `brlapi` group that `postinstall.sh`
  creates; `make install` writes neither. Ship no key file in their place: it would be the same secret on
  every machine.
