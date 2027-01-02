## About
basu is [sd-bus]{.idx}, systemd's D-Bus client library, cut out so that it builds
[without systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).
The KDOS daemons and `kdos-tools` link it, and so do fprintd, libei and gamemode.

## Flags
- `-Daudit=disabled` — libaudit is not a port.
- `-Dlibcap=enabled` — Without [libcap](#port-libcap) sd-bus cannot tell which capabilities a caller has.

## Notes
The headers are under `<basu/…>`, such as `<basu/sd-bus.h>`, and the pkg-config name is `basu`.
