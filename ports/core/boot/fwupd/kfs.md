## About

[fwupd]{.idx} updates device firmware: a daemon the system bus starts on first use, and `fwupdmgr`.
Using it is in
[Thunderbolt, phones, smart cards and firmware updates](../../../../docs/kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates).

## Flags

- `-Defi_os_dir=kdos` — Writes capsules under `EFI/kdos/` on the ESP.
- `-Dplugin_uefi_capsule_splash=false` — Builds no splash images, which need
  [python3-gobject](#port-python3-gobject).
- `-Dsupported_build=enabled` — Without it every client prints "This package has not been
  validated".
- `-Dlvfs=disabled` — Ships the LVFS remote off, or Discover would download from it at every start.
- `-Dvendor_ids_dir=/usr/share/hwdata` — Where [hwdata](#port-hwdata) puts the vendor lists; meson
  stops when it finds none.
- `-Dintrospection=disabled` — The data would need [glib-introspection](#port-glib-introspection) in
  `depends`.
- `-Dgnutls=enabled` — The one crypto library; fwupd takes OpenSSL when GnuTLS is missing.

## Notes

- Keep `-Dlogind=enabled`. Without it a shutdown cuts a flash short, and `fwupdmgr` cannot reboot
  the machine.
- **`EspLocation` in `fwupd.conf` and the patch go together.** The patch makes fwupd use that path
  when udisks reports no ESP. It refuses a path that is not a mounted FAT.
- `fwupd.conf` stays mode `0640`: it may hold a remote's credentials.
- Firmware is listed offline from [fwupd-snapshot](#port-fwupd-snapshot). No timer refreshes it.
- polkit asks for an administrator's password before a flash; the rule is in
  `/etc/polkit-1/rules.d/50-kdos.rules`, read before fwupd's own.
- `build.sh` removes the GRUB snippet the capsule plugin installs.
