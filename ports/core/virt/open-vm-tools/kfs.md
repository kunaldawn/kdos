## About

[open-vm-tools]{.idx} is VMware's guest software: the programs that run inside a virtual machine
(the guest) and connect it to the VMware product running it (the host).

`vmtoolsd` is its background service. The init script `58_vmtoolsd` starts it only in a VMware
guest. It does four things:

- it keeps the guest's clock with the host's;
- it reports the guest's name, addresses and OS to the host;
- it answers the host's power buttons;
- it sets the display layout the VMware window asks for.

Other programs come with it:

- `vmhgfs-fuse` mounts the host's shared folders
  (`vmhgfs-fuse .host:/ /mnt/hgfs -o allow_other`).
- `vmware-toolbox-cmd` reads and changes the service's settings.
- `vmware-checkvm` says whether this is a VMware guest.

## Flags

- `--without-x` — build none of the desktop half (`vmware-user`, copy and paste, drag and drop,
  the X11 resolution plugin). That half is X11 and GTK only, and on a Wayland session it would
  serve Xwayland's programs alone. The display follows the window through `resolutionKMS`
  instead.
- `--enable-resolutionkms` — with `--enable-vmwgfxctrl`: build the plugin that sets the display
  layout on the `vmwgfx` kernel driver, which KWin then follows, and `vmwgfxctrl`, a command that
  sets it by hand. Upstream enables the plugin only where it finds X.Org's vmware driver, so the
  port installs `/etc/vmware-tools/tools.conf` with `[resolutionKMS] enable=true`.
- `--without-pam` — with `--disable-vgauth` and `--without-xmlsec1`: leave out guest-operation
  authentication, the vSphere feature that runs a command in the guest under a user's password or
  a SAML token. It needs xmlsec1, which is not a port. It also needs a PAM service file, which
  `build.sh` removes, since without PAM linked nothing reads it.
- `--with-fuse=fuse3` — build `vmhgfs-fuse` and `vmware-vmblock-fuse` on [FUSE 3](#port-fuse),
  the library that lets an ordinary program provide a file system.
- `--with-tirpc` — take the RPC (remote procedure call) code the guest-info plugin uses from
  [libtirpc](#port-libtirpc). musl, the C library KDOS uses, has no Sun RPC of its own.
- `--without-kernel-modules` — build no kernel modules. Every module the guest needs
  (`vmw_vmci`, `vmw_balloon`, `vmwgfx`, `vmw_pvscsi`, `vsock`) is in the kernel already.
- `--without-icu` — with `--without-dnet`: build without ICU string conversion and without
  libdnet. Upstream has fallbacks for both.
- `--disable-deploypkg` — with `--disable-containerinfo`, `--disable-servicediscovery`,
  `--disable-salt-minion` and `--disable-libappmonitor`: leave out vSphere's guest customisation,
  container and service inventories, Salt and the application monitor, all for managed servers.
- `--disable-tests` — with `--disable-docs`: build no unit tests, which need CUnit, and no API
  reference.
- `--disable-werror` — with `--disable-glibc-check`: the first switch comes from `musl.patch`,
  and the second stops `configure` refusing a C library that is not glibc.
- `--disable-static` — build no static copies of the libraries.

## Notes

The tarball is upstream's release, and upstream names it
`open-vm-tools-<version>-<build>.tar.gz`. The recipe's `_build` helper carries the build number,
and the cached file drops it.
