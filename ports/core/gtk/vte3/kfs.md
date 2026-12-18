## About

VTE is GNOME's terminal emulator widget: a GTK widget that runs a program on a pseudo-terminal and
draws its screen. An application that wants a terminal inside its window uses it.

This port builds it for both toolkits: `libvte-2.91.so` for [gtk3](#port-gtk3) and
`libvte-2.91-gtk4.so` for [gtk4](#port-gtk4).

In the tree, these use it:

- [geany](#port-geany), for its terminal pane;
- [qemu](#port-qemu)'s GTK display (built `--enable-vte`, for its text consoles);
- [virt-manager](#port-virt-manager);
- [remmina](#port-remmina).

The desktop's terminal, [Konsole](#port-konsole), does not use VTE. It has its own emulator.

## Flags

- `--wrap-mode=nodownload` — Never download a meson subproject, which is a copy of another project
  that meson can fetch and build inside this one. The release tarball carries simdutf, fast_float
  and fmt under `subprojects/`. simdutf and fast_float are used from those copies, since neither is
  a port. The configure takes [fmt](#port-fmt) from its port in preference to the copy, and uses
  its headers only.
- `-Dgtk3=true`, `-Dgtk4=true` — Build both widgets from one source tree. Both are upstream's
  defaults.
- `-Dgir=true`, `-Dvapi=true` — Generate the introspection data and the Vala bindings for both.
  Python, JavaScript and Vala programs use the widget through them. Both are upstream's defaults.
- `-Dgnutls=true` — Encrypt the scrollback that VTE spills to disk, with
  [gnutls](#port-gnutls). Without it every terminal opens with the warning "GnuTLS not enabled;
  data will be written to disk unencrypted!".
- `-Dicu=true` — Support legacy character sets, other than UTF-8, through [icu](#port-icu).
- `-Dfribidi=true`, `-Da11y=true` — Build bidirectional text, through [fribidi](#port-fribidi),
  and the accessibility interface. Both are upstream's defaults.
- `-D_systemd=false` — Build without libsystemd. Upstream's default is on, and then VTE places
  each child program in a systemd scope of its own over D-Bus. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-Dterminfo=false` — Install no terminfo entry of VTE's own. The option is experimental and off
  by default.
- `-Dapp=false` — Build neither of the test terminals, `vte-2.91` and `vte-2.91-gtk4`, which
  upstream builds by default.
- `-Dglade=false` — Install no catalogue file for the Glade interface designer, which is not a
  port.
- `-Ddbg=false` — Build no extra debugging code. It is upstream's default.

## Patches

- `fix-W_EXITCODE.patch` — Defines the macro `W_EXITCODE(ret, sig)` as `((ret) << 8 | (sig))` in `src/widget.cc` when the C library does not define it. VTE uses the macro to report a child killed with `SIGKILL` when the widget is destroyed. musl's `<sys/wait.h>` has no such macro, and the file does not compile without it.
