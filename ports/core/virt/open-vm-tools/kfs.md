## About

[open-vm-tools]{.idx} is VMware's guest software. `vmtoolsd`, which the init script `58_vmtoolsd`
starts only in a VMware guest, keeps the guest's clock with the host's, reports its name,
addresses and OS to the host, answers the host's power buttons, and sets the display layout the
VMware window asks for. `vmhgfs-fuse` mounts the host's shared folders
(`vmhgfs-fuse .host:/ /mnt/hgfs -o allow_other`), `vmware-toolbox-cmd` reads and changes the
service's settings, and `vmware-checkvm` says whether this is a VMware guest.

## Flags

- `--without-x` — build none of the desktop half (`vmware-user`, copy and paste, drag and drop,
  the X11 resolution plugin). It is X11 and GTK only, and on a Wayland session it would serve
  Xwayland's programs alone. The display follows the window through `resolutionKMS` instead.
- `--enable-resolutionkms` — with `--enable-vmwgfxctrl`: the plugin that sets the layout on the
  `vmwgfx` kernel driver, which KWin then follows, and `vmwgfxctrl`, which sets it by hand.
  Upstream enables the plugin only where it finds X.Org's vmware driver, so the port installs
  `/etc/vmware-tools/tools.conf` with `[resolutionKMS] enable=true`.
- `--without-pam` — with `--disable-vgauth` and `--without-xmlsec1`: no guest-operation
  authentication, the vSphere feature that runs a command in the guest under a user's password or
  a SAML token. It needs xmlsec1, which is not a port, and a PAM service file `build.sh` removes,
  since without PAM linked nothing reads it.
- `--with-fuse=fuse3` — `vmhgfs-fuse` and `vmware-vmblock-fuse` on [FUSE 3](#port-fuse).
- `--with-tirpc` — the RPC code the guest-info plugin uses, from [libtirpc](#port-libtirpc): musl
  has no Sun RPC.
- `--without-kernel-modules` — every module the guest needs (`vmw_vmci`, `vmw_balloon`,
  `vmwgfx`, `vmw_pvscsi`, `vsock`) is in the kernel already.
- `--without-icu` — with `--without-dnet`: no ICU string conversion and no libdnet, for which
  upstream has fallbacks.
- `--disable-deploypkg` — with `--disable-containerinfo`, `--disable-servicediscovery`,
  `--disable-salt-minion` and `--disable-libappmonitor`: vSphere's guest customisation, container
  and service inventories, Salt and the application monitor, all for managed servers.
- `--disable-tests` — with `--disable-docs`: no unit tests, which need CUnit, and no API
  reference.
- `--disable-werror` — with `--disable-glibc-check`: the first comes from `musl.patch`, and the
  second stops `configure` refusing a C library that is not glibc.
- `--disable-static` — no static copies of the libraries.

## Notes

The tarball is upstream's release, named `open-vm-tools-<version>-<build>.tar.gz`; the recipe's
`_build` helper carries the build number and the cached file drops it.
