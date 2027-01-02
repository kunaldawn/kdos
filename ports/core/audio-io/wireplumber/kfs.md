## About

WirePlumber is PipeWire's session manager: it finds the devices, links each stream to one and
restores volumes. Without it PipeWire plays nothing. See
[Audio](../../../../docs/kdos/03-architecture/session.md#audio).

## Flags

- `-Dsystem-lua=true` — the bundled Lua is a subproject the build cannot download.
- `-Dsystem-lua-version=5.5` — stop without Lua 5.5; `auto` would take an older one.
- `-Delogind=enabled` — give Bluetooth audio to the user in front of the machine.

## Notes

`kdos-oomd` protects `wireplumber` by its exact name. See
[Daemons](../../../../docs/kdos/04-programs/daemons.md#kdos-oomd).
