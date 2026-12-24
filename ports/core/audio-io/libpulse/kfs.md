## About

[PulseAudio]{.idx} is a sound server: a background program that mixes the sound of every
application and sends it to the sound card. Its source builds two halves, the server and the
client code that applications use to talk to it. libpulse is the client half and nothing else:

- the `libpulse`, `libpulse-simple` and `libpulse-mainloop-glib` libraries;
- `pactl`, a command that inspects and controls the server;
- `pacat`, which plays and records raw audio, with its `paplay`, `parec`, `parecord` and `pamon`
  links.

The server on KDOS is `pipewire-pulse`, which speaks the same protocol on
`$XDG_RUNTIME_DIR/pulse/native`. A program written for PulseAudio therefore links this library and
talks to PipeWire without knowing it; see
[Audio](../../../../docs/kdos/03-architecture/session.md#audio).

## Flags

- `LDFLAGS="$LDFLAGS -lintl"` — Links `libintl`, the message-translation library, by name. The
  PulseAudio source has no switch to leave translation out. Its probe finds the `dgettext()` of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, and adds
  no library. The `gettext` port's `libintl.h`, however, renames every call to
  `libintl_dgettext`, which only the `libintl` port defines, so without this flag the first
  program fails to link. The flag rides `LDFLAGS` because `-Dc_link_args` would replace the build
  environment's `LDFLAGS` rather than add to them.
- `-Ddaemon=false` — Builds no server. `-Ddaemon=true` would install a second PulseAudio server
  that fights `pipewire-pulse` for the socket.
- `-Dclient=true` — Builds the client libraries and utilities. This is upstream's default, named
  because it is the half this port exists for.
- `-Ddoxygen=false`, `-Dtests=false`, `-Dgcov=false` — Builds no API reference, no unit tests and
  no coverage instrumentation.
- `-Dman=true` — Builds the manual pages of the client tools. They are converted from XML by
  upstream's `xmltoman`, a Perl script using `XML::Parser`, which is why `perl` and
  `perl-xml-parser` are dependencies.
- `-Dipv6=true` — Lets a client reach a server address given as an IPv6 host.
- `-Ddbus=enabled` — Lets a client notice a PulseAudio server that appears on the session or
  system bus. D-Bus is the message bus that programs use to call one another. `enabled` makes a
  missing `dbus` a setup error.
- `-Dglib=enabled` — Builds `libpulse-mainloop-glib`, the GLib main-loop adapter most graphical
  consumers link.
- `-Dasyncns=disabled` — Resolves server host names synchronously instead of through
  `libasyncns`, which the tree does not carry.
- `-Dgtk=disabled` — Leaves GTK 3 out. It is used only by one of the unit tests, which are off.
- `-Dx11=disabled` — Leaves out `pax11publish` and the client's reading of the server address and
  cookie from X11 root-window properties. The session is Wayland; see
  [no Xorg server](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).
- `-Dsystemd=disabled`, `-Delogind=disabled`, `-Dconsolekit=disabled` — Turns off the three
  session trackers, the services that know who is logged in. They feed only the daemon's
  `module-systemd-login` and `module-console-kit`, and meson reads the options only inside its
  daemon section. With `-Ddaemon=false`, none of them builds or links anything whatever its
  value. They are named off for the reason in the note below. KDOS has
  [no systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager);
  its session tracker, [elogind](#port-elogind), is something only a server would use.
- `-Doss-output=disabled` — Builds no `padsp`, the `LD_PRELOAD` wrapper that turns OSS calls into
  PulseAudio ones. An `LD_PRELOAD` wrapper is a library loaded into a program ahead of the others
  so that it can intercept calls. `padsp` resolves the functions it passes through by their
  large-file alias names, which musl does not export.
- `-Dalsa=disabled`, with `-Davahi`, `-Dbluez5`, `-Dbluez5-gstreamer`, `-Dfftw`, `-Dgsettings`,
  `-Dgstreamer`, `-Djack`, `-Dlirc`, `-Dopenssl`, `-Dorc`, `-Dsamplerate`, `-Dsoxr`, `-Dspeex`,
  `-Dtcpwrap`, `-Dudev` and `-Dwebrtc-aec`, all `=disabled` — Turns off features that all belong
  to the daemon or its modules: card access, network discovery, Bluetooth, the equalizer,
  resamplers, echo cancellation and the rest. With the daemon off they have nothing to build.
  They are named all the same, for the reason in the note below.
- `-Dvalgrind=disabled` — Leaves out the Valgrind memcheck annotations. The code shared with the
  client libraries compiles them in when `valgrind/memcheck.h` is found.
- `-Dbashcompletiondir=/usr/share/bash-completion/completions`,
  `-Dzshcompletiondir=/usr/share/zsh/site-functions` — Fixes where the `pactl` and `pacat`
  shell completions go. Left empty, the bash directory is read from `bash-completion`'s
  `pkg-config` file when that port happens to be installed first.

## Notes

- **Every feature is named rather than left to `auto`.** A feature left on `auto` is built or
  not according to what is installed when the port builds. Named `enabled`, a feature whose
  library is missing fails the setup instead of producing a narrower `libpulse` without a word.
  Named `disabled`, it stays off whatever else happens to be installed.
