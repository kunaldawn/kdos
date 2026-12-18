## About

libdrm is the library programs use to talk to the graphics drivers in the Linux kernel. The
kernel's graphics subsystem is called the Direct Rendering Manager (DRM), and its part that sets
display modes is called kernel mode setting (KMS). Programs reach both through ioctls,
device-specific requests made with the `ioctl` system call. libdrm is the user-space side of that:

- `libdrm` wraps the DRM and KMS ioctls (devices, connectors, modes, planes, buffers).
- One library per GPU family wraps that driver's own command-submission and memory ioctls.

Mesa's drivers, KWin's DRM backend, VA-API, Xwayland and every program that opens `/dev/dri` sit
on it. This build keeps the driver libraries for PC hardware and none of the ARM SoC ones.

## Flags

- `-D man-pages=enabled` — Builds the `drm(7)`, `drm-kms(7)` and `drm-memory(7)` manual pages and
  the section 3 pages for the core calls. They are generated with `rst2man`, from
  [python3-docutils](#port-python3-docutils). `enabled` makes a missing `rst2man` a configure
  error instead of a build with no pages.
- `-D valgrind=disabled` — Builds no Valgrind client annotations into `libdrm`.
  [valgrind](#port-valgrind) is installed in an earlier phase and is not in this port's `depends`,
  so on `auto` the result would follow what happened to be in the root.
- `-D cairo-tests=disabled` — Builds `modetest` without its cairo-drawn test patterns. On `auto`
  the result would follow whether [cairo](#port-cairo), built in the same phase, came first.
- `-D intel=enabled`, `-D amdgpu=enabled`, `-D radeon=enabled`, `-D nouveau=enabled`,
  `-D vmwgfx=enabled` — Builds `libdrm_intel`, `libdrm_amdgpu`, `libdrm_radeon` and
  `libdrm_nouveau`, the driver libraries Mesa's PC drivers link, and installs the VMware SVGA
  header `vmwgfx_drm.h`. `enabled` turns each from a probe into a requirement, so configure stops
  if one cannot be built. `libdrm_intel` needs [libpciaccess](#port-libpciaccess), which is why it
  is in `depends`. The ARM SoC families (omap, exynos, freedreno, tegra, vc4, etnaviv) are left at
  their defaults, which build none of them on x86.
- `-D install-test-programs=true` — Installs the test programs upstream builds. Among them are
  `modetest`, which lists every connector, encoder, CRTC, plane and mode the kernel exposes and
  can set a mode by hand, and `proptest`, `modeprint`, `vbltest` and `drmdevice`. Upstream's
  default is to build them and install none.
