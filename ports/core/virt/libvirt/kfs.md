## About
[libvirt]{.idx} is a library and a daemon (a background service), `libvirtd`, that manage virtual
machines, their networks and their storage through one API. A virtual machine is also called a
guest, and the machine it runs on the host. `virsh` is libvirt's command line. In KDOS it drives
[QEMU](#port-qemu)/KVM guests, and it is what [virt-manager](#port-virt-manager) talks to, through
`qemu:///system` or `qemu:///session`.

The package installs two services, `62_virtlogd` and `63_libvirtd`. It also installs upstream's
polkit rule that lets members of the `libvirt` group manage system guests (see
[Services](../../../../docs/kdos/02-user-guide/administration.md#services)). polkit is the
service that decides whether an ordinary user may carry out a privileged action.

## Flags
- `-Dremote_default_mode=legacy` — clients connect to `libvirtd`'s socket. The default, `direct`,
  makes them connect to `virtqemud` and the other per-driver daemons. Nothing in KDOS starts
  those, so every `qemu:///system` connection would fail with the socket missing.
- `-Dinit_script=none` — install no init scripts of upstream's (systemd or OpenRC); `build.sh`
  writes KDOS's own two.
- `-Dqemu_user=qemu` — with `-Dqemu_group=kvm`: system-mode guests run as their own account
  rather than as root, and libvirt's DAC driver gives each guest's disk images to that account.
  DAC, discretionary access control, is ordinary file ownership and permissions. `postinstall.sh`
  creates `qemu` with `kvm` as its group, the group udev gives `/dev/kvm`.
- `-Ddriver_qemu=enabled` — with the other drivers named `enabled`: the QEMU driver, the remote
  driver and `libvirtd`, the NAT and bridge network driver (with [dnsmasq](#port-dnsmasq) for DHCP
  and DNS), host interfaces through udev, secrets, host devices through udev, network filters,
  the storage driver whose pool back ends follow, and the test driver virt-manager opens as
  `test:///default`.
- `-Ddriver_bhyve=disabled` — and every other hypervisor driver named `disabled` (Cloud
  Hypervisor, ESX, Hyper-V, libxl, LXC, OpenVZ, VirtualBox, VMware, Virtuozzo): left to `auto`,
  each would be built whenever its probe happened to succeed.
- `-Dstorage_dir=enabled` — with `-Dstorage_fs`, `-Dstorage_disk`, `-Dstorage_lvm`,
  `-Dstorage_scsi`, `-Dstorage_mpath` and `-Dstorage_iscsi_direct`: storage pools, the places
  libvirt keeps guest disks, in directories, file systems, whole disks, LVM, SCSI hosts, multipath
  devices, and iSCSI targets reached through [libiscsi](#port-libiscsi).
- `-Dstorage_iscsi=disabled` — no iSCSI pool through `iscsiadm`, which needs open-iscsi, not a
  port; `iscsi-direct` is the iSCSI pool.
- `-Dstorage_gluster=disabled` — with `-Dstorage_rbd`, `-Dstorage_vstorage` and `-Dstorage_zfs`
  disabled, and `-Dglusterfs`, `-Dnetcf`, `-Dnumad`, `-Dopenwsman`, `-Dsanlock`, `-Daudit`,
  `-Dselinux`, `-Dapparmor` and `-Ddtrace`: backends and features whose library or tools are not
  ports.
- `-Dnumactl=disabled` — with `-Dlibssh`, `-Dcurl`, `-Dfuse`, `-Dwireshark_dissector` and
  `-Dbash_completion` disabled: no NUMA placement of guests, no libssh transport (`-Dlibssh2` is
  the SSH transport), no curl or FUSE support, no Wireshark dissector for libvirt's
  protocol, and no bash completion. Each library is a port the build does not link.
- `-Dfirewall_backend_priority=nftables` — with `-Dfirewalld=disabled`: the network driver writes
  its firewall rules into an nftables table of its own beside `/etc/nftables.conf`. nwfilter, the
  network-filter driver, still runs `ebtables`, `iptables` and `ip6tables`, the nftables-backed
  commands of the [iptables](#port-iptables) port.
- `-Dnbdkit=enabled` — with `-Dnbdkit_config_default=disabled`: the QEMU driver can start
  [nbdkit](#port-nbdkit) to serve a guest's network disk to QEMU, and checks its socket through
  [libnbd](#port-libnbd). It does so only when `storage_use_nbdkit` in `qemu.conf` asks for it;
  QEMU's own block drivers stay the default. `-Dnbdkit=enabled` fails the configure if libnbd is
  missing.
- `-Ddocs=enabled` — build the manual pages (`virsh(1)` and the rest) with `rst2man` and
  `xsltproc`, and generate `/usr/share/libvirt/api/libvirt-api.xml`. The Python binding generates
  itself from that file and cannot be built without it.
- `-Dnss=disabled` — no `libnss_libvirt`, a glibc NSS module (NSS is glibc's plug-in mechanism
  for looking up names); musl has no NSS to load it into.
- `-Dssh_proxy=disabled` — no ssh-proxy for SSH over vsock, which writes a client configuration
  under `/etc/ssh`.
- `-Dsysctl_config=disabled` — no `/usr/lib/sysctl.d/60-libvirtd.conf`, which raises the kernel
  setting `fs.aio-max-nr` for hosts with many guest disks. The kernel's default is enough for the
  handful of guests a desktop runs. `10_sysctl` runs `sysctl --system`, so the file would take
  effect at every boot on every machine with libvirt installed, guests or none.
- `-Dhost_validate=enabled` — build `virt-host-validate`, which checks the host for what each
  driver needs.
- `-Dlogin_shell=disabled` — with `-Dpm_utils=disabled`: no `virt-login-shell`, and no pm-utils
  for host suspend.
- `-Dno_git=true` — with `-Dgit_werror=disabled`: do not update git submodules, and do not add
  `-Werror`, which turns compiler warnings into errors, as a build from git would.
- `-Drunstatedir=/run` — the run-time state directory; each daemon creates its own under
  `/run/libvirt` when it starts.

## Notes
`build.sh` deletes `/usr/lib/sysusers.d`, systemd's account mechanism, which meson installs
whatever `-Dinit_script` says. `postinstall.sh` makes the `libvirt` group and the `qemu` account
instead. `build.sh` also deletes the empty `/run` tree meson installs: `/run` is a tmpfs, a file
system held in memory, mounted over whatever the image holds there.

`build.sh` deletes `/etc/libvirt/qemu/networks/autostart/default.xml`, the link meson's install
script makes to the `default` network. It keeps the network itself in
`/etc/libvirt/qemu/networks/default.xml`. No meson option leaves the link out.

- With the link, every boot that starts `libvirtd`, the live medium's included, brings up
  `virbr0` at 192.168.122.1/24 with its dnsmasq whether or not any guest is ever run.
- Without it the network is defined and inactive. virt-manager offers to start it when a new
  guest is set up on it. `virsh net-start default` starts it by hand, and `virsh
  net-autostart default` starts it at every boot.

`/etc/nftables.d/40-libvirt.nft` lets the NAT bridges (`virbr0` for the `default` network) forward
and reach their dnsmasq. libvirt's own table accepts the guests' traffic, but an accept ends only
the chain that issued it, and the forward and input chains of `/etc/nftables.conf` drop what they
were not told to pass. Without the file a guest boots, gets no DHCP lease and reaches nothing. The
rules match only `virbr*`, and the file belongs to this package, so it goes when libvirt does (see
[`/etc/nftables.conf`](../../../../docs/kdos/06-reference/configuration.md#etcnftablesconf)).

`virtlogd` holds every QEMU guest's console and log file open across a restart of `libvirtd`. The
QEMU driver refuses to start a system-mode guest when it cannot reach virtlogd's socket, so
`62_virtlogd` comes before `63_libvirtd`.

Both run without `--daemon`, so the supervisor watches the daemon itself (see
[Supervision and logging](../../../../docs/kdos/04-programs/daemons.md#supervision-and-logging)).
Both are also given `--pid-file /run/libvirt/<name>.pid`, which keeps each daemon's own pid file in
libvirt's run directory rather than loose in `/run`. The supervisor keeps the service's process id
in `/run/kdos-svc.<name>.pid`. `libvirtd` opens its pid file before it creates `/run/libvirt`, so
each script creates the directory first.
