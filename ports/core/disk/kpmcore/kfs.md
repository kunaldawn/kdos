## About
KPMcore reads, resizes and formats partitions for [partitionmanager](#port-partitionmanager), which the
installer opens for a layout by hand. A helper runs the commands as root.

## Flags
- `-D PARTMAN_SFDISKBACKEND=ON` — The only real backend; without it no disk is found.
- `-D PARTMAN_DUMMYBACKEND=OFF` — No invented disk.

## Notes
- **The helper looks in `/usr/bin` before `/usr/sbin`**, so a toybox applet wins over the real tool.
- **A filesystem needs its tools installed**, so they are in `depends`.
- **An inactive session is refused.** An active one needs an administrator's password, except on the
  live medium.
