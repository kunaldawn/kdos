## About

bolt authorises Thunderbolt docks and disks. Many laptops' firmware requires that, and without bolt
a dock's ports stay dead. `boltd` applies the stored policy, and `boltctl` lists, enrols and
authorises devices.

## Flags

- `-Dman=true` — Stops without [asciidoc](#port-asciidoc). Upstream's `auto` would drop the manual
  pages in silence.
- `-Dprivileged-group=wheel` — The group in bolt's own polkit rule. `50-kdos.rules` is read first
  and
  [always asks for a password](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

## Notes

Only the system bus starts `boltd`. Upstream's udev rule asks systemd for it, which eudev ignores,
so `build.sh` adds two `Ping` calls that make the bus start it:

- `91-kdos-bolt.rules` sends one for each device added later. The rule must not start `boltd`
  itself: udevd kills what a rule leaves running.
- `43_boltd.sh` sends one at boot, because udev replays its events before the bus is up.
