## About

nvtop is a `top` for GPUs: a terminal program that shows each graphics card's load, memory and
clock, and the processes using it. For AMD and Intel GPUs it reads per-process engine time from
the DRM `fdinfo` files under `/proc/<pid>/fdinfo`. The GPU column of
[kdos-energyd](../../../../docs/kdos/04-programs/daemons.md#kdos-energyd) reads the same source,
so the two agree.

The install puts upstream's `nvtop.desktop` in place, and `build.sh` then writes over it with the
recipe's own entry. That entry opens nvtop in a terminal from the menu as *GPU Monitor*.

## Flags

nvtop reads each kind of GPU through a backend, a reader for that GPU's driver, and each backend
has a build switch. Upstream turns most backends on by default for Linux, so each is named here.
The binary then carries readers only for the drivers an x86-64 KDOS machine can have
([x86-64 only](../../../../docs/kdos/06-reference/known-gaps.md#x86-64-only)).

- `-DNVIDIA_SUPPORT=OFF` — Leaves out the NVIDIA backend, which loads NVML from NVIDIA's
  proprietary driver. That driver is not something this tree can build, so the backend would have
  nothing to load.
- `-DAMDGPU_SUPPORT=ON` — Reads AMD GPUs through the `amdgpu` kernel driver and
  [libdrm](#port-libdrm).
- `-DRADEON_SUPPORT=ON` — Reads older ATI and AMD GPUs through the `radeon` kernel driver.
- `-DINTEL_SUPPORT=ON` — Reads Intel GPUs through the `i915` and `xe` kernel drivers.
- `-DMSM_SUPPORT=OFF`, `-DPANFROST_SUPPORT=OFF`, `-DPANTHOR_SUPPORT=OFF`, `-DV3D_SUPPORT=OFF` —
  Leave out the readers for the Adreno (`msm`), Mali (`panfrost`, `panthor`) and Raspberry Pi
  (`v3d`) drivers, which exist only on Arm systems.
- `-DROCKCHIP_SUPPORT=OFF` — Leaves out the Rockchip NPU reader, which upstream enables only on
  Arm Linux. An NPU is a neural processing unit, a chip for machine-learning work.
- `-DASCEND_SUPPORT=OFF`, `-DTPU_SUPPORT=OFF`, `-DMETAX_SUPPORT=OFF`, `-DENFLAME_SUPPORT=OFF`,
  `-DIXML_SUPPORT=OFF` — Leave out the readers for Huawei Ascend NPUs (through `libdcmi.so` from
  the Ascend driver), Google TPUs (through `libtpuinfo.so`), MetaX GPUs (through `libmxsml`),
  Enflame GCUs (through `libefml`) and Iluvatar CoreX GPUs (through `libixml`). Each vendor
  library comes from a vendor driver stack that is not a port.
- `-DTENSTORRENT_SUPPORT=OFF` — Leaves out the reader for Tenstorrent accelerators. It reads them
  through the out-of-tree `tt-kmd` kernel driver, which the tree's kernel does not carry.
- `-DUSE_LIBUDEV_OVER_LIBSYSTEMD=ON` — Discover devices through libudev, which
  [eudev](#port-eudev) provides, even if a libsystemd is found. KDOS has no systemd
  ([principles](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). With the switch
  the build cannot pick up a stray libsystemd. With neither library it fails, since the AMD and
  Intel backends need one of them.
