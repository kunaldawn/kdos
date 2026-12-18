## About

basu is [sd-bus]{.idx}, systemd's D-Bus client library, cut out of the systemd tree so that it
builds and runs without systemd. D-Bus is the message bus that programs on a Linux system use to
call each other.

basu installs the sd-bus headers under `<basu/…>`, such as `<basu/sd-bus.h>`, and programs link it
as `libbasu` through `basu.pc`. In KDOS those programs are:

- `kdos-tools`;
- the KDOS daemons (`kdos-powerd`, `kdos-settingsd`, `kdos-sysupdated`);
- three programs of `src/desktop`: the KRunner runner `kdos-runner`, the notifier `kdos-notice`
  and the firewall settings page `kcm-kdos-firewall`;
- `fprintd`, `libei`, `gamemode` and `cmus`.

KDOS has
[no systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager),
so this is the sd-bus every one of them gets.

## Flags

- `-Daudit=disabled` — Leave out support for `libaudit`, the Linux audit library, which is not a
  port.
- `-Dlibcap=enabled` — Link libcap, the library for capabilities, the pieces root's power is split
  into. Through it sd-bus reads the effective, permitted, inheritable and bounding capabilities
  of a peer, the program at the other end of a connection, into its credentials
  (`sd_bus_creds_has_effective_cap()` and the rest). Without it those queries have nothing to
  answer from. `enabled` makes a missing libcap an error, so the build cannot quietly
  produce a library without the feature.

## Notes

`meson setup` runs `getent passwd 65534` and `id -u nobody`, and warns that the local `nobody`
user has UID 99, not the 65534 the `nobody-user` option expects. The check only prints that
warning; the library built is the same.
