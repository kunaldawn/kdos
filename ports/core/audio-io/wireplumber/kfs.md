## About
WirePlumber is PipeWire's session manager: the policy half of the audio stack. PipeWire is the
server that carries the sound, and WirePlumber decides where it goes. It:

- finds sound cards, cameras and Bluetooth devices and creates their nodes, which is how PipeWire
  represents a device or a stream;
- decides which sink (an output) or source (an input) a new stream is linked to;
- picks a Bluetooth headset's profile;
- remembers and restores volumes.

Its policy is written in Lua scripts, which an embedded Lua interpreter runs.

[pipewire](#port-pipewire) is built with no session manager of its own, and its daemon routes
nothing without one. So on KDOS, WirePlumber is what makes sound work at all. The session starts
it right after `pipewire` and before `pipewire-pulse`; see
[Audio](../../../../docs/kdos/03-architecture/session.md#audio).

## Flags
- `-Dsystem-lua=true` — Links the tree's [lua](#port-lua). Otherwise upstream builds the copy of
  Lua it bundles as a meson subproject and links it statically. That would put a second Lua on the
  image, and it needs a subproject the offline build does not fetch.
- `-Dsystem-lua-version=5.5` — Looks for Lua 5.5 by name, through the `lua5.5.pc` the lua port
  installs, and stops the configure step if it is missing. Left at `auto`, upstream tries 5.5, 5.4
  and 5.3 in turn and builds against the first it finds. A missing 5.5 would then give a
  WirePlumber linked to an older Lua, with no error.
- `-Delogind=enabled` — Builds `libwireplumber-module-logind` against
  [elogind](#port-elogind)'s `libelogind`. elogind is the service that tracks who is logged in. A
  seat is one set of screen, keyboard and mouse. The module reports whether the user running
  WirePlumber has the active session on a seat, and the Bluetooth monitor follows it. With seat
  monitoring on, which is upstream's default, Bluetooth audio devices are taken by the user at the
  machine and released when that user's session goes to the background. After a user switch, the
  headset therefore moves to the session now in front. `enabled` makes a missing elogind a setup
  error, where `auto` would turn the module off without a word.
- `-Dsystemd=disabled` — Builds no systemd units and does not use `libsystemd`. KDOS has no
  systemd, and logind comes from elogind through the flag above.
- `-Ddoc=disabled` — Builds no documentation.
- `-Dtests=false` — Builds no test suite.
- `-Dintrospection=disabled` — Generates no GObject introspection bindings for `libwireplumber`.
  These are the descriptions that let other programming languages call a C library.

## Notes
`kdos-oomd` is the KDOS daemon that chooses what to kill when memory runs out. It protects some
processes by name, and it names `wireplumber` on its own. It has to, because the `pipewire` prefix
that covers `pipewire` and `pipewire-pulse` does not match it. WirePlumber needs the protection
because killing it leaves a running graph with nothing routed. See
[Daemons](../../../../docs/kdos/04-programs/daemons.md#kdos-oomd).
