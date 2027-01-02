## About

switcheroo-control tells a launcher which graphics cards a machine has and how to start a program on
each. KIO's "run on the discrete GPU" and `switcherooctl launch` read it.

## Flags

- `-Dsystemdsystemunitdir=/usr/lib/systemd/system` — Left empty, meson asks `systemd.pc` and stops.
  `build.sh` deletes the unit.
- `-Dlibdrm=enabled`, `-Dlibdrm_amdgpu=enabled`, `-Dlibdrm_nouveau=enabled`, `-Ddrm_xe=enabled` —
  Builds the probes that find a discrete card; upstream drops a probe whose library is missing.

## Notes

The probes need [libdrm](#port-libdrm), so the port is in `42_graphics` and not with the hardware
services of `41_system`.

The init script skips a machine with one graphics card.
