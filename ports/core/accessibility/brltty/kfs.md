## About
[BRLTTY]{.idx} is the screen reader of the text console. It drives a refreshable braille display
(a device that shows a line of braille on pins that rise and fall), speaks through a speech
synthesiser, or both.

It reads the Linux console through `/dev/vcsa`, so it covers the login prompt, a shell on another
virtual terminal and the installer. It does not read the graphical session. There the reader is
Orca, which reads the native applications. Orca reaches a braille display through BRLTTY's API,
BrlAPI, and its Python module. What is and is not read, how to turn it on and how its speech
reaches the sound card are in
[Braille and speech at a text console](../../../../docs/kdos/02-user-guide/accessibility.md#braille-and-speech-at-a-text-console).

The package installs:

- the `brltty` daemon (a program that runs in the background), with its three screen drivers and
  the eSpeak NG speech driver built in;
- its braille drivers and its other speech drivers, as loadable modules under `/usr/lib/brltty`;
- `libbrlapi` with its Python module;
- the polkit action and rule that admit a BrlAPI client;
- a service script, `65_brltty`.

## Flags
- `--disable-x` — Leaves out BRLTTY's X11 support. That is `xbrlapi`, the helper that tells
  BrlAPI which X window has the focus, and the `XWindow` braille driver, which draws a braille
  display in an X window. This desktop is not an X desktop, and no Xorg server is part of KDOS
  (see [No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)).
- `--enable-python-bindings` — Builds the `brlapi` Python module, which is how Orca drives a
  braille display. The module is written in Cython and compiled with
  [python3-cython](#port-python3-cython). When Cython or the Python environment is missing,
  configure (the script that inspects the system and prepares the build) only warns and builds
  without the module. So `build.sh` checks for `brlapi*.so` after the install and fails the build
  when it is absent.
- `--disable-java-bindings` — Together with the OCaml, Tcl, Lua, Emacs and Lisp switches after
  it, leaves out the bindings for the other languages BrlAPI can be called from. Nothing in the
  tree uses any of them.
- `--enable-liblouis` — Lets a contraction table be a [liblouis](#port-liblouis) table, named
  with the `louis:` prefix, as in `-c louis:en-ueb-g2.ctb`. Grade 2 and every other contracted
  braille comes from liblouis. Without it only BRLTTY's own few contraction tables exist (see
  [Contracted braille](../../../../docs/kdos/02-user-guide/accessibility.md#contracted-braille)).
- `--disable-gpm` — Leaves out mouse support through GPM, which is not a port.
- `--enable-i18n` — Given with `--enable-icu`, `--enable-polkit` and `--enable-expat`. In that
  order they allow translated messages, Unicode character handling through [icu](#port-icu),
  BrlAPI authorisation through [polkit](#port-polkit), and the XML parser for the CLDR tables
  through [expat](#port-expat). Each switch allows a feature and does not require it: configure
  builds without a feature whose library is missing. What makes each one certain is its port in
  `depends`, the recipe's list of ports that must be installed first.
- `--with-curses=ncurses` — Names the curses library that the TTY braille driver and
  `brltty-pty` use. BRLTTY's `ncursesw` choice includes `<ncursesw/ncurses.h>`, and this tree's
  ncurses installs its wide-character headers straight into `/usr/include`, so there is no
  `ncursesw` directory to include from.
- `--with-rgx-package=libpcre2-32` — Names the regular expression library: PCRE2's library for
  32-bit code units. Naming it stops configure from taking the first one it finds in its list,
  `libpcre2-32 libpcre32`.
- `--with-pcm-package=alsa` — Given with `--with-midi-package=alsa`. BRLTTY plays its alert
  tunes through ALSA, as PCM and as MIDI, rather than through OSS, the list's other entry.
- `--with-service-package=no` — Builds no system-service integration. Its one candidate on Linux
  is libsystemd, which KDOS does not have (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). Without it the
  daemon is an ordinary one that the service script supervises.
- `--without-libbraille` — Keeps out the driver for Libbraille, a third-party braille library
  that is not a port. configure registers that driver only when the library is found.
- `--without-espeak` — Given with `--without-flite`, `--without-mikropuhe`, `--without-swift` and
  `--without-theta`. Together they keep out the speech drivers for engines this tree does not
  carry. The old eSpeak driver needs its switch most. It links `-lespeak`, and configure would
  otherwise register it on the strength of the compatibility header that
  [espeak-ng](#port-espeak-ng) installs in `/usr/include/espeak`.
- `ac_cv_header_eci_h=no` — Keeps out the ViaVoice speech driver. That driver has no switch and
  is registered whenever an `eci.h` header is found, so this presets the answer to configure's
  search for the header.
- `ac_cv_lib_intl_main=no` — Answers configure's probe for a separate `libintl` with no, so the
  build never links the [libintl](#port-libintl) port when it happens to be installed. The
  gettext functions of [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library
  of KDOS, carry the translations.
- `--with-screen-driver=lx,em,tx,-all` — Builds the three screen drivers into the daemon: `lx`
  reads the Linux console, `em` (TerminalEmulator) reads a terminal run under `brltty-pty`, and
  `tx` reads a `tmux` session. A driver the list does not name is built as a loadable module
  unless the list ends in `-all`, which leaves every other one out. One of those is FileViewer,
  which links `-ltinfo`, a library this tree's ncurses does not build. The AtSpi2 driver, which
  would read a graphical desktop, is left out with them.
- `--with-speech-driver=eSpeak-NG` — Builds the eSpeak NG driver into the daemon. The name is
  matched case-sensitively against the directory under `Drivers/Speech`, and anything else is
  `unknown speech driver`. This list has no `-all`, so every other speech driver that configure
  registered is built as a module. One of them is SpeechDispatcher, which speaks through
  [speech-dispatcher](#port-speech-dispatcher).
- `INSTALL_ROOT=$PKG` — Names the staging directory, where the files are collected before they
  become a package. BRLTTY's makefiles read their own variable for it and not `DESTDIR`. Given
  `DESTDIR` instead, the install would write into the live root, outside the package.
- `CONFLIBDIR=:` — Sets the command that runs on the library directory after the API library is
  installed. configure writes `/sbin/ldconfig -n` for every Linux host without looking. `:` is
  the value it gives every other host, and it runs nothing. Nothing is lost, because musl's
  loader keeps no cache for `ldconfig` to rebuild.

The braille driver list is left at its default. That default builds every driver configure
registered as a loadable module under `/usr/lib/brltty`. Almost all of them speak to the display
through BRLTTY's own serial, USB, HID and Bluetooth code and need no library.

## Notes
The source is the release archive from brltty.app, not the tag archive from GitHub. The release
carries upstream's generated `configure`. The tag archive has none and needs `./autogen`, which
would generate it with this tree's autoconf and run `Tools/gendeps`, a Tcl script that opens every
source file to follow its includes. Upstream's `configure` calls `expr length`, a GNU extension
that POSIX `expr` does not have, so [coreutils](#port-coreutils) is in `depends`.

BrlAPI admits a client only when that client is allowed. Its default test is a key file plus
polkit, the service that decides whether a program may perform a privileged action. `make install`
writes neither half. The key file would be one secret copied into every image, so the port
installs only the polkit half, with `make install-polkit`. That half is the action
`org.a11y.brlapi.write-display` and upstream's rule, which grants the action to members of the
`brlapi` group and tests no session.

`postinstall.sh` creates that group the first time the package is installed and adds the desktop
account to it: the account the root's `passwd` numbers 1000, which is `kdos` in the image and the
owner on an installed machine, whose installer renamed `kdos` and kept its number. A user who is later removed from the group stays out across reinstalls.
Without the group every BrlAPI client is refused, Orca and `brltty-clip` included (see
[Programs that talk to BRLTTY](../../../../docs/kdos/02-user-guide/accessibility.md#programs-that-talk-to-brltty)).

The service script, `/etc/init.d/65_brltty.sh`, starts nothing until `/etc/brltty.conf` exists
and is not empty, and nothing installs that file. The reason is that an attached serial or USB
device is no sign of a braille display.

The script runs the daemon as root, because `/dev/vcsa` belongs to root and the `tty` group. It
also sets `KDOS_ALSA_DEFAULT=kdos_card`, so speech goes straight to the sound card when no
session's PipeWire is running. The eSpeak NG driver links [espeak-ng](#port-espeak-ng), which opens
the card for each utterance and closes it once the utterance has played, so BRLTTY holds the card
only while it speaks (see
[Turning BRLTTY on](../../../../docs/kdos/02-user-guide/accessibility.md#turning-brltty-on) and
[Speech and the sound card](../../../../docs/kdos/02-user-guide/accessibility.md#speech-and-the-sound-card)).

`make install` creates `/var/lib/BrlAPI`, the directory of BrlAPI's socket, with mode `1777`, and
`build.sh` sets it to `0755`, so the package installs no world-writable directory. The daemon
widens it to `1777` itself when it starts as root and the directory lacks those bits, so on a
machine where BRLTTY runs it is sticky and world-writable, like `/tmp`.
