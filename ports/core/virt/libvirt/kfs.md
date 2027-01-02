## About

[libvirt]{.idx} manages virtual machines, their networks and their storage. Here it runs
[QEMU](#port-qemu) guests. You reach it through `virsh` or [virt-manager](#port-virt-manager).

## Flags

- `-Dremote_default_mode=legacy` — connect to `libvirtd`; the default wants per-driver daemons that
  nothing starts.
- `-Dinit_script=none` — `build.sh` writes the two init scripts.
- `-Dqemu_user=qemu`, `-Dqemu_group=kvm` — run system guests as this account, not as root.
- `-Ddriver_bhyve=disabled`, and the other `disabled` ones — left to `auto`, they follow what is
  installed.
- `-Dfirewall_backend_priority=nftables` — write the NAT rules with nftables.
- `-Dnss=disabled` — musl has no NSS.
- `-Dsysctl_config=disabled` — its file would change the kernel's settings at every boot.

## Notes

- Keep `-Ddocs=enabled`. It writes `libvirt-api.xml`, without which the Python binding does not
  build.
- `build.sh` deletes `autostart/default.xml`, or every boot brings up `virbr0`.
- Without `40-libvirt.nft`, guests get no address: the firewall drops what libvirt's own table
  accepts.
- `62_virtlogd` must start before `63_libvirtd`. A system guest does not start without `virtlogd`.
- `libvirtd` opens its pid file before it makes `/run/libvirt`, so the init script makes the
  directory.
- meson installs `/usr/lib/sysusers.d` and `/run` whatever the switches say. `build.sh` deletes
  both, and `postinstall.sh` makes the accounts.
