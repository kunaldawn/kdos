## About

[open-vm-tools]{.idx} connects a VMware guest to its host: the clock, the power buttons, the size of
the display and shared folders. The init script `58_vmtoolsd` starts its daemon, `vmtoolsd`, only in
a VMware guest.

## Flags

- `--without-x` — no copy and paste or drag and drop, which are X11 and GTK only.
- `--enable-resolutionkms`, `--enable-vmwgfxctrl` — set the display size on the kernel's `vmwgfx`
  driver, which KWin follows.
- `--without-pam`, `--disable-vgauth`, `--without-xmlsec1` — no commands run from the host as a
  user; xmlsec1 is not a port.
- `--with-fuse=fuse3` — build the shared folders on [fuse](#port-fuse).
- `--with-tirpc` — musl has no Sun RPC.
- `--without-kernel-modules` — the kernel has them all.
- `--without-icu`, `--without-dnet` — use upstream's fallbacks.
- `--disable-deploypkg`, and the four after it — features for managed servers.
- `--disable-glibc-check` — configure otherwise refuses musl.

## Notes

- Upstream turns the display plugin on only where it finds X.Org's driver. Keep `tools.conf`, which
  turns it on.
- `--disable-werror` exists only through `musl.patch`.
- The download's name has a build number. Change `_build` with the version.
