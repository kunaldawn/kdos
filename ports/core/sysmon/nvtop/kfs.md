## About

nvtop shows the load, memory and processes of each GPU in a terminal. It reads the same `fdinfo`
files as [kdos-energyd](../../../../docs/kdos/04-programs/daemons.md#kdos-energyd), so the two
agree.

## Flags

- `-DNVIDIA_SUPPORT=OFF` — It loads a library of NVIDIA's own driver, which the tree cannot build.
- `-DMSM_SUPPORT=OFF`, `-DPANFROST_SUPPORT=OFF`, `-DPANTHOR_SUPPORT=OFF`, `-DV3D_SUPPORT=OFF`,
  `-DROCKCHIP_SUPPORT=OFF` — These chips are on Arm machines only.
- `-DASCEND_SUPPORT=OFF`, `-DTPU_SUPPORT=OFF`, `-DMETAX_SUPPORT=OFF`, `-DENFLAME_SUPPORT=OFF`,
  `-DIXML_SUPPORT=OFF`, `-DTENSTORRENT_SUPPORT=OFF` — Each needs its maker's library or driver, and
  none is a port.
- `-DUSE_LIBUDEV_OVER_LIBSYSTEMD=ON` — Find devices through [eudev](#port-eudev), even where a stray
  libsystemd is installed.
