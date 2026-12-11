## About

libxkbcommon is the library that works out what each key on a keyboard means. It does two jobs:

- It compiles a keyboard description (rules, model, layout, variant, options) from the
  [xkeyboard-config](#port-xkeyboard-config) database into a keymap.
- It turns key codes into key symbols and text as modifiers and layout groups change.

Every Wayland compositor and client that reads a keyboard uses it, so it sits under the whole
desktop: [KWin](#port-kwin) links it, as do GTK, Qt, the browsers and most of the other ports
that depend on it. A layout it cannot compile makes the compositor fall back to US for the whole
session, the lock screen's password prompt included.

It also installs `libxkbregistry`, which lists the layouts and options the database offers (built
on [libxml2](#port-libxml2)), and the `xkbcli` tools.

[kbd](#port-kbd) builds against it too. That places kbd, and [kdos-tools](#port-kdos-tools)
after it, in `42_graphics`; see
[Build phases are named, banded and closed](../../../../docs/kdos/01-philosophy/decisions.md#build-phases-are-named-banded-and-closed)
for that edge.

## Flags

- `-Denable-wayland=true` — Build the Wayland `xkbcli` programs: `xkbcli interactive-wayland`,
  which prints what each key press resolves to under a Wayland compositor, and
  `xkbcli dump-keymap-wayland`, which prints the keymap the compositor sends. They need
  [wayland](#port-wayland) and [wayland-protocols](#port-wayland-protocols), and the configure
  step stops if either is missing.
- `-Denable-x11=true` — Build `libxkbcommon-x11`, which reads the keymap from an X server over
  `xcb-xkb`, from [libxcb](#port-libxcb), and the `xkbcli interactive-x11` and
  `xkbcli dump-keymap-x11` tools. Qt's xcb platform plugin needs the library for every Qt program
  that runs under Xwayland.
- `-Denable-docs=false` — Build no API documentation.

## Notes

The path to the layout database is compiled into the library. The configure step reads the path
from xkeyboard-config's pkg-config file, a small file a package installs to tell other builds
where its parts are. When that file is missing, configure compiles in the legacy X11 path
instead, with no error. xkeyboard-config therefore has to be installed before this port is
built, which its place in `depends` ensures.
