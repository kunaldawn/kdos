## About
[fwupd]{.idx} updates device firmware, the software stored inside a device. It is a daemon (a
program that runs in the background) and a client, `fwupdmgr`. The updates come from the LVFS,
the Linux Vendor Firmware Service. They cover SSDs, docks, USB peripherals, and system firmware
shipped as a UEFI capsule, an update file that the machine's own firmware installs.

On KDOS the system bus, the D-Bus channel that programs use to call system services, starts the
daemon on first use; nothing supervises it. How a person uses it, and where the capsule goes on
the [ESP](../../../../docs/kdos/06-reference/glossary.md#esp), is in
[Thunderbolt, phones, smart cards and firmware updates](../../../../docs/kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates).

## Flags
- `--wrap-mode=nodownload` — Stops meson, the build system, from downloading a dependency that
  is not installed. It is the tree's usual meson switch, and this source gives it a reason of
  its own. The tarball ships git wraps, meson's instructions for fetching another project, for
  libxmlb, fwupd-efi, Passim and gi-docgen under `subprojects/`, and the `xmlb` and `fwupd-efi`
  dependencies name theirs as fallbacks. A build root without [libxmlb](#port-libxmlb) or
  [fwupd-efi](#port-fwupd-efi) would therefore make meson clone and build a private copy. With
  the switch a missing one is a configure error, and fwupd links the libxmlb the rest of the
  image links.
- `-Dsystemd=disabled` — Build without systemd's unit files and libsystemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager)).
- `-Dlogind=enabled` — Build the `logind` plugin, which speaks to `org.freedesktop.login1`, the
  login and power service, over D-Bus. meson finds the library for it through `systemd` or,
  here, [elogind](#port-elogind)'s `libelogind`. While a device is being flashed the daemon
  holds a shutdown and sleep inhibitor, so a power-off or suspend requested in the middle of an
  update waits for it. `fwupdmgr` can also reboot or power off the machine itself when an update
  needs it. Without the plugin, a shutdown cuts a flash short and `fwupdmgr` answers "No way to
  perform the operation".
- `-Dintrospection=disabled` — Generate no GObject Introspection (GI) data for `libfwupd`. That
  data is the description of a library that lets other programming languages call it, so
  without it no language binding can load `libfwupd` through GI. Turning it on needs
  [gobject-introspection](#port-gobject-introspection) and
  [glib-introspection](#port-glib-introspection) in `depends`: the typelib, the compiled form of
  that description, is generated against glib's own GIRs.
- `-Dman=true` — Build the manual pages, `fwupdmgr(1)`, `fwupd.conf(5)` and the rest. It is
  upstream's default. The line states it beside `-Ddocs=disabled`, which turns off only the
  developer documentation.
- `-Defi_binary=true` — Make the UEFI capsule plugin require the `fwupd-efi` dependency at
  configure time. With `--wrap-mode=nodownload` its wrap cannot stand in, so a build root
  without it stops the configure. [fwupd-efi](#port-fwupd-efi) is in `depends`. It installs the
  loader, `fwupdx64.efi`, under `/usr/libexec/fwupd/efi`. The machine boots that loader once to
  hand a capsule to the firmware, and the daemon looks for it there at run time.
- `-Defi_os_dir=kdos` — Compile in the name of the OS directory on the ESP, the EFI system
  partition. The plugin then writes capsules and the loader under `EFI/kdos/`, the directory
  that already holds KDOS's boot state and slot kernels. Without it the plugin probes
  `EFI/systemd`, then `EFI/<ID>` and `EFI/<ID_LIKE>` from `/etc/os-release`, and creates
  `EFI/<ID>` when none exists.
- `-Dplugin_uefi_capsule_splash=false` — Build without the "Installing firmware update…" splash
  images the capsule loader can show. Making them runs `make-images.py`, which needs the `gi`
  Python module with the Pango, PangoCairo and cairo typelibs, and the `cairo` Python module.
  `po/test-deps` checks for them at configure time and stops the configure when one is missing.
  [python3-gobject](#port-python3-gobject) is not in `depends`.
- `-Dplugin_modem_manager=enabled` — Build the plugin that updates the firmware of mobile
  broadband modems through ModemManager. [modemmanager](#port-modemmanager),
  [libqmi](#port-libqmi) and [libmbim](#port-libmbim) are in `depends`.
- `-Dpassim=disabled`, `-Dp2p_policy=none` — Build without Passim, a local caching service that
  shares downloaded metadata and firmware with other machines on the network, and compile in a
  default `P2pPolicy` that publishes nothing. The tree carries no Passim.
- `-Dumockdev_tests=disabled`, `-Dvalgrind=disabled` — Build no tests that run under umockdev or
  valgrind. With `-Dtests=false` no test is built at all.
- `-Dgnutls=enabled`, `-Dopenssl=disabled` — Verify signatures and checksums with GnuTLS, and
  only with it. fwupd probes GnuTLS first and falls back to OpenSSL's libcrypto when GnuTLS is
  not found. The embedded jcat verifier, which checks the signature files that come with
  metadata, uses whichever it finds, so OpenSSL would be a second crypto library nothing calls.
- `-Dpolkit=enabled` — Ask polkit, the service that decides whether a user may do an
  administrative task, before a client may install firmware or change the daemon's settings.
  [polkit](#port-polkit) is in `depends`; how KDOS answers polkit is in the
  [security model](../../../../docs/kdos/03-architecture/security-model.md).
- `-Dblkid=enabled`, `-Dlibdrm=enabled`, `-Dlibmnl=enabled`, `-Dreadline=enabled` — Require four
  libraries: libblkid (block device probing), libdrm (display and GPU devices, and the
  `libdrm_amdgpu` device information), libmnl (the netlink library the `devlink` plugin is built
  on, for network adapters' firmware) and readline (line editing at the prompts of `fwupdmgr`
  and `fwupdtool`). Each is a port in `depends`. `enabled` turns a missing one into a configure
  error instead of a plugin silently left out.
- `-Dbluez=enabled` — Build the plugins for Bluetooth devices. fwupd reaches BlueZ, the Linux
  Bluetooth service, over D-Bus. The switch only compiles the support in, and no BlueZ library
  is linked.
- `-Dhsi=enabled` — Build Host Security ID support, `fwupdmgr security`, which grades the
  platform's firmware protections. meson allows it only on Linux on x86.
- `-Dbash_completion=true`, `-Dfish_completion=false` — Install the bash completion, which
  [bash-completion](#port-bash-completion) loads, and not the fish one.
- `-Dsupported_build=enabled` — Build as a supported distribution package. meson's `auto`
  chooses that only in a git checkout at a release tag; from a release tarball it builds
  unsupported. The switch changes several things. The client prints no "This package has not
  been validated, it may not work properly." warning, which Info Center's Firmware Security page
  would otherwise show in red above every report. Reports sent to the LVFS carry
  `FwupdSupported=true`. The install rules are stricter: a release for a device matched by a
  generic GUID is refused unless it carries a CHID, child, parent or sibling requirement, and
  `--ignore-requirements` does not override that. A release with no version is refused on every
  device but an emulated one. The `ci.quirk` files of the `mtd` and `fastboot` plugins, quirks
  for upstream's test hardware (the `mtdram` test device and a Pixel 3a), are not installed.
  Most developer warnings, an HSI attribute with an unknown result among them, become debug
  messages. An invalid device version is a warning instead of a critical. A plugin or command
  that fails without setting an error is reported as one.
- `-Dlvfs=disabled` — Install the LVFS remote, `/etc/fwupd/remotes.d/lvfs.conf`, switched off. A
  remote is a source of firmware metadata. Discover's firmware backend refreshes every enabled
  download remote each time Discover starts and after every transaction, so an enabled LVFS
  remote is a download at every start of the software centre. Firmware is listed instead from
  the `kdos-snapshot` local remote, the LVFS metadata a release carries
  ([fwupd-snapshot](#port-fwupd-snapshot)). `fwupdmgr enable-remote lvfs` turns live metadata
  on, after which Discover refreshes it at each start and `fwupdmgr refresh` fetches it by hand.
- `-Dvendor_ids_dir=/usr/share/hwdata` — Where fwupd reads `usb.ids`, `pci.ids` and `pnp.ids` to
  name vendors. [hwdata](#port-hwdata) installs them there. Left empty, meson probes a list of
  fixed paths at configure time for `usb.ids` and stops with "could not auto-detect
  -Dvendor_ids_dir=" when none holds one.

## Notes
- **`EspLocation` and the patch go together.** `build.sh` writes `/etc/fwupd/fwupd.conf` with
  `EspLocation=/boot/efi`, the mount point the installer's `fstab` gives the ESP. The patch is
  what reads that setting when udisks, the disk management service, reports no ESP.
  [udisks2](#port-udisks2) is installed later, in `43_toolkits`, for gvfs; with `EspLocation`
  set and mounted, fwupd does not need it. The live image mounts no ESP, and the patch refuses a
  path that is not a FAT mount point, so there fwupd reports no ESP rather than a wrong one. The
  file keeps mode `0640`, the mode upstream installs it with, because `fwupd.conf` may hold a
  remote's credentials.
- **Who may update.** The daemon is started as root by `dbus-daemon-launch-helper` on the first
  client call and exits when idle; there is no init script. polkit answers each request from the
  caller's elogind session. fwupd's own rule, installed under `/usr/share/polkit-1/rules.d`, lets
  a member of the `wheel` group at the machine run `org.freedesktop.fwupd.update-internal` without
  a password. `/etc/polkit-1/rules.d/50-kdos.rules` is read first. It holds
  `org.freedesktop.fwupd.update-internal`, the system firmware flash, at an administrator's
  password even for the person at the machine. Plasma's polkit agent asks for it in Discover and
  in `fwupdmgr` alike.
- **No timer refreshes the metadata.** Upstream's `fwupd-refresh.timer` is a systemd unit and is
  not installed. KDOS ships no timer in its place, because nothing the system ships reaches the
  network on its own. `fwupdmgr get-updates` and Discover answer from the `kdos-snapshot` local
  remote, the signed LVFS metadata of the release ([fwupd-snapshot](#port-fwupd-snapshot)),
  installed under `/usr/share/fwupd/remotes.d/`. Firmware is therefore listed offline and is as
  fresh as the release. A person who wants firmware published since the release turns on the
  LVFS remote (`fwupdmgr enable-remote lvfs`) and runs `fwupdmgr refresh`. See
  [Offline by construction](../../../../docs/kdos/01-philosophy/principles.md#offline-by-construction).
- **No GRUB snippet.** The capsule plugin installs `/etc/grub.d/35_fwupd`, a GRUB menu entry for
  the loader. `build.sh` removes it, because KDOS boots with Limine and carries no GRUB.
