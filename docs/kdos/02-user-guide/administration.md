# Administration

This chapter is for the person who looks after a KDOS machine once it is installed or booted from
the stick. Most tasks have a page in System Settings. Each task is also given here as the command
or the file that does it. Where the reason for an arrangement affects what you do, the reason is
given too.

The chapter has two halves:

- **The machine as a whole.** Services and periodic jobs, the login screen, users and groups,
  storage, networking and the firewall, hardware and device access, printing, media and time,
  updates, diagnosis and logs, copying and rebuilding the medium, and tuning builds for this CPU.
- **What each user sets up in their own home.** Backups, mail, passwords and one-time codes,
  calendars and contacts, finding files by name, the language, and input methods.

If you are new to KDOS, read [Getting started](getting-started.md) first. This chapter assumes you
can open a terminal and use `sudo`, the command that runs another command as root, the
administrator account. When something is wrong, start with [Diagnosing](#diagnosing).

The mechanisms behind this chapter are in [Boot and init](../03-architecture/boot-and-init.md),
[The session](../03-architecture/session.md) and [The daemons](../04-programs/daemons.md). A
*daemon* is a program that runs in the background with no window of its own.

Two facts shape everything below:

- **There is no systemd init and no service manager of that kind.** systemd is the program that
  starts and looks after services on many Linux distributions. KDOS does that work with separate
  parts:
  - PID 1, the first process the kernel starts, is
    [sysvinit](../06-reference/glossary.md#sysvinit).
  - Services are shell scripts in `/etc/init.d`, supervised by `ksvc`. To supervise a daemon is to
    watch it and start it again when it exits.
  - Each user's own services (the session bus, PipeWire, the user's timers) are started at their
    first login by `turnstile` and supervised by the same `ksvc`.
  - [elogind](../06-reference/glossary.md#elogind) tracks who is logged in, so polkit and
    [Plasma](../06-reference/glossary.md#plasma), the desktop, know who is at the machine. polkit
    is the service that decides whether a program may do something that needs an administrator.
  - KDOS answers the few systemd interfaces KDE calls (the clock, the hostname, the locale, system
    updates) with daemons of its own.

  Every setting is a plain file, whether System Settings writes it or you do.
  [Configuration](../06-reference/configuration.md) lists every one of those files and keys.
  [How KDOS differs](../01-philosophy/how-kdos-differs.md) compares this with how other
  distributions arrange the same things.
- **The first account is `kdos`, and on the live image its password is `kdos`.** The installer asks
  for a new one. On a machine that still has the shipped password, run `passwd`, which sets a new
  password, before anything else. `sudo kdos doctor` warns until you do. That check needs to read
  `/etc/shadow`, so it runs only as root, which is why the command starts with `sudo`.

## Services

A service is a part of the system that works in the background: printing, Bluetooth, the firewall,
the SSH server. Read this section when you want to see what is running, start or stop something,
or choose what starts at boot.

On KDOS a *service* is a script in `/etc/init.d` named `NN_name.sh`, where `NN` is two digits that
fix its place in the boot order. At boot, `init` runs `/etc/init.d/rcS` as its `sysinit` entry
([Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts)). `rcS` runs the
enabled scripts in numeric order with the argument `start`. `ksvc`, the KDOS service supervisor,
keeps each long-running daemon under a process of its own and restarts it five seconds after it
exits.

You manage services with `service`:

```sh
service list                  # every service, whether it starts at boot, and its state
service status <name>
service start   <name>
service stop    <name>
service restart <name>        # stop, wait one second, start
service enable  <name>        # start it at boot
service disable <name>        # do not start it at boot
```

`service` is a link to `ksvc`, so `ksvc status sshd` and `service status sshd` do the same thing.
`ksvc check <name>` asks the supervisor directly whether the process it started under that name is
alive. That is how you check a single periodic job (see [Periodic jobs](#periodic-jobs)).

**Which commands need `sudo`.** Any account can run `service list`, `service status` and
`ksvc check`, and each reports whether a service is up or down exactly as it does for root. What a
service's own script reports runs as the caller, so some of it needs `sudo` (see
[Services with no daemon](#services-with-no-daemon)). Starting, stopping, enabling and disabling a
system service needs `sudo` too.

**The name to type.** `<name>` is the part of the file name between the number and `.sh`: `sshd`
for `70_sshd.sh`. For `status`, `start`, `stop` and `restart`, an exact name is tried first and then
any service whose name contains what you typed, so `service status ssh` finds `sshd`. `enable` and
`disable` check the same way that the service exists, but they record the name exactly as you typed
it. Type the full name from `service list` for those two: `service disable ssh` writes a marker
that `rcS` never looks for.

**What the status means.** A supervised service is `[ OK ]` only while its daemon runs. Two other
states are reported as failures:

- **A daemon that keeps exiting.** The supervisor stays up and restarts it every five seconds.
  Between the starts, `service status` reports `[FAIL] <name>  (exited with code N; restarting)`.
  It reports `(crash loop: …)` while a daemon that has failed twice in a row is running again and
  has not yet lasted a minute.
- **A daemon whose supervisor was killed outright.** This is `[FAIL] <name>  (supervisor gone;
  daemon pid N still running)`. `service start` will not start a second daemon beside it, and
  `service stop` ends it.

The daemon's own last words are in `/run/kdos-svc.<name>.log`. The exact lines are in
[ksvc and service](../04-programs/kdos-command.md#ksvc-and-service).

**Enabling and disabling.** Both work through a marker file. `service disable bluetooth` creates
the empty file `/etc/service.disabled/bluetooth`, and `service enable bluetooth` deletes it.
Nothing in `/etc/init.d` is rewritten.

The live image ships one marker, `sshd`, so the SSH server is the one installed service that does
not start until you enable it. Opening `ssh` in the firewall (below) enables it. The installer
writes markers for the services you untick on its services page, where the SSH server starts
unticked and everything else ticked (see [Installation](installation.md)).

**Your own services.** Some services belong to you and not to the machine. `service --user` manages
the services [turnstile](../06-reference/glossary.md#turnstile) starts for you at your first login
and stops at your last:

- `dbus`, your session bus, which Plasma and every [box](../06-reference/glossary.md#box) use. A
  bus carries messages between programs, and a box is the container one application runs in.
- `ssh-agent`, one agent for every login, at `$XDG_RUNTIME_DIR/ssh-agent.socket`, so `ssh-add` asks
  for a passphrase once.
- `pipewire`, `wireplumber` and `pipewire-pulse`.
- `timers`, your periodic jobs.
- `boxes`.
- `mpd`, which starts nothing until the music daemon is installed (`sudo kdos update install mpd`)
  and a configuration file exists for it.

They live in `/etc/kdos/user-services`, and their output is in
`$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log`. The first command below lists them, and the second
restarts one:

```sh
service --user list
service --user restart pipewire
```

A user who lingers (`loginctl enable-linger <user>`) keeps these services, and the boxes they run,
up with no login at all. Without that, they stop when the user's last login ends.

**A service that failed at boot.** During boot, each script's output goes to
`/run/kdos-init.<name>.log` and is then copied to the console, so that file is the first thing to
read. It lives in `/run`, a tmpfs (a filesystem held in memory), and is gone after the next reboot.

**The scripts that ship.** The table below lists them in boot order.

- Scripts marked *(package)* come with the package named and are absent if that package is
  removed.
- A few scripts ship with the base although the program they start does not. Each says which
  [port](../06-reference/glossary.md#port) to install; a port is one piece of software as this
  repository describes it. Until it is installed, the script prints
  `[SKIP] <name>: <program> not found` at boot and `service list` shows it enabled and down.
- The login screen is not among them: `/etc/inittab` starts it on `tty1` once `rcS` has run every
  script (see [The login screen](#the-login-screen)).

| Script | What it starts |
|---|---|
| `01_udev` | Device management, and the coldplug that loads drivers for the hardware already present. It also creates device nodes such as `/dev/uinput`, `/dev/uhid`, `/dev/snd/seq` and `/dev/vhost-net`, whose driver loads only when a program first opens the node, so they exist before anything asks for them |
| `02_modules` | Modules listed in `/etc/modules-load.d` |
| `03_lvm` | LVM volume groups. It activates them once at boot, then checks and mounts any `fstab` entry on a logical volume, and turns on any swap entry on one. On a disk boot the initramfs has already activated the groups it saw, and this pass catches the rest: every group on a live boot, and any on a disk that appeared after the initramfs ran. A group plugged in later is not activated automatically; run `sudo vgchange -aay`. See [Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups) |
| `04_live-root` | On the live medium only, records `x-gvfs-hide` for the overlay root in `/run/mount/utab`, so Dolphin, the file dialogs and the Device Notifier do not list the RAM root as a device. See [The live medium and persistence](../03-architecture/boot-and-init.md#the-live-medium-and-persistence) |
| `05_hostname` | The hostname |
| `06_utmps` | Login records. It starts `utmpd` and `wtmpd`, the two daemons through which `login`, `who`, `last` and init read and write the records of who is logged in and since when. They are needed because the utmp calls of [musl](../06-reference/glossary.md#musl), the C library, do nothing. It waits up to two seconds for their sockets, so init's boot record is not lost. See [Login records](../03-architecture/boot-and-init.md#login-records) |
| `10_sysctl` | Kernel parameters from `/etc/sysctl.conf`: unprivileged `ping`; the name of the fatal signal in the kernel log when a program crashes; the `fs.protected_*` link protections, which stop a user redirecting a root job's write in `/tmp` onto another file; per-task delay accounting, which `iotop`'s IO% and `htop`'s delay columns read, at a small cost on every wait the kernel accounts; no ICMP redirect accepted or sent; the loose reverse-path filter; and kernel addresses hidden from every account but root |
| `12_zram` | Compressed swap in RAM — see [Storage](#storage) |
| `15_cgroups` | Enables the `cpu`, `memory` and `pids` controllers at the root of the cgroup tree, so each login's delegated cgroup can offer them, which is what lets rootless podman apply a *box*'s memory, CPU and process limits (a box is the rootless container one application runs in; see [the glossary](../06-reference/glossary.md)) |
| `16_mqueue` *(kdos-appbox)* | Nothing: mounts the POSIX message queue filesystem at `/dev/mqueue`, without which a box with `devices = private` and `ipc = shared` cannot be created |
| `16_run-media` *(kdos-appbox)* | Nothing: makes `/run/media`, where a USB stick or a second disk is mounted, before the first login, so every box that binds it in starts after a reboot with no stick in |
| `18_timers` | Periodic jobs: one supervised `snooze` per line of `/etc/kdos/timers.d` — see [Periodic jobs](#periodic-jobs) |
| `20_dmesg`, `22_syslog` | Kernel and system logging. On a boot with `quiet`, `20_dmesg` lowers the console log level to 3, so only critical, alert and emergency kernel messages reach the screen; once `syslogd` is running it turns the kernel's console logging down further, to emergencies only, and restores it when it exits. On a boot without `quiet` (the verbose and single-user entries) the level stays the one `loglevel=` set: `20_dmesg` leaves it, and `22_syslog` runs `syslogd -l`, which keeps the kernel's console logging on. `22_syslog` runs `syslogd`, whose `/etc/syslog.conf` sets `secure_mode 2`, so it opens no network socket: it neither accepts messages from other hosts nor forwards to one. `secure_mode 1` allows forwarding to an `@host` action without listening. See [Logs](#logs) |
| `25_nftables` | The firewall, loaded before the network comes up — see [The firewall](#the-firewall) |
| `30_network` | `dhcpcd`, the fallback DHCP client. It stays down when NetworkManager is installed and not disabled, because NetworkManager's own DHCP client does not defer to it: two clients on one link means two leases, two default routes and two writers of `/etc/resolv.conf` |
| `31_babeld` *(babeld)* | Babel mesh routing, skipped until a non-empty `/etc/babeld.conf` exists. Open the `babel` firewall name for the neighbours |
| `35_chrony` | Time synchronisation |
| `40_dbus` | The system message bus. On its first start it generates `/var/lib/dbus/machine-id` and links `/etc/machine-id` to it |
| `40_elogind` | elogind, the login and seat manager: every login registers with it, KWin takes the screen and the input devices through it, polkit asks it who is at the machine, and Plasma's Shut Down, Restart and Sleep are its calls. It supervises nothing; see [Boot and init](../03-architecture/boot-and-init.md) |
| `41_polkitd` | polkit, the privilege broker. It starts before NetworkManager, which asks it on its first privileged call |
| `41_encrypted-dns` | `dnscrypt-proxy` on `127.0.0.54`, which asks a DNS service over HTTPS. It starts only while [encrypted DNS](#encrypted-dns) is on |
| `42_modemmanager` | ModemManager: mobile broadband modems, for NetworkManager and `mmcli`. Started at boot rather than on demand for the same reason as polkit |
| `42_networkmanager` | NetworkManager |
| `43_settingsd` | `kdos-settingsd`: the machine's name, clock, time zone, locale and keyboard layouts, for System Settings' Date & Time and Region pages, the first-start wizard and the login screen, which takes its keyboard layout from it; and the switch of the Encrypted DNS page |
| `43_boltd` *(bolt)* | Thunderbolt. Only when `/sys/bus/thunderbolt/devices` is non-empty, it calls `org.freedesktop.bolt` so the bus starts `boltd`. A device plugged in later is handled by the `bolt` package's udev rule |
| `44_accounts` | AccountsService: the accounts as System Settings' Users page, the first-start wizard and the login screen see them, with each account's picture |
| `44_switcheroo-control` *(switcheroo-control)* | `net.hadess.SwitcherooControl` on the system bus, which tells a launcher which GPU is discrete and what environment starts a program on it; KIO's "run on the discrete GPU" and `switcherooctl launch` read it. Skipped when the machine has fewer than two GPUs |
| `45_avahi` | mDNS: finding printers and other machines on the local network by name |
| `45_mdns` | `kdos-mdnsd`: answers `<host>.local` names in DNS from Avahi, so `ping`, `ssh` and a browser reach a machine by its `.local` name. Skipped when avahi is missing or disabled |
| `46_hostapd` | A wireless access point. `hostapd` comes with `sudo kdos update install hostapd`, and starts only when `/etc/hostapd/hostapd.conf` exists — see [An access point with hostapd](#an-access-point-with-hostapd) |
| `46_sysupdated` | `kdos-sysupdated`: the system update Discover shows, the slots System Versions lists, and the confirmation of a booted update once a session has run; see [Keeping it current](#keeping-it-current) |
| `47_pcscd` | Smart cards and security keys: the PC/SC daemon, with readers arriving through udev |
| `48_iio-sensor-proxy` | The accelerometer and light sensor, for screen rotation and automatic brightness. Skipped on a machine with no sensor its rules recognise |
| `50_alsa` | Saves and restores the sound card's mixer levels |
| `51_mdmonitor` | `mdadm --monitor --scan --syslog`: a failed member, a degraded array or a missing spare is written to the system log. Skipped when `/proc/mdstat` lists no array; a `MAILADDR` or `PROGRAM` line in `/etc/mdadm.conf` adds a route of your own |
| `51_lsmd` *(libstoragemgmt)* | The libstoragemgmt plugin daemon, which udisks2's LSM module and `lsmcli` reach over `/run/lsm/ipc`; plugins that do not need root run as the `libstoragemgmt` account |
| `52_smartd` | Disk health: `smartd` polls every disk that answers SMART every half hour and logs a failing health check, bad sectors, drive errors and failed self-tests. Where no disk answers SMART — any virtual machine — it logs why and stops |
| `53_xfs_healer` | One `xfs_healer` per XFS filesystem mounted at boot. It logs the metadata damage the kernel reports and, where the filesystem's `autofsck` property asks for it, has it repaired online. A filesystem is skipped when the kernel has no XFS health monitor or its `autofsck` property is `none`, and an XFS stick mounted after boot gets no healer |
| `54_thermald` | Intel thermal management. `thermald` comes with `sudo kdos update install thermald` |
| `55_powerd` | `kdos-powerd`: the firewall's named services, and the accent of the boot menu, the splash, the consoles and the login screen, for the `kdos` command and System Settings |
| `55_tlp` | Laptop power management: `tlp init start` at boot and `tlp init stop` at shutdown, which apply the startup and shutdown radio settings in `/etc/tlp.d`. elogind runs TLP's sleep hook around a suspend |
| `56_energyd` | Per-application energy use |
| `56_tlppd` | `tlp-pd`: the power profiles (power saver, balanced, performance) Plasma's battery applet switches, each one running TLP's tuning for it |
| `56_nut` *(nut)* | The UPS tools: the drivers, `upsd` and `upsmon`, or `upsmon` alone as a network client. Skipped unless `MODE` in `/etc/nut/nut.conf` is `standalone`, `netserver` or `netclient`. Open the `nut` firewall name to serve UPS status to other machines |
| `57_oomd` | Memory-pressure protection: ends the heaviest application before the machine stalls, sparing the desktop itself |
| `58_spice-vdagentd` | The SPICE guest agent in a QEMU guest with a SPICE display: the clipboard shared with the viewer, through the session agent `spice-vdagent` each login starts; a copy made in the guest reaches the viewer only from an X11 window ([known gaps](../06-reference/known-gaps.md#a-copy-in-a-spice-guest-reaches-the-host-only-from-an-x11-window)) |
| `58_vboxservice` | The VirtualBox Guest Additions in a VirtualBox guest: `VBoxService` keeps the clock, gives the host the guest's details and mounts the shared folders marked *Auto-mount* at `/media/sf_<name>`; `VBoxDRMClient`, on the VMSVGA adapter, makes the screen follow the window. The shared clipboard is the session agent `VBoxClient`, which each login starts |
| `58_vmtoolsd` | open-vm-tools in a VMware guest: the clock, the guest's details for the host, the host's power buttons and the screen following the window |
| `59_packd` | `kdos-packd`, which mounts application *packs*: signed EROFS images holding an application, runtime, base or dataset, which boxes are built over. See [Packs and boxes](../03-architecture/packs-and-boxes.md) |
| `60_bluetooth` | Bluetooth |
| `61_spacenavd` *(spacenavd)* | The 3D mouse daemon. It finds 3Dconnexion devices as they are plugged in and serves them on `/run/spnav.sock`, the socket every libspnav client (FreeCAD, OpenSCAD, KiCad, Blender) connects to. `/etc/spnavrc`, absent by default, sets sensitivity, axis mapping and dead zones; `/usr/share/doc/spacenavd/example-spnavrc` is the template. It serves no X11 client, so a program that speaks only the proprietary 3Dconnexion X protocol sees no device |
| `62_plasma-setup` | On a machine installed for someone else, arms Plasma's first-start wizard, which makes the first account; does nothing once `/etc/plasma-setup-done` exists. See [Preparing a machine for someone else](installation.md#preparing-a-machine-for-someone-else) |
| `62_virtlogd` *(libvirt)* | libvirt's log daemon, which keeps each guest's console log |
| `63_gssd` *(nfs-utils)* | `rpc.gssd`, the Kerberos half of an NFS client, which a `sec=krb5` mount needs. It mounts `rpc_pipefs` at `/var/lib/nfs/rpc_pipefs` first. Skipped until `/etc/krb5.keytab` exists |
| `63_libvirtd` *(libvirt)* | libvirt's management daemon for `qemu:///system`. Its polkit rule lets members of the `libvirt` group manage guests. Its `default` NAT network is defined and not started: `virbr0` and its `dnsmasq` come up when virt-manager or `virsh net-start default` starts it |
| `63_live-installer` | On the live medium only, puts the **Install KDOS** entry and icon in place, and the polkit rule that lets the live session start the installer without a password |
| `64_live-screenreader` | On the live medium only, and only when the boot menu's **KDOS Live (screen reader)** entry was chosen (`kdos.screenreader` on the kernel command line), turns Orca on for the live account, so it speaks from the start of the session. See [Accessibility](accessibility.md#the-screen-reader) |
| `64_lircd` *(lirc)* | The infrared remote daemon, skipped until a receiver is present (a `/dev/lirc*` node or an rc-core device). Its socket `/run/lirc/lircd` is what Kodi, VLC and other LIRC clients read |
| `65_turnstiled` | turnstile: each user's runtime directory, `/run/user/<uid>`, and their own services, from their first login to their last. The login screen cannot start without it |
| `65_brltty` *(brltty)* | The console screen reader, skipped until `/etc/brltty.conf` exists. Its speech goes straight to the sound card, so it cannot speak while a desktop session's PipeWire holds the card. See [Accessibility](accessibility.md) |
| `69_tor` *(tor)* | The Tor client, a SOCKS proxy on `127.0.0.1:9050`, as the `tor` account. Skipped until `/etc/tor/torrc` exists: `sudo cp /etc/tor/torrc.sample /etc/tor/torrc` turns it on with the defaults, and nothing is sent through Tor unless a program is pointed at that port. Its data is in `/var/lib/tor`. No firewall name opens a relay's `ORPort` |
| `70_sshd` | The SSH server, disabled until you enable it (the image ships `/etc/service.disabled/sshd`). Opening `ssh` in the firewall enables and starts it, and closing `ssh` disables and stops it. Before the first start it generates every missing host key type with `ssh-keygen -A` |
| `71_snmpd` *(net-snmp)* | The SNMP agent, as root, skipped until a non-empty `/etc/snmp/snmpd.conf` exists; it logs to syslog. Open the `snmp` firewall name for other machines |
| `72_nfsd` *(nfs-utils)* | The NFSv4 server, skipped until `/etc/exports` names a share. It loads `nfsd`, supervises `nfsdcld` (the client records a restarted server needs) and `nfsv4.exportd`, runs `exportfs -r`, then starts the kernel threads with `rpc.nfsd -N 3 -V 4`. NFSv3 is off, so no portmapper, `rpc.mountd` or lock daemon runs. After editing `/etc/exports`, run `sudo exportfs -r`. Open the `nfs` firewall name for other machines |
| `73_mosquitto` *(mosquitto)* | The MQTT broker, as the `mosquitto` account, skipped until a non-empty `/etc/mosquitto/mosquitto.conf` exists; the package ships only `/etc/mosquitto/mosquitto.conf.example`, the template. A configuration with no `listener` line makes the broker listen on loopback only; a `listener 1883` line, plus the `mqtt` firewall name, lets devices on the LAN reach it |
| `74_prosody` *(prosody)* | The XMPP chat server, as the `prosody` account, skipped until it has an account: `sudo prosodyctl adduser <user>@<host>` makes the first. Clients are refused until the host has a certificate; `sudo prosodyctl cert generate <host>` makes a self-signed one. Open the `xmpp` firewall name for other machines |
| `75_mumble-server` *(mumble)* | The Mumble voice server, as the `mumble-server` account, skipped until its database exists: running `mumble-server -supw <password>` as that account makes it. Open the `mumble` firewall name for other machines |
| `76_postgresql` *(postgresql)* | One shared PostgreSQL server, as the `postgres` account, skipped until a cluster exists: `sudo -u postgres initdb -D /var/lib/postgres/data` makes it. It listens on loopback and on a socket in `/tmp` |
| `77_radicale` *(radicale)* | Radicale, the CalDAV and CardDAV server, as the `radicale` account, skipped until `/etc/radicale/users` has an account line (`name:` followed by a hash from `openssl passwd -6`). Open the `caldav` firewall name for other machines |
| `78_maddy` *(maddy)* | The maddy mail server, as the `maddy` account, skipped until `/var/lib/maddy/credentials.db` holds an account (running `maddy creds create <address>` and `maddy imap-acct create <address>` as the `maddy` account, with `sudo -u maddy`, makes one). Open the `mail` firewall name for other machines |
| `79_ngircd` *(ngircd)* | The ngIRCd chat server, as the `ngircd` account, skipped until a non-empty `/etc/ngircd.conf` exists; `/usr/share/doc/ngircd/sample-ngircd.conf` is the template. Open the `irc` firewall name for other machines |
| `80_cups` | Printing, on by default |
| `81_cups-browsed` | Printers shared on the network, added to CUPS as they appear. Runs only while `cupsd` does: `80_cups` starts and stops it with `cupsd`, and it skips with `CUPS is off` otherwise |
| `82_ipp-usb` | Driverless printing and scanning over USB: each IPP-over-USB device is served on localhost as it is plugged in. Runs only while `cupsd` does, started and stopped with it by `80_cups`, so an IPP-over-USB scanner also needs CUPS running |
| `83_samba` *(samba)* | `smbd`, skipped until some account can share: the `sambashare` group has a member, `/var/lib/samba/usershares` (which it makes at every boot) holds a usershare, or `/etc/samba/smb.conf` defines a share. An account just added to `sambashare` starts it at its next login. Open the `smb` firewall name for other machines |
| `84_minidlna` *(minidlna)* | MiniDLNA, the media server for televisions and players on the LAN, skipped until a non-empty `/etc/minidlna.conf` exists; the template is in `/usr/share/doc/minidlna`. Open the `dlna` firewall name for other machines |
| `85_crond` | cronie, for each user's own crontab (`crontab -e`, or System Settings' Task Scheduler). The jobs the system ships are not cron's; see [Periodic jobs](#periodic-jobs) |
| `85_gnuhealth` *(gnuhealth)* | The GNU Health server (`trytond`), as the `gnuhealth` account, skipped until `/etc/gnuhealth/trytond.conf` names a database `uri`. Open the `tryton` firewall name for other machines |
| `86_kiwix-serve` | The offline library on `127.0.0.1:8080`. `kiwix-serve` comes with `sudo kdos update install kiwix-tools`; the script skips until it is installed and `/var/lib/kiwix/library.xml` lists an archive — see [The local servers](../03-architecture/boot-and-init.md#the-local-servers) |
| `87_kolibri` | Kolibri, the offline curriculum, on `127.0.0.1:8081`. It comes with `sudo kdos update install kolibri`; the script skips until it is installed and a channel is in it |
| `88_llama-server` | The local language-model server on `127.0.0.1:8082`. `llama-server` comes with `sudo kdos update install llama.cpp`; the script skips until it is installed and a `.gguf` model is under `/usr/share/llama.cpp/models` |
| `89_step-ca` *(step-ca)* | The step-ca certificate authority, as root, from `/etc/step-ca`. Skipped until `/etc/step-ca/config/ca.json` (from `sudo STEPPATH=/etc/step-ca step-cli ca init`) and `/etc/step-ca/password.txt` (the CA password, mode 600) both exist. Open the `https` firewall name for other machines when the CA listens on 443 |

### Shutdown

Shutdown runs the same set of scripts backwards.

`poweroff`, `reboot` and `shutdown` ask init for runlevel 0 or 6. A
[runlevel](../06-reference/glossary.md#runlevel) is one of init's numbered states. `/etc/init.d/rcK`
is the first entry of those runlevels in `/etc/inittab`. It runs each enabled script with `stop`,
in reverse order. Only after that are the remaining processes ended, swap turned off and
filesystems unmounted, so a service can still save its state.

A service that fails to stop does not hold up the rest. The firewall is not stopped: it stays
loaded until power-off, so the machine is never on the network unfiltered. See
[Boot and init](../03-architecture/boot-and-init.md#shutdown).

### Services that skip themselves

A service that cannot do its job on this machine's hardware or kernel is skipped at boot, with a
`[SKIP]` line saying why, instead of being started and left to fail. The servers in the table
above that wait for a configuration file or an account skip the same way. These are the ones that
skip because of the machine:

| Script | Skipped when |
|---|---|
| `12_zram` | The `zram` module will not load |
| `43_boltd` | `/sys/bus/thunderbolt/devices` is empty: no Thunderbolt controller |
| `44_switcheroo-control` | Fewer than two GPUs under `/sys/class/drm` |
| `51_mdmonitor` | `/proc/mdstat` lists no md array |
| `53_xfs_healer` | Per filesystem, when `xfs_healer --supported` refuses it: no XFS health monitor in the kernel, or `autofsck` is `none`. When no filesystem is left, the line is `no XFS filesystem to watch` |
| `54_thermald` | `thermald` is not installed, or the processor is not Intel |
| `48_iio-sensor-proxy` | No sensor its udev rule recognises |
| `56_energyd` | No readable CPU energy counter (`/sys/class/powercap/*/energy_uj`) |
| `57_oomd` | `/proc/pressure/memory` is not writable (pressure stall information is off) |
| `58_spice-vdagentd` | `kdos in-vm --name` is not `qemu`, or the guest has no SPICE agent channel (`/dev/virtio-ports/com.redhat.spice.0`) |
| `58_vboxservice` | `kdos in-vm --name` is not `virtualbox`, or the kernel's `vboxguest` driver is not bound (no `/dev/vboxguest`); `VBoxDRMClient` alone is skipped when the graphics controller is not VMSVGA |
| `58_vmtoolsd` | `kdos in-vm --name` is not `vmware` |
| `59_packd` | The kernel cannot mount EROFS, the pack filesystem |
| `64_lircd` | No infrared receiver: no `/dev/lirc*` node and no rc-core device under `/sys/class/rc` |

The check runs before the daemon starts. A daemon that refuses to run would be restarted every
five seconds by its supervisor, and that would keep the boot from ever settling.

Some daemons can only tell for themselves that they have nothing to do. thermald knows which Intel
models it supports, and smartd finds out only by asking each disk. These daemons are thermald,
smartd, `mdadm --monitor` and `xfs_healer`. When one of them exits with a status that restarting
cannot change, the supervisor logs one line such as `[KDOS] (thermald) Exited with code 2, a final
status: not restarting` and leaves it stopped. `service status` then reports it as not running.

Each script names those final statuses when it starts its daemon (`supervise --final-exit 2 …`).
How the supervisor tells that exit from a crash is in
[The daemons](../04-programs/daemons.md#the-shape-they-share).

### Services with no daemon

Some services have no running process to show, so their status reads differently. Several scripts
leave nothing for the supervisor to watch: `01_udev`, `02_modules`, `03_lvm`, `04_live-root`,
`05_hostname`, `10_sysctl`, `12_zram`, `15_cgroups`, `16_mqueue`, `16_run-media`, `20_dmesg`, `25_nftables`, `43_boltd`,
`50_alsa`, `55_tlp`, `62_plasma-setup`, `63_live-installer` and `64_live-screenreader`. Most apply a
setting and exit. `25_nftables` and `12_zram` hand their result to the kernel, which keeps it.

For these, `service status` reports what the script applied in place of a running process:
`sysctl: applied`, the zram device and its nominal size, or whether a firewall ruleset is loaded. A
script with nothing to report prints nothing, and `service list` shows `—` for it.

The `STATUS` cell of `service list` shows the first line that is not blank, then ` (+N more)` for
the lines after it, cut with `…` to the width of the terminal. The logical volumes and TLP put a
one-line summary first for that reason:

| Service | First line | Then |
|---|---|---|
| `lvm` | `lvm: A of N logical volumes active`, or `lvm: no logical volumes` | The full `lvs` table |
| `lvm`, without `sudo` | `lvm: needs root to list volumes` | Nothing; `lvs` reads the volume groups only as root |
| `lvm`, when `lvs` fails | `lvm: lvs could not list volumes` | Nothing |
| `nftables` | `nftables: ruleset loaded`, or `nftables: no ruleset loaded` | Nothing |
| `nftables`, without `sudo` | `nftables: needs root to read the ruleset` | Nothing; the kernel hands the ruleset only to root |
| `tlp` | `tlp: enabled, profile performance/AC, power source AC` (the state, the TLP profile and the power source) | The whole of `tlp-stat -s` |
| `tlp`, without `sudo` | `tlp: Error: missing root privilege.`, TLP's own refusal | The whole of `tlp-stat -s`, its refusal included |

So `sudo service list` shows a cell such as `lvm: 1 of 1 logical volumes active (+2 more)`, and
`sudo service status lvm` or `sudo service status tlp` prints the summary with everything under it.

Two report a process after all:

- `service status boltd` says whether the bus has `boltd` running.
- `service status udev` says whether `udevd` is running, because `udevd` runs on its own once the
  script has started it.

## Periodic jobs

A periodic job is a command the machine runs for you at set times, such as a nightly backup or the
daily check for updates. This section shows where the jobs are written down, how to read one, and
how to add your own.

Two schedulers run side by side, each with its own job:

- **`snooze`** runs the jobs the system ships, one line per job in a file ending `.timer` under
  `/etc/kdos/timers.d/`. It also runs your own jobs from `~/.config/kdos/timers.d/`, in the same
  format (see [Your own jobs](#your-own-jobs)).
- **cronie** runs your own jobs from a crontab, the schedule file of the `cron` family of tools
  (`crontab -e`, or System Settings' Task Scheduler).

cronie is built to read no system crontab, so a job is never in both. A timer line looks like this:

```text
NAME  TIMESPEC...  --  COMMAND...
```

Blank lines and lines starting with `#` are ignored. For example, the shipped update check:

```text
update-check  -H 4 -M 17 -s 8h  --  kdos update check --out /var/lib/kdos/update.json
```

`snooze` is a small program that sleeps until the clock matches its options, runs a command once
and exits. At boot `18_timers` starts one `snooze` per line under the supervisor, as the service
`kdos-timer-NAME`. When `snooze` exits after a run, the supervisor starts it again and it sleeps
until the next slot. That gives one process per job and no shared schedule file to corrupt.

To see the jobs, run `service status timers`. It shows every job and exits non-zero when any of
them is down, including one skipped at boot because its command is not installed.
`ksvc check kdos-timer-update-check` shows one.

**The timespec** is `snooze`'s own options, unchanged: `-H 4 -M 17` is 04:17, `-d /2` is every
second day. `snooze(1)` is the full reference.

**Missed runs.** `-s` sets the slack, which is how late a job may still run. A machine that was
*asleep* at the slot runs the job once when it wakes, if it wakes within the slack. It runs once,
not once per missed slot, so a laptop closed for a fortnight does not run fourteen catch-up jobs.

`-s` does not cover a machine that was *off*. A `snooze` that has just started looks forward from
now, so a slot that passed before boot is missed until the next one. `-t FILE` changes that:
`snooze` then counts from that file's modification time, and the slack covers the gap. A job that
must run even when the machine was off across its slot needs both `-s` and `-t`.

**The command is a list of words, not a shell line.** There is no pipe, no redirection and no
`&&`. Two things follow from that:

- A program that writes a file takes a flag naming it, which is why `kdos update check` has
  `--out`.
- Quotes are not interpreted. The line is split on spaces, so `-- kdos notify "Good morning"`
  passes `"Good` and `morning"` as two arguments. A program that needs a sentence reads it from a
  file of its own, which is what `kdos remind` does.

Because of this the table is parsed and never run by a shell, so a line cannot run anything its
author did not write.

**Errors.** A line with no `--`, no command, or a name containing anything but letters, digits,
`_` and `-` is reported at boot and skipped. A line whose command is not installed is skipped with
a `[SKIP]` line. Nothing is guessed at, because a job that silently never started looks exactly
like one that has not fired yet.

The jobs that ship in the system table:

| File | Runs | When | Why then |
|---|---|---|---|
| `10-update-check.timer` | `kdos update check --out /var/lib/kdos/update.json` | 04:17, slack 8 h | Compares the installed packages with the ports tree and the release information already on the machine, for Discover and the update tray. It downloads nothing; not at midnight, because it reads the whole ports tree |
| `20-fstrim.timer` | `fstrim -a` | 12:47, slack 20 h | See below |

No shipped job reaches the network. A newer release's signed indexes are fetched in one of two
ways, and neither downloads a package:

- When Discover opens or someone presses **Refresh** on its Updates page, at most once an hour
  (sooner after a check that found no network, or once a USB stick was opened or taken out).
- With `kdos update fetch` at a prompt.

The firmware metadata comes with each release (see
[Firmware updates](#thunderbolt-phones-smart-cards-and-firmware-updates)).

`fstrim` tells an SSD which blocks are free. The installer mounts ext4 and XFS without the
`discard` option, so without this job the drive's write speed and wear degrade as it fills. btrfs
and f2fs discard on their own, and a device that cannot discard is skipped.

The slot is at midday because `fstrim` has no timefile to pass to `-t`, so a slot the machine was
off for is missed. A desktop switched off every night would never reach an overnight slot.

### Your own jobs

Put your own jobs in `~/.config/kdos/timers.d/*.timer`, in the same format. The `timers` service
of your own services runs them (see [Services](#services)). It runs from your first login of any
kind, the desktop or a console, to your last, and with no login at all if you linger
(`loginctl enable-linger`).

Each line runs in a loop that starts `snooze` again after every run, so a job fires at every
occurrence of its slot. A file added or edited while you are logged in is read at the next start of
the service, or now with `service --user restart timers`. The `README` beside your table says the
same, with an example.

Differences from the system table:

- A line that does not parse, whose command is not installed, or whose timespec `snooze -n` rejects
  is skipped. If a job never fires, check the line with `snooze -n <timespec>`, which prints the
  next five times it would run.
- A job's error output is in `$XDG_RUNTIME_DIR/ksvc/kdos-svc.timers.log` and in the system log.
- A job that must run whether or not anyone is logged in belongs in the system table.

Give each job a minute of its own. A laptop that wakes after its slots have passed runs every job
whose slack covers the gap at the same moment, and jobs that start together compete for one disk.
That is why the backup job below sits at 03:40 and not beside the 04:17 update check.

Two jobs ship in the skeleton copied into each new home (`/etc/skel`), and one in
`/etc/kdos/user-services` for everyone:

| Job | Runs | State |
|---|---|---|
| `20-updatedb.timer` | `kdos-updatedb` at 03:05 | Enabled — see [Finding a file by name](#finding-a-file-by-name) |
| `10-backup.timer` | `kdos backup run` at 03:40 | Commented out: a first backup of a home directory can take hours, and should be something you chose — see [Backups](#backups) |
| `40-box-gc.timer` | `kdos-box gc` every ten minutes | Stops boxes past their `autostop` time — see [Idle boxes](applications.md#idle-boxes) |

## The login screen

The login screen is where you pick an account and type its password. This section says what starts
it, where its settings are kept, and where to look when it does not appear.

`/etc/inittab` gives `tty1`, the first console, to `kdos-dm`, which starts SDDM, the login screen,
once the boot scripts have finished. The login screen runs on
[KWin](../06-reference/glossary.md#kwin), the program that draws every window, with no X server,
in the KDOS look and the machine's accent. It lists the accounts with a user ID from 1000 to
60000.

Two things are there for when it fails:

- `tty2` is a plain text login prompt. It is the recovery console to use when the login screen or
  the desktop does not come up.
- When SDDM cannot start, or exits three times within a minute, `kdos-dm` puts a text password
  prompt on `tty1` in its place. It never logs anyone in automatically in that case.

System Settings → Login Screen (SDDM) sets the theme, the automatic login and the session, as an
administrator. Its settings, and the installer's, are in `/etc/sddm.conf.d/kde_settings.conf`.
KDOS's own SDDM settings are in `/etc/sddm.conf.d/00-kdos.conf`. Where the two disagree,
`kde_settings.conf` wins:

| File | Holds |
|---|---|
| `/etc/sddm.conf.d/00-kdos.conf` | The Wayland greeter on KWin, the KDOS session wrapper, no X sessions, the account range and the `kdos` theme |
| `/etc/sddm.conf.d/kde_settings.conf` | `[Autologin]`: the account logged in without a password, and the session. The live medium ships the `kdos` account there; an installed machine has it only on an encrypted root that asked for it (see [6. Accounts](installation.md#6-accounts)) |

**Automatic login.** With automatic login, the account's password store, KWallet, has no login
password to open with. It asks for its own the first time a program stores a secret.

An automatic login can start behind the lock screen, which then asks for the password. The
installer sets this with *Start the session locked*, as `/etc/kdos/autologin-xdg/kscreenlockerrc`,
which only automatic logins read.

**Your shell profile runs first.** A session started from the login screen runs your login shell's
profile first, so `/etc/profile`, `/etc/profile.d` and your own `~/.bash_profile` reach Plasma. A
command there that waits holds the desktop back behind the login screen.

**Logs.** The session's own log is `~/.local/share/sddm/wayland-session.log`, and the login
screen's is `/var/log/sddm.log`.

## Users and groups

An account is one person's login, and a group is a named set of accounts that share a permission.
This section covers who may administer the machine, which groups open which hardware, and how to
add and remove an account.

One account ships: `kdos` (UID 1000), a member of `wheel`, `users` and the hardware groups below.
The installer asks for its password; on the live image it is `kdos`.

**`wheel`** is the administrator's group. Membership counts in four places:

- **`sudo`.** `sudo` grants on it, through the one line `%wheel ALL=(ALL) ALL` in
  `/etc/sudoers.d/00-sudo`, which asks for your own password. The same file keeps `EDITOR`,
  `VISUAL` and `SUDO_EDITOR` through `sudo`, so `sudoedit` and `visudo` open the editor your shell
  names (without one, `nvim`, else `nano`).
- **Administrator prompts on the desktop.** polkit counts `wheel` as the administrators. System
  Settings, Discover and Partition Manager ask a `wheel` member for their own password where an
  administrator is needed, through Plasma's authentication dialog.
- **Some actions with no password, or one that is remembered.** Two things a `wheel` member at the
  machine does as a matter of course need no password at all: editing system network connections,
  and mounting, unlocking and formatting internal disks. A few more ask for the password once and
  keep the answer for five minutes: managing the system's virtual machines, repartitioning with
  GParted, saving a root-owned file from Kate.
- **Changes through the root daemons.** The root daemons check `wheel` too, before accepting a
  configuration change.

**Every account, in a group or not,** has what a desktop needs. Suspend, power-off and restart,
network and Bluetooth connections, removable media, the brightness, the power profile and the time
zone are granted to whoever is at the machine, in the active local session, and to nobody logged in
from elsewhere. The time zone is granted through `kdos timezone`; the Date & Time page asks for an
administrator whatever it changes (see [Media, colour and time](#media-colour-and-time)).

**An account outside `wheel`** can therefore run a desktop and power it down. `sudo` refuses it,
but two routes to an administrator's work stay open to it:

- It can still answer a polkit prompt. The authentication dialog asks for an administrator's
  password, a `wheel` member's. It asks for root's (`Authenticating as root`) when no account is
  in `wheel`, as on a machine installed with Administrator unticked.
- `su -c '<command>'` runs a root command with root's password.

Such an account is made an administrator with `su -c 'usermod -aG wheel <name>'`, or in System
Settings → Users after root's password, by setting it to Administrator. The membership takes
effect at its next login.

The rules are in
[The security model](../03-architecture/security-model.md#polkit-and-the-authentication-agent).

The hardware groups of the `kdos` account, and what removing each would silently stop:

| Group | Makes usable without root |
|---|---|
| `dialout` | Serial adapters, debug probes, SDRs, instruments, security keys, cameras, scanners, phones — see [the udev rules](#the-device-groups-and-the-udev-rules) |
| `audio` | Sound devices |
| `video` | The GPU's display nodes, cameras, and a monitor's DDC/CI line |
| `render` | GPU rendering and compute |
| `input` | Input devices and game controllers' raw HID |
| `kvm` | `/dev/udmabuf`, through which QEMU's virtio-gpu shares a guest's display buffers with the host without copying them. `/dev/kvm`, `/dev/vhost-net` and `/dev/vhost-vsock` are open to every account, so running a guest needs no group; see [Virtual machines](../../kfs/16-wiki/virtual-machines.md) |
| `cdrom` | Optical drives |
| `lpadmin` | Adding and managing printers in CUPS |
| `tty` | Writing to other terminals' devices, as `write` and `wall` do |

**Adding a user.** System Settings → Users adds, changes and removes accounts, and sets each one's
picture, as an administrator. It makes an account with a group of its own name, in `audio`, and in
`wheel` when you choose an administrator.

Every account any tool makes joins `audio`. The line `GROUPS=audio` in `/etc/default/useradd` is
`useradd`'s default, and `audio` carries PipeWire's real-time limits, without which sound drops
out under load. `useradd -G` replaces that default instead of adding to it, so a list given by
hand names `audio` again.

To give the new account the hardware groups as well, or to do the same from a prompt, use the
`shadow` tools. The first command below makes the account `alice` with a home directory (`-m`), a
list of extra groups (`-G`) and a login shell (`-s`). The second sets its password. Both change
the account files, so both need `sudo`:

```sh
sudo useradd -m -G users,audio,video,render,input -s /bin/bash alice
sudo passwd alice
```

Add `wheel` for an administrator, and `dialout`, `cdrom`, `kvm`, `lpadmin` and `tty` from the table
as needed. Four things to check afterwards:

- **Boxed applications** run rootless podman, which needs a range in `/etc/subuid` and
  `/etc/subgid` for the account. `grep alice /etc/subuid` shows whether `useradd` added one. The
  shipped files give `kdos` the range starting at 100000 and `root` the one starting at 200000,
  65536 IDs each, so a range added by hand for another account must not overlap those.
- **`/run/user/<uid>`** needs nothing: turnstile makes it at the account's first login and removes
  it at the last.
- **The home is private** with nothing to do. `HOME_MODE 0700` in `/etc/login.defs` makes every
  home `useradd -m` creates mode `0700`, which only its owner can open. That is the mode the
  installer gives its own account, and it applies whether System Settings, Plasma Setup or a prompt
  made the account. `ls -ld /home/alice` shows `drwx------`.
- **Empty directories** are not in the home `useradd -m` makes. It copies `/etc/skel`, which
  carries no empty directory, and the image build creates the empty directories in the `kdos` home
  alone. Mail, the calendar and address book each expect theirs to exist, so create them as the
  new account: `mkdir -p ~/Mail ~/.local/share/calendars/personal ~/.local/share/addressbooks/personal`.

No account keeps a mailbox. Nothing on KDOS delivers local mail, so `/etc/login.defs` names no mail
spool, `/etc/default/useradd` sets `CREATE_MAIL_SPOOL=no`, and `useradd` and `userdel` neither
make nor look for one.

**Removing a user.** End the account's processes first, then remove it with its home directory.
The three commands below log the account out, end whatever it still has running, and delete it:

```sh
sudo loginctl terminate-user alice
sudo pkill -u alice
sudo userdel -r alice
```

Each step has a reason:

- The account's own services, its `ssh-agent` among them, stop at its last logout, which `loginctl
  terminate-user` brings about.
- Anything else it left running, such as a program started with `nohup`, keeps running until it is
  ended. `userdel` refuses an account with a running process, printing `user alice is currently
  used by process <pid>` and exiting 8 with nothing removed.
- `userdel -r` also takes the account's own group and its `/etc/subuid` and `/etc/subgid` ranges.

If `/etc/sddm.conf.d/kde_settings.conf` logs the account in automatically, change that first, on
the Login Screen page. Otherwise the machine boots to a login nobody can complete.

### Another login shell

bash is every account's shell and the only one on the image. zsh and fish are ports, and
`/etc/shells` lists both already, so `chsh` accepts either once it is installed:

```sh
sudo kdos update install fish
chsh -s /usr/bin/fish
```

The change takes effect at the next login. The graphical session reads `/etc/profile` and your
`~/.profile` for a shell other than bash or zsh, so the desktop's environment is the same whichever
you choose, and a console or SSH login into fish reads `/etc/profile` through
`/etc/fish/conf.d/kdos-profile.fish`. In fish, `Ctrl+R` is atuin's history search, as in bash and
zsh, once atuin is installed. `chsh -s /bin/bash` goes back.

### A security key for sudo

A FIDO2 or U2F security key can answer `sudo` with a touch, through `pam_u2f`. It is a port, not on
the image, and installing it changes no login: no PAM stack names it until you add the line. First
install it and register the key for your account, touching the key when it blinks:

```sh
sudo kdos update install pam_u2f
mkdir -p ~/.config/Yubico
pamu2fcfg > ~/.config/Yubico/u2f_keys
```

Then open a root shell with `sudo -i` in a second terminal and keep it open until the end: a
mistake in a PAM stack can leave `sudo` refusing everyone, and that shell is then the way back. In
the first terminal, run `sudoedit /etc/pam.d/sudo` and add one line above
`auth include system-auth`:

```
auth      sufficient  pam_u2f.so cue
```

`sufficient` makes a touch enough, and with no key plugged in `sudo` asks for the password as
before. For the key as a second factor instead, put `auth required pam_u2f.so cue` below the
`system-auth` line, so `sudo` wants the password and the touch. `cue` prints the prompt to touch
the key. Test with `sudo -k; sudo true` before closing the root shell. The lock screen's own
security-key unlock is not built (see
[Known gaps](../06-reference/known-gaps.md#a-security-key-unlocks-nothing-until-you-add-it-to-a-pam-stack)).
`/etc/pam.d/sudo` belongs to the `sudo` package, so check that the line is still there after `sudo`
is updated. `man pam_u2f` lists the module's options, among them `pinverification=1`, which asks
for the key's PIN as well.

## Storage

This section covers what the machine does with its disks: the check at boot, swap, removable
media, sharing a folder with other machines, and kernel limits a program asks to raise.

**Filesystem checks at boot.** Before anything is mounted, `rcS` runs `fsck -A -R -T -a`. `fsck`
is the tool that checks a filesystem for damage, and `/etc/fstab` is the file that lists the
filesystems to mount. Every `/etc/fstab` filesystem with a non-zero pass number is checked and
repaired where that is safe, except the root, which the
[initramfs](../06-reference/glossary.md#initramfs) checked before mounting it. The report goes to
`/run/kdos-fsck.log`.

A filesystem left with uncorrected errors is still mounted, and the boot splash says so, so the
machine does not stop behind the splash. Read the log and repair the filesystem by hand from
`tty2`. A filesystem on an LVM volume group that the initramfs did not activate is checked and
mounted later by `03_lvm`, which appends to the same log.

**Swap** is space the kernel moves idle memory to when memory runs short. `rcS` runs `swapon -a`
at boot, after `mount -a`, so any swap partition or swapfile in `/etc/fstab` is used. The
installer can create a swapfile, or a swap partition on its erase plan, and writes the `fstab`
line for either, naming a partition by its UUID; see
[kinstall](../04-programs/kinstall.md#the-pages).

**zram** is compressed swap held in RAM, set up by `12_zram` from `/etc/kdos/zram.conf`:

```ini
size = 50
algorithm = zstd
```

| Key | Means | Default |
|---|---|---|
| `size` | How much swap the device may claim to hold, as a percentage of RAM (1–90). It is not the memory the device occupies, since compressed pages live in that same RAM. A value outside 1–90 is reported and replaced with 50 | `50` |
| `algorithm` | The compression algorithm. One the running kernel lacks is reported, and the kernel's default is used | `zstd` |

The device is used ahead of disk swap (priority 100). Once it is up, `12_zram` changes two kernel
settings, and `service stop zram` puts both back:

- **zswap is turned off.** zswap is a compressed cache in front of whatever swap exists; in front of
  zram every page would be compressed twice. A machine whose zram did not come up keeps zswap in
  front of its disk swap.
- **`vm.page-cluster` is set to 0**, turning off swap read-ahead, which suits a disk's seek time
  but on zram only decompresses pages nobody asked for. `service stop zram` restores the default of
  3. The setting covers every swap device, which is why it is not in `/etc/sysctl.conf`.

**Removable media and disks.** Disks are reached through udisks2, which the desktop's Device
Notifier, Dolphin, Partition Manager, ISO Image Writer, GNOME Disks, K3b and the file dialogs all
use. `udisksctl` is the same from a prompt. `udisksd` has no service script: the system bus starts
it on the first request.

A removable device is mounted, as you, under `/run/media/<user>/<label>`, with `nosuid,nodev`.
A setuid program is one that runs with its owner's rights, and `nosuid` ignores that mark, so a
setuid program on someone else's stick cannot make anyone root.

Every request is decided by polkit:

- **A removable device.** Mounting, unlocking, ejecting and powering it off are granted to the
  person at the machine, in the active local session, with no password.
- **An internal disk, formatting and raw device access.** These are the administrator's. The rule
  in `/etc/polkit-1/rules.d/50-kdos.rules` grants them to a member of `wheel` at the machine
  without a password.
- **A request from anywhere else,** such as an SSH login. It gets polkit's default answer, which
  asks for an administrator's password or refuses.

```sh
udisksctl status                          # the drives udisks sees
udisksctl mount -b /dev/sdb1              # mount one; prints where
udisksctl unlock -b /dev/sdb1             # unlock a LUKS stick; asks for its passphrase
udisksctl power-off -b /dev/sdb           # safe to pull out
```

A Windows or Samba share is reached as `smb://server/share` in Dolphin or a file dialog. The
network place lists the servers that answer on the local network.

**Sharing a folder.** Dolphin's **Properties → Share** shares a folder over SMB, the Windows file
sharing protocol, as a Samba *usershare*, and you choose who may read or write it.
`/etc/samba/smb.conf` ships with the settings this needs. The first time, the tab takes you
through three steps before the share:

1. **Make Me a Group Member.** An administrator's password adds you to the `sambashare` group,
   whose members alone may add shares. Log out and in again afterwards. The tab says to restart
   the system, but a new login is enough. That login starts the Samba server, with no prompt,
   through the session's `kded-kdos` module and `kdos-powerd`, and from then on every boot starts
   it (see
   [Starting Samba for a shared folder](../04-programs/daemons.md#starting-samba-for-a-shared-folder)).
2. **Set Samba password.** A second administrator's password creates your entry in Samba's own
   password database, with the password other machines sign in to your shares with.
3. **Fix Permissions.** Home folders are private, so the server cannot reach a folder inside
   yours. The tab offers to let others pass through your home folder (not list or read it) on the
   way to the shared one.

Then **OK** makes the share. Four conditions apply:

- The Samba server does not run on a machine where nobody is in `sambashare` and nothing is
  shared, and the share cannot be made while the server is down. The tab then reports that a name
  cannot be converted to a SID.
- The prompts are polkit's for the person at the machine, so they fail from a session that is not
  the active one on its seat.
- `sudo touch /etc/service.disabled/samba` keeps the server from starting either way.
- Other machines reach a share only once the `smb` name is open in
  [the firewall](#opening-a-service).

**Kernel limits a program raises.** A KDE program sometimes changes a kernel setting for you, such
as Dolphin's or the file indexer's offer to raise the limit on watched files. The setting is
written as a drop-in, a small file of its own, under `/etc/sysctl.d`. `10_sysctl` applies every
drop-in at boot before `/etc/sysctl.conf`, so the change survives a reboot. A key in
`/etc/sysctl.conf` wins over the same key in a drop-in.

## Networking

Read this section when you want to join a network, set up a VPN or mobile broadband, or find out
where the machine sends its name lookups.

NetworkManager manages the network. It works with three helpers:

- `wpa_supplicant` for wireless.
- ModemManager for mobile broadband.
- A local `dnsmasq` for DNS, the system that turns a host name into a network address.

Who may change what depends on who is asking:

- **The person at the machine, with no password.** Connecting to a network, switching the radio, a
  hotspot and a VPN.
- **A member of `wheel` at the machine.** Editing a connection for every account on the machine.
  `wheel` is the group of accounts that may administer the machine.
- **Only with `sudo`.** Setting the hostname, setting machine-wide DNS and reloading
  NetworkManager's configuration.

Four tools reach the same connections:

| Tool | For |
|---|---|
| The network item in the tray | Networks, connecting and disconnecting, the hotspot, and the passphrase prompt |
| System Settings → Wi-Fi & Internet | Every connection: wired, wireless, VPN, mobile broadband, DSL, bridges and the rest, with their IP and DNS settings |
| `nmtui` | The full text interface |
| `nmcli` | Scripting |

**Connecting to wireless.** Click the network item in the tray, choose the network and type the
passphrase. The passphrase is kept in the connection profile, or in your KWallet when the
connection is yours alone.

**Sign-in pages (captive portals).** A hotel, café or airport network often wants you to sign in
on a web page first. An installed KDOS does not show that page by itself. The check that would
notice it is off, because it fetches a web address on every connection and every five minutes. In
the live session the check is on, so a machine started from the stick is offered the page.

- **With [encrypted DNS](#encrypted-dns) on,** turn it off first. The sign-in page's name is known
  to the network's own DNS server only.
- **While the check is off,** open any `http://` page in the browser to reach the sign-in page.
- **To turn the check on or off,** use the Welcome tour's **Privacy and Network** page.
  NetworkManager keeps the choice across restarts.
- **While the check is on,** NetworkManager fetches `http://networkcheck.kde.org/`, and the network
  item in the tray offers the sign-in page when one is in the way. The address is named in
  `/usr/lib/NetworkManager/conf.d/20-kdos-connectivity.conf`. A file of the same name in
  `/etc/NetworkManager/conf.d` can name another address.

**Password prompts after the first connection.** Any later question comes from Plasma's network
agent, which runs with the session. NetworkManager never prompts by itself. When a saved secret is
missing or refused, it asks the password agents registered with it, and fails the connection
silently if none answers. So a changed wireless key, 802.1X enterprise wireless and a VPN one-time
code all arrive as a dialog from the agent, not from the window you started in.

**DNS.** NetworkManager starts a caching `dnsmasq` on `127.0.0.1` and `::1`, the addresses that
mean "this machine", and feeds it the DNS servers of each connection. The shipped file
`/usr/lib/NetworkManager/conf.d/10-kdos-dns.conf` sets this up, and a file of the same name in
`/etc/NetworkManager/conf.d` overrides it.

DNS is split by domain:

- Each connection's servers answer for the domains in its search list.
- A name in no connection's list goes to the servers of the connections holding the default route,
  the route traffic takes when no more specific one matches.
- A VPN that carries only its own networks therefore answers only for its own domains.
- A VPN that takes the default route answers every other name as well.

`/etc/resolv.conf`, the file that tells programs which DNS server to ask, has one writer:
`resolvconf` (openresolv). NetworkManager, the fallback `dhcpcd` and `wg-quick` all go through it,
so none of them overwrites another's entries. After each change, `resolvconf` runs
`service restart nscd` when `service status nscd` reports it running. A `dnsmasq`, `named` or
`unbound` subscriber turned on in `/etc/resolvconf.conf` restarts its own service the same way.

### Encrypted DNS

Before a program opens a site it asks a DNS server for the site's address. That question normally
travels in the clear, so the network you are on can read the name of every site you open. Encrypted
DNS sends the question over HTTPS to a service you choose. That service then sees the names
instead, and the network sees only that you use it. It is off until an administrator turns it on.

To turn it on, open System Settings → Wi-Fi & Internet → Encrypted DNS, choose a service and press
Apply. It asks for an administrator's password, because the choice covers every account:

| Choice | Who answers |
|---|---|
| Off | The servers of the network you are on |
| Automatic | Whichever of the services below answers fastest |
| Quad9 | The Quad9 Foundation, Switzerland. Refuses names known to be malicious |
| Cloudflare | Cloudflare, United States |
| DNS4EU | DNS4EU, run for the European Union by Whalebone, Czechia |

Some names still go elsewhere, because only the network or the VPN can answer them:

- `.local` names go to Avahi, as before.
- A network's private domains go to its own servers: the ones it announces over DHCP that have no
  public suffix, such as `lan` and `home.arpa`, and the reverse names of its own addresses. A
  `.lan` name on a network that announces no domain goes to the service, which does not know it.
- A NetworkManager VPN's own domains go to the VPN. A VPN that carries all traffic answers every
  name while it is connected.
- While `wg-quick` holds a tunnel with a `DNS=` line, the tunnel's servers answer everything.

**It never falls back.** When the service cannot be reached, names do not resolve. A quiet return
to the network's servers would leave the setting reading on while the names went out in the
clear. So a network that blocks the service, or one with a sign-in page, needs Off for as long as
you use it, or until you have signed in. For the same reason turn it off on the page and not with
`service stop` or `service disable`, which stop the proxy and leave every lookup pointed at it.

A program that carries its own encrypted DNS, as browsers can, is not affected by this page.

Underneath, `dnscrypt-proxy` listens on `127.0.0.54` and the local `dnsmasq` asks it. The two files
that hold the setting are in
[Configuration](../06-reference/configuration.md#shell-environment), and
`service status encrypted-dns` says whether the proxy runs.

### VPNs and web sign-ins

**VPNs.** A VPN is an encrypted tunnel to another network. Three kinds work through
NetworkManager:

- **OpenVPN,** with certificate and password authentication. PKCS#11 hardware tokens are not
  supported by the OpenVPN build.
- **The corporate VPNs** AnyConnect, GlobalProtect, Fortinet, Pulse, F5 and Array, through
  `openconnect`. Its login, a form or a single sign-on page, opens in plasma-nm's window.
- **Cisco IPsec,** through `vpnc`.

WireGuard works two ways:

- `nmcli connection import type wireguard file wg0.conf` makes a NetworkManager profile, and its
  `DNS=` addresses go to the local `dnsmasq`. The names on the `DNS=` line become the tunnel's
  domains. A line with addresses only gives the profile the domain `~`, so the tunnel's servers
  answer every name. A `DNS=` line is dropped for an address family the `Address=` line has none
  of.
- `wg-quick up wg0` hands a `DNS=` line to `resolvconf`, which makes the tunnel's servers the only
  ones in `/etc/resolv.conf` until `wg-quick down wg0`.

**Web servers that ask for a Windows sign-in.** A web service tied to Active Directory, Microsoft's
directory service, asks the program for a Windows sign-in before it answers. libsoup is the HTTP
library under WebKitGTK, GStreamer's network sources, GeoClue and gvfs, and it answers both
challenges such a service sends:

- ***Negotiate*** is answered with the Kerberos ticket `kinit` left in your credential cache.
- ***NTLM*** first tries single sign-on through Samba's `/usr/bin/ntlm_auth`, which is why every
  libsoup consumer installs `samba`. That helper signs on only from `winbindd`'s cached
  credentials, and Samba here is built without winbind. So the attempt fails, and libsoup answers
  NTLM itself with the password the application asks for.

libsoup's TLS, the encryption behind `https`, is glib-networking's GIO module, loaded at run time.
A system without `glib-networking` therefore fails every `https` request at the handshake with
"TLS/SSL support not available".

**Mobile broadband** is a NetworkManager connection like any other. ModemManager finds a built-in
WWAN card or a USB modem (MBIM, QMI, QRTR or AT). You connect it in one of two ways:

- With `nmcli connection add type gsm ifname '*' apn <apn>`, where `<apn>` is the access point
  name your carrier gives you.
- With `nmtui`'s mobile broadband entry, which offers carriers from
  `mobile-broadband-provider-info`.

Some USB sticks first show up as a small read-only disk with the maker's Windows software.
`usb_modeswitch` switches such a stick into a modem when you plug it in, for the models it knows.
Give it about ten seconds; the disk goes and the modem appears. `/etc/usb_modeswitch.conf` turns
the switching off (`DisableSwitching=1`) and its log on (`EnableLogging=1`).

Plasma's network agent asks for a SIM PIN. `mmcli -m any` shows the modem as ModemManager sees it.
Members of `wheel` can unlock and enable a modem and read its text messages there without `sudo`.

**Other connection types:**

| Connection | Command |
|---|---|
| A phone's USB tethering, Android or iPhone | None: it is a wired connection that comes up by itself (see below) |
| PPPoE (DSL), carried by `pppd` | `nmcli connection add type pppoe ifname ppp0 pppoe.parent <ethernet> username <user> password <password>` |
| A phone's Bluetooth tethering | `nmcli connection add type bluetooth bt-type panu bluetooth.bdaddr <phone>`, after pairing the phone in System Settings → Bluetooth |
| A phone that offers only dial-up over Bluetooth | The same with `bt-type dun`, plus an APN |

**To use a phone's connection over its USB cable**, in the live session or on an installed
machine:

- *Android.* Plug the phone in, then turn on *USB tethering* in its settings, under the hotspot
  or tethering page.
- *iPhone or iPad.* Turn on *Personal Hotspot* and *Allow Others to Join*, plug the device in,
  unlock it, tap *Trust* and enter its passcode. `usbmuxd` does the pairing. If nothing appears,
  unplug it and plug it in again.

The phone then appears as an Ethernet card, and NetworkManager connects through it within a few
seconds. `nmcli device` shows it. This is a way to reach the network on a machine whose own
Wi-Fi needs firmware or a driver first.

### An access point with hostapd

The network applet's hotspot is the quick way to share a connection, and needs none of this.
`hostapd` is for a machine that *is* the network: an access point that stays up across reboots,
with or without an uplink. Setting one up takes four steps:

1. Install it with `sudo kdos update install hostapd`. Then write `/etc/hostapd/hostapd.conf`,
   starting from `hostapd.conf.example` beside it. `46_hostapd` starts `hostapd` at boot only when
   the program and that file both exist.
2. Tell NetworkManager to leave the wireless card alone, or both will try to drive it. Create a
   file in `/etc/NetworkManager/conf.d` containing

   ```ini
   [keyfile]
   unmanaged-devices=interface-name:<interface>
   ```

3. Give the interface an address, and run a `dnsmasq` of your own on it for DHCP and DNS
   (`interface=`, `bind-interfaces`, `dhcp-range=`), from an init script of your own in
   `/etc/init.d`. DHCP is the service that hands each client its address. `bind-interfaces` is
   required because NetworkManager's `dnsmasq` already answers on `127.0.0.1:53` and `::1:53`. A
   second `dnsmasq` without that option tries the wildcard address, fails with the port in use,
   and serves no clients.
4. Let the clients through the firewall. The shipped rules open DHCP and DNS only for
   NetworkManager's hotspot range `10.42.0.0/16`. Add a file in `/etc/nftables.d` that accepts
   `udp dport { 53, 67 }` and `tcp dport 53` with `iifname "<interface>"` in the `input` chain. If
   clients should reach anything beyond this machine, the file also accepts forwarding from that
   interface. See [Adding your own rules](#adding-your-own-rules).

### Syncing and serving on the network

Three programs answer other machines: Syncthing, which keeps folders the same on several machines,
mosh, a remote shell, and Caddy, a web server. The shipped firewall policy blocks them all. Each
has a name in [the firewall](#the-firewall) that you turn on first.

| Program | Start it with | Firewall name |
|---|---|---|
| Syncthing | **File Sync** in the menu, which runs `kdos-syncthing` in a terminal and opens the web interface on `127.0.0.1:8384`. Closing the terminal stops syncing | `syncthing`, on both machines |
| mosh | `mosh <user>@<host>` from the other machine; `mosh-server` is started over SSH | `ssh` and `mosh` |
| Caddy | `caddy run --config /etc/caddy/Caddyfile`, which serves `kiwix-serve` (expected on port 8080) over HTTPS on port 8443, with a certificate from Caddy's own local authority | `caddy` |

`kdos-syncthing` gives a user who has no Syncthing configuration a new one. In it, local discovery
is on, and global discovery, relays, NAT traversal and usage reporting are off. Two machines on one
network find each other, and nothing reaches a server outside it. An existing configuration is left
as it is.

### Network interface names

A network interface keeps its name from one release to the next. The name matters because a
connection profile can be tied to one interface (its `connection.interface-name`), and such a
profile connects to no interface of another name.

udev names each interface when it appears, in the initramfs and again in the running system. Two
parts of the eudev package decide the name, so an update in place brings them as well as a new
slot does:

- udev is built with `eudev`, eudev's own scheme for deriving names, as its default naming
  scheme.
- `/usr/lib/udev/rules.d/79-kdos-net-name.rules` leaves an interface its kernel name when the
  scheme gives it none.

Together they name interfaces like this:

| Interface | Name |
|---|---|
| A network card the firmware lists as on the board | Its onboard name, such as `eno1` |
| A card in a PCI slot the firmware numbers | Its slot name, such as `ens4` |
| Any other card on PCI, wired or wireless | Its path name, such as `enp3s0` or `wlp2s0` |
| A USB adapter | Its path name, such as `enp0s20u1` |
| An interface with none of those, the virtio card of a virtual machine among them | The kernel's name, such as `eth0` |

No interface is named after its MAC address. udev's newest scheme, `v261`, would name the virtio
card of a QEMU machine `ens3`, which is why the default is `eudev`.

Two kernel parameters change the names (see
[Limine and the kernel command line](../03-architecture/boot-and-init.md#limine-and-the-kernel-command-line)):

- `net.ifnames=0` keeps every kernel name.
- `net.naming_scheme=` takes another scheme, such as `v261`, in place of the default.

After either, a profile tied to the old name connects to nothing until it is tied to the new one:

```sh
sudo nmcli connection modify "<profile>" connection.interface-name <new-name>
```

## The firewall

A firewall decides which network traffic the machine accepts. Read this section when another
machine should reach something on this one, such as an SSH login or a shared folder, or when you
want to know why it cannot.

`/etc/nftables.conf` holds the firewall policy. `25_nftables` loads it before the network starts,
so the machine is never on the network unfiltered.

What the shipped policy does:

| Traffic | Rule |
|---|---|
| Incoming | Dropped unless a rule below accepts it |
| Forwarded | Dropped unless a rule below accepts it |
| Outgoing | Accepted |
| Replies to connections this machine opened | Accepted, incoming and forwarded |
| Invalid packets | Dropped |
| Loopback | Accepted |
| ICMPv6 | Accepted: destination-unreachable, packet-too-big, time-exceeded, parameter-problem, echo-request, router advertisements, neighbour solicitation and advertisement |
| ICMP | Accepted: destination-unreachable, time-exceeded, parameter-problem, echo-request |
| mDNS (UDP 5353), DHCPv6 client (UDP 546) | Accepted |
| NetBIOS name replies (UDP 137 to 137) | Accepted |
| WS-Discovery replies (from UDP 3702 to UDP 32768 to 60999) from private and link-local addresses | Accepted |
| `kdos share` (UDP 9999 and TCP 9009 to 9013) from private and link-local addresses | Accepted |
| DNS (UDP and TCP 53) and DHCP (UDP 67) from `10.42.0.0/16` | Accepted |
| Anything to or from `10.42.0.0/16` | Forwarded |
| DNS (UDP and TCP 53) from a `podman*` bridge | Accepted |
| From a `podman*` bridge, or to one through a published port | Forwarded |
| DNS (UDP and TCP 53) and DHCP (UDP 67) from a `virbr*` bridge (with `libvirt`) | Accepted |
| From a `virbr*` bridge (with `libvirt`) | Forwarded |

Why the less obvious rows are there:

- **ICMPv6** is answered because dropping it does not make IPv6 safer. Dropping it breaks neighbour
  discovery and path MTU discovery.
- **`10.42.0.0/16`** is NetworkManager's hotspot. NetworkManager gives each shared connection a
  `/24` from that range and runs `dnsmasq` on it. A packet this firewall drops cannot be let
  through by NetworkManager's own rules, so without these rows a client joins the hotspot and
  never gets an address. Outside that range the ports stay closed.
- **`podman*`** covers rootful podman's bridge networks: `sudo podman run`, rootful distrobox and
  any network `podman network create` makes. Rootful means run as root. These rows live in
  `/etc/nftables.d/40-podman.nft`. Without them a container gets an address, reaches nothing, and
  cannot resolve names, because `aardvark-dns` answers on the bridge's own address. Rootless boxes
  forward nothing and need neither.
- **`virbr*`** is the bridge libvirt makes for the network of its guests, the virtual machines it
  runs. The `libvirt` package installs these rows as `/etc/nftables.d/40-libvirt.nft`. With them, a
  guest of `libvirtd` gets its address and names from libvirt's `dnsmasq` and reaches the network
  through this machine. Without the package the rows are absent.
- **NetBIOS** is a reply, not a service. Name lookups on a Windows network are broadcasts that
  every machine answers from its own address, so the firewall cannot match them as replies to a
  connection. Without this rule the network place in Dolphin finds no Windows file servers.
  Nothing on the image listens on port 137. WS-Discovery answers (from UDP port 3702, from private
  and link-local addresses) are accepted for the same reason.
- **`kdos share`** finds the other machine by a multicast announcement on UDP port 9999, and the
  receiver then connects to the sender on TCP ports 9009 to 9013. Both are accepted from private
  and link-local addresses only. croc is the only program on the image that listens there, and
  only while a transfer runs.

### Opening a service

Anything that should be reachable from another machine needs a rule. sshd, a shared printer and a
served offline library are all blocked by default. There are two ways to add a rule, and they do
not interfere with each other: turning on a named service, described here, and writing a rule of
your own, described in [Adding your own rules](#adding-your-own-rules).

**By name, with System Settings → Firewall** or the command `kdos-power firewall`:

```sh
kdos-power firewall list          # every name, and whether it is on
kdos-power firewall ssh on
kdos-power firewall ssh off
```

| Name | Opens |
|---|---|
| `ssh` | TCP 22 |
| `http` | TCP 80 |
| `https` | TCP 443 |
| `ipp` | TCP 631 (sharing a printer) |
| `smb` | TCP 445 |
| `kiwix` | TCP 8080 (`kiwix-serve`) |
| `mqtt` | TCP 1883 and 8883 |
| `xmpp` | TCP 5222 |
| `nfs` | TCP 2049 |
| `babel` | UDP 6696 (Babel mesh routing, `babeld`) |
| `nut` | TCP 3493 (UPS status for other machines) |
| `snmp` | UDP 161 (the SNMP agent, `snmpd`) |
| `mumble` | TCP and UDP 64738 (a Mumble voice server) |
| `caldav` | TCP 5232 (Radicale's calendars and contacts) |
| `mail` | TCP 25, 143, 465, 587 and 993 (Maddy) |
| `irc` | TCP 6667 and 6697 (ngIRCd) |
| `dlna` | TCP 8200, and UDP 1900 for discovery (MiniDLNA) |
| `tryton` | TCP 8000 (the GNU Health server) |
| `caddy` | TCP 8443 (the shipped `Caddyfile`'s site) |
| `mosh` | UDP 60000–61000; also needs `ssh` |
| `syncthing` | TCP and UDP 22000, and UDP 21027 for discovery |
| `kdeconnect` | TCP and UDP 1714–1764 (KDE Connect with a phone) |
| `vnc` | TCP 5900 (this desktop over VNC, with krfb) |
| `rdp` | TCP 3389 (this desktop over RDP, with krdp) |
| `xonotic` | UDP 26000 (hosting a Xonotic game) |

Turning a name on or off needs an administrator:

- **At a prompt,** `kdos-power firewall <name> on` works for root and for a member of `wheel` with
  no password, and is refused for anyone else.
- **On the Firewall page,** the switches are held until **Apply**, and Apply asks for an
  administrator's password. polkit keeps it for a few minutes for that window, and asks again
  after that or once the page is opened again.

The meaning of each name is fixed inside `kdos-powerd`, not in the page you click, so no client
can open a port that is not on this list.

**Allow on this network?** A notification offers **Allow** or **Not on This Network** when all
three of these hold:

- Another machine knocks on a closed port that KDE Connect, krdp, krfb or `kiwix-serve` would
  answer.
- The program behind that port is running for you.
- You have not been asked about it on this network.

The answer is remembered per network and per service, in `~/.local/state/kdos/fwask`. **Allow**
opens the name as the Firewall page would.

`kdos-powerd` rewrites `/etc/nftables.d/50-kdos-services.nft` completely on every change and
reloads the firewall. Rules of your own in that file would disappear at the next toggle, so keep
them in a file of your own, as the next section describes.

### Adding your own rules

Anything the names do not cover is an edit to a file. `/etc/nftables.conf` carries commented
examples in its `input` chain, the list of rules for incoming traffic. Its last line,
`include "/etc/nftables.d/*.nft"`, reads every `.nft` file in that directory, and a file of your
own there is never touched by the Firewall page.

For example, this `/etc/nftables.d/60-local.nft` opens TCP 3000 for a development server, a port
no firewall name covers:

```text
table inet filter {
    chain input {
        tcp dport 3000 accept
    }
}
```

Two rules keep a file of your own working:

- **Add to `table inet filter` and do not declare a table of your own.** Reloading deletes and
  rebuilds only `inet filter`. That is so netavark's `inet netavark` table (rootful containers'
  address translation and published ports) and NetworkManager's `nm-shared-*` tables (the hotspot)
  survive. A table of your own would survive too, keeping its old rules beside the new ones.
- **Name the chain without a `type … hook` line.** That re-opens the existing chain. Repeating the
  hook declares a second chain, and the load fails.

Check the file, then apply it:

```sh
sudo nft -c -f /etc/nftables.conf     # check only
sudo service start nftables           # apply
```

`25_nftables` runs the same check before loading, so a file with a mistake is refused as a whole
and the rules already loaded stay in force. `sudo service stop nftables` removes the `inet filter`
table, which leaves the machine unfiltered until the next start. `sudo service restart nftables`
is a stop and then a start: when the file does not load, the start puts back the table the stop
removed.

## Hardware

This section covers what a device needs before it works: the firmware and microcode the kernel
loads, the groups and rules that let your account open a device, and the services behind
Bluetooth, Thunderbolt docks, phones, smart cards and firmware updates.

### Firmware

Firmware is the code a device needs loaded into it before its driver can use it. Read this when a
device is missing after installation or after you add new hardware.

KDOS takes its firmware from upstream's `linux-firmware` tree. The tree is installed with its own
script so that the alias links drivers ask for exist; an alias link is a second name for a
firmware file. The tree is split into eight packages by vendor: `firmware-intel`, `firmware-amd`,
`firmware-nvidia`, `firmware-realtek`, `firmware-mediatek`, `firmware-broadcom` (Broadcom's and
Cypress'), `firmware-qualcomm` (Qualcomm's and Atheros') and `firmware-misc` (the rest, the Cirrus
Logic and TI speaker amplifiers among it).

Between them they ship every blob an x86 kernel can request. A blob is a firmware file, shipped as
the vendor's binary. Only firmware for hardware this kernel cannot drive is left out (see the
[ports catalogue](../06-reference/ports-catalogue.md#boot)).

The installation medium, and so a new installation, carries Intel's, AMD's, MediaTek's, Realtek's,
Qualcomm's and Broadcom's, which are the graphics, Wi-Fi and Bluetooth of most machines.
`firmware-mediatek` also holds the firmware of the Marvell and Texas Instruments Wi-Fi chips and
of the small network cards. The other two are prebuilt packages. The medium has a part of one of
them, as `firmware-nvidia-live`: enough for a GeForce GTX 950 to an RTX 40, not for an RTX 50.

`linux-firmware` is the meta that installs all eight; a meta is a package that holds nothing itself
and installs others. A laptop whose speakers are driven by a Cirrus Logic or TI amplifier plays
nothing through them until `firmware-misc` is installed; headphones work.

`kdos hardware` lists each device and whether it works, and names the firmware package of one that
lacks it.

`kdos firmware sync` installs what this machine's hardware asks for and has not got. Installing
needs `sudo`; the dry run only reports:

```sh
kdos firmware sync --dry-run   # which ports, and the device or failed load that asks for each
sudo kdos firmware sync        # install them, prebuilt
sudo kdos firmware sync --all  # every vendor port
```

The command works out what is missing from three sources: each device's modalias under `/sys` (the
identity string the kernel uses to match a device to its driver), the firmware files its driver
declares, and the kernel log's failed firmware loads. It maps each missing file to the port that
ships it through `/usr/share/kdos/firmware-map`. The command is described in
[kdos firmware](../04-programs/kdos-command.md#kdos-firmware).

Two things run it, or offer to, without your asking:

- **On the live medium, or on an installed machine after new hardware,** the session raises a
  notice naming the port. Its **Install** button opens `sudo kdos firmware sync` in Konsole
  (`su -c 'kdos firmware sync'`, with root's password, for an account outside `wheel`).
- **The installer** runs it into the new disk when it has a network.

Some hardware has firmware that is not on the medium: an NVIDIA RTX 50, a laptop's Cirrus Logic
or TI speaker amplifier, a server network card. A live session on such hardware lacks that
device, or for the GPU draws in software, until the command has run.
The session needs another way onto a network to run it (see
[Known gaps](../06-reference/known-gaps.md#the-installation-medium-leaves-rtx-50-and-the-less-common-firmware-out)).

**Sound firmware.** `sof-firmware` is separate and is needed for audio on Intel Tiger Lake and
newer. It carries both the DSP firmware and the topology files. Firmware without its topology
loads and produces no sound.

**The wireless regulatory database.** `wireless-regdb` is the table of which radio channels and
power levels each country allows. It is built from upstream's `db.txt` and ships with upstream's
signature. The kernel checks that signature and rejects an unsigned or altered database silently.
The radio then stays on the restrictive world settings: no 5 GHz DFS channels and reduced transmit
power. The build verifies the signature against the database it produced and fails on a mismatch,
so an edited `db.txt` never ships.

The country comes from your time zone. The installer, the Date & Time page and `kdos timezone` all
write the zone's country code to `/etc/modprobe.d/kdos-regdom.conf` as cfg80211's
`ieee80211_regdom`, and set the running radio to it. A zone with no country, such as `UTC`, removes
the file and returns the radio to the world domain `00` at once. `kdos doctor` warns when the radio
is still on the world domain, and `sudo iw reg set <CC>` changes it until the next boot.

### Microcode

Microcode is the processor maker's set of corrections for a CPU, loaded into it at each boot. This
section says where it comes from and how to check that it is applied.

The kernel's early loader applies CPU microcode, and it runs before any filesystem exists. So the
microcode is carried as an uncompressed archive in front of the
[initramfs](../06-reference/glossary.md#initramfs): Intel's from the `intel-ucode` package and
AMD's from `firmware-amd`. Late loading is off in the kernel, so this is the only way microcode is
applied.

```sh
kdos doctor        # whether the initramfs carries this CPU's microcode, and the running revision
```

The check exists because an initramfs rebuilt without microcode has no symptom: the processor
keeps whatever revision the firmware loaded.

### The device groups and the udev rules

Read this when a program cannot open a device you have plugged in, such as a serial adapter, a
development board, a radio or a scanner.

Opening a device as a normal user takes two things: membership of a group, and a udev rule that
gives that group the device. udev is the service that sets up an entry under `/dev` for each
device as it appears. Neither the group nor the rule works alone. The KDOS rules live in
`/etc/udev/rules.d`:

| Rules file | Devices | Group |
|---|---|---|
| `70-kdos-serial.rules` | Serial ports: USB adapters (`ttyUSB*`, `ttyACM*`) and the on-board UARTs (`ttyS*`, `ttyAMA*`), plus the raw USB devices of FTDI, Prolific, Silicon Labs and WCH bridges, which libftdi1 and libserialport open | `dialout` |
| `70-kdos-debug.rules` | In-circuit debuggers and programmers, raw USB and HID: CMSIS-DAP from any vendor, ST-Link, J-Link, Atmel-ICE, PICkit, USBasp, USB-Blaster, XDS110, Nu-Link, KitProg and the rest of openocd's and openFPGALoader's cables | `dialout` |
| `70-kdos-sdr.rules` | Software-defined radio front ends: every RTL2832U stick librtlsdr knows, HackRF, Airspy, bladeRF, SDRplay and Mirics, LimeSDR, the USRP B-series, ADALM-Pluto, the FUNcube Dongles (their HID node too), Perseus, RFNM and Fobos | `dialout` |
| `70-kdos-usbtmc.rules` | USB Test & Measurement: scopes, meters, function generators — `/dev/usbtmc*` and the raw USB device pyvisa-py opens | `dialout` |
| `70-kdos-sigrok.rules` | Every logic analyser, scope and meter libsigrok's `60-libsigrok.rules` marks | `dialout` |
| `70-kdos-gpio.rules` | `/dev/gpiochip*`, for libgpiod's tools and the GPIO cables of openocd and openFPGALoader | `dialout` |
| `70-kdos-fido.rules` | FIDO2/U2F security keys, for `ssh-keygen -t ed25519-sk` and the `fido2-*` tools | `dialout` |
| `70-kdos-camera.rules` | PTP/MTP cameras, for gphoto2 | `dialout` |
| `70-kdos-scanner.rules` | Flatbed and sheet-fed scanners, for SANE | `dialout` |
| `70-kdos-ptouch.rules` | Brother P-touch label printers, which `ptouch-print` drives over raw USB | `lpadmin` |
| `70-kdos-gamepad.rules` | Game controllers' raw HID, for SDL's HIDAPI drivers | `input` |
| `70-kdos-i2c.rules` | The DDC/CI line of a display controller, for `ddcutil` | `video` |

Three more files there grant no group:

- **`70-kdos-live-medium.rules`** hides the medium a live session is running from, the device
  mounted at `/mnt/iso` and the partitions of its disk, from udisks (`UDISKS_IGNORE`). It is
  therefore not offered for opening or ejecting. Another KDOS stick plugged in is listed like any
  stick.
- **`70-kdos-floppy.rules`** hides the drives of the legacy floppy controller (`fd0`, `fd1`) from
  udisks. The controller cannot tell whether a disk is in, so an empty drive, as QEMU's default
  machine has, would be offered for mounting. A USB floppy is a SCSI disk and stays listed, and
  `/dev/fd0` is still reachable by its path.
- **`99-qemu-tablet.rules`** marks QEMU's emulated USB tablet as a plain pointer, so in a virtual
  machine the pointer is handled as a mouse rather than as a graphics tablet or a joystick.

Packages add three more: `libmtp`'s rules give phones to `dialout`, `gpsd`'s
`/usr/lib/udev/rules.d/70-kdos-gpsd.rules` handles GPS receivers (below), and `eudev`'s
`/usr/lib/udev/rules.d/79-kdos-net-name.rules`, which grants no group, leaves a network interface
the kernel's name when it has no onboard, slot or path name (see
[Network interface names](#network-interface-names)).

Every rule that names a device node sets `MODE="0660"`, readable only by the owner and group, so
other accounts on a shared machine cannot read these devices.

Some rules are deliberately narrow:

- **i2c** matches only adapters whose PCI parent is a display controller
  (`ATTRS{class}=="0x03*"`). `/dev/i2c-*` also covers the chipset's SMBus, where every memory
  module's configuration chip sits, and a stray write there can leave a machine that will not boot.
  `ddcutil` ships a broader rule of its own, which its package removes.
- **gpio** is not narrowed and does not need to be. The kernel refuses a line a driver already
  holds, and a GPIO keeps no state across a reset.

**Where a grant reaches.** The KDOS rules grant through their group alone, so a device is
reachable from any login of a member, console and SSH included. One device has a second grant. The
display controller's DDC line is also tagged `uaccess`, which elogind turns into an access entry
for the person at the machine. The brightness of an external monitor therefore works for any
account in the foreground session.

eudev's own `50-udev-default.rules` gives the real-time clocks (`/dev/rtc*`, mode 0660) and the PTP
clocks (`/dev/ptp*`, mode 0664) to `clock`, a group no account is in, so only root sets a clock.

**Upstream rules that are left out.** Many packages bring udev rules of their own. KDOS leaves
some of them out:

- **Rules that grant access through a `plugdev` group are not installed.** There is no `plugdev`
  group, and udev turns an unknown group into root. That is why libfido2's `70-u2f.rules` and the
  rules of rtl-sdr, hackrf, airspy, bladeRF, openocd and openFPGALoader are absent, and the KDOS
  files above cover their devices.
- **stlink's rules are removed** because they make every ST-Link writable by every account
  (`MODE:="0666"`).

Where upstream separates identifying a device from granting it, the identification is kept and the
grant is KDOS's. Each `70-kdos-*` file turns the upstream mark into the group:

- libsigrok's `60-libsigrok.rules` sets `ID_SIGROK`.
- sane-backends' `20-sane.hwdb` and `65-libsane.rules` set `libsane_matched`.
- eudev's `fido_id` sets `ID_SECURITY_TOKEN`.

So the FIDO rule covers every key whose HID descriptor declares FIDO, and the scanner rule every
scanner a SANE backend supports.

**Modules loaded by name.** A module is a driver the kernel loads on demand. Some drivers declare
nothing udev can match, so files in `/etc/modules-load.d` load them at boot through `02_modules`:

| File | Loads | Without it |
|---|---|---|
| `kdos-i2c.conf` | `i2c-dev` | No `/dev/i2c-*`, and the i2c rule has nothing to grant |
| `kdos-hwmon.conf` | `nct6775` (Nuvoton), `it87` (ITE), `drivetemp` (SATA disk temperature) | `sensors` and System Monitor show CPU and GPU temperatures only — no fans, voltages or board temperatures |
| `kdos-containers.conf` | `tun`, `overlay` | Container networking and overlay storage |
| `kdos-drm.conf` | `qxl`, `vmwgfx`; it also names `virtio_gpu` and `bochs`, which are built into the kernel | Virtual machines' display drivers |

Each hwmon driver, the kind that reads temperatures, fans and voltages, binds only a chip it
finds. On other hardware, or where the firmware has claimed the chip, the load fails and
`02_modules` logs a skip line carrying `modprobe`'s own error as the reason. `sensors-detect` is
not shipped, because it probes the SMBus by writing to it. `fancontrol` is shipped, and nothing
starts it.

**One blacklist.** A blacklist entry stops the kernel from loading a module by itself.
`/etc/modprobe.d/kdos-sdr.conf` blacklists `dvb_usb_rtl28xxu`. Otherwise the kernel claims an
RTL2832U dongle as a TV tuner when it is plugged in, and SDR programs cannot open it even though
`lsusb` lists it.

**Software-defined radio.** Each radio the SDR rule covers has two parts:

- Its own library and tools: `rtl-sdr`, `hackrf`, `airspy` and `bladerf`.
- A SoapySDR module: `soapyrtlsdr`, `soapyhackrf`, `soapyairspy` and `soapybladerf`, in
  `/usr/lib/SoapySDR/modules0.9`.

`SoapySDRUtil --find` lists what is plugged in, and a SoapySDR program reaches it, for example
`rtl_433 -d driver=hackrf`. Two radios have limits:

- **A bladeRF streams nothing until its FPGA image is loaded.** That image is Nuand's and is not
  shipped. Put it in `~/.config/Nuand/bladeRF/` or `/etc/Nuand/bladeRF/`, or let a bladeRF 2.0
  load it from its own flash.
- **SDRplay receivers are granted but have no driver,** because SDRplay's API is a closed library.

**Drawing tablets** need no group. KWin opens them through libinput, and System Settings →
Drawing Tablet maps the pen and its buttons. libinput uses `libwacom`'s database to pair the
stylus with its pad, group the pad's buttons and rings, and tell a screen tablet from a desk one.
`libwacom-list-local-devices` shows what it recognised.

A model missing from the database works as a plain absolute pointer. To add it:

1. Describe it in a `.tablet` file under `/etc/libwacom`.
2. Run `libwacom-update-db --skip-systemd-hwdb-update`. The flag is there because the tool's own
   last step would call `systemd-hwdb`, which this system does not have.
3. Run `sudo udevadm hwdb --update`, which does that last step.

**GPS receivers.** Plugging one in starts `gpsd`; no init script runs it at boot. `gpsd`'s
`70-kdos-gpsd.rules` runs `gpsd.hotplug` for two kinds of device:

- Receivers whose USB ID identifies them: u-blox, Garmin, DeLorme, the Holux MediaTek, the Telit
  module.
- The kernel's `gnss` devices.

`gpsdctl` then adds the device to a running `gpsd` or starts one.

Upstream's rule also matches the generic CP2102 and ATEN serial chips, which would make `gpsd`
probe every ESP32 board and USB serial adapter, so it is not installed. Hand over a receiver
behind a generic chip with `sudo gpsdctl add /dev/ttyUSB0`. Until something is added,
`localhost:2947` refuses connections.

**Finding a permission problem.** Without the group and the rule, a serial programmer, development
board, instrument or GPS receiver looks like a broken cable rather than a permission problem.
`kdos doctor` checks the serial (`/dev/ttyUSB*`, `/dev/ttyACM*`), video capture (`/dev/video*`)
and USBTMC (`/dev/usbtmc*`) nodes that are present, lists the ones you cannot open, and names the
group that owns each.

### Bluetooth

`bluetoothd`, the Bluetooth daemon, is started by `60_bluetooth`. You control it from three
places:

- **The Bluetooth item in the tray** connects devices.
- **System Settings → Bluetooth** scans, pairs, trusts and forgets them.
- **`bluetoothctl`** is the same control from a terminal, for scripting.

The session's Bluetooth module registers the pairing agent, without which the service refuses to
pair a keyboard. Sending and receiving files is the same module's.

Which profile and codec a headset uses is PipeWire's decision, not the pairing tool's; see
[Audio](../03-architecture/session.md#audio).

### Thunderbolt, phones, smart cards and firmware updates

This subsection covers Thunderbolt docks, firmware updates for devices, phones and smart cards.
None of these runs under the supervisor:

- `boltd` and `fwupd` are started by the system bus on first use and run as root through
  `dbus-daemon-launch-helper`.
- `libmtp` and `opensc` are libraries.
- A phone's storage is mounted by a process of your own.

System Settings → Thunderbolt lists and authorises Thunderbolt devices.

**Thunderbolt.** A machine's firmware sets a Thunderbolt security level. Where that level is
`user` or `secure`, the default on most business laptops, a TB3 or TB4 dock is detected and then
never authorised, so its ports stay dead until something approves it.

- **A dock already enrolled** is approved by `boltd`. `43_boltd` starts it at boot on a machine
  with a Thunderbolt controller, and a udev rule starts it when a Thunderbolt device appears later.
- **Enrolling a new dock** (`boltctl enroll <uuid>`) asks for an administrator's password at the
  machine, remembered for a few minutes, and needs `sudo` anywhere else. See
  [Security model](../03-architecture/security-model.md#what-50-kdosrules-changes).

**Firmware updates.** `fwupd` updates the firmware of SSDs, docks and peripherals from the LVFS, the
Linux Vendor Firmware Service. Discover's Updates page lists what applies to this machine and
installs it. From a prompt, `fwupdmgr get-updates` shows the same and `fwupdmgr update` applies it.

Listing needs no network. Each KDOS release carries the LVFS metadata as it stood when the release
was cut, as fwupd's local remote `kdos-snapshot`. The online `lvfs` remote is disabled, so nothing
asks the LVFS on a schedule. Installing an update downloads its cabinet, the archive that holds
the firmware, from the LVFS, a download you started. For metadata newer than the release, turn the
online remote on and fetch from it:

```sh
sudo fwupdmgr enable-remote lvfs
sudo fwupdmgr refresh
```

System firmware is applied at the next boot. That covers the BIOS, the embedded controller, and
anything the vendor ships as a UEFI capsule, the standard package for a system firmware update.
It takes these steps:

1. fwupd places the capsule on the EFI system partition
   ([ESP](../06-reference/glossary.md#esp)), which it expects at `/boot/efi` (`EspLocation` in
   `/etc/fwupd/fwupd.conf`, matching the installer's `fstab`).
2. Then either the firmware picks it up from disk, or the machine boots once into `fwupdx64.efi`
   (from `fwupd-efi`, placed in `EFI/kdos` beside the kernel), which hands it over.

Three details follow from that:

- fwupd finds that partition by asking udisks first. When udisks names none, the `fwupd` package
  is patched to describe the FAT filesystem mounted at `EspLocation` from sysfs and the udev
  database.
- The live image mounts no EFI partition, so there only devices updated over USB are offered.
- The loader is unsigned, which is no extra restriction, since KDOS already requires Secure Boot
  to be off (see [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported)).

**Phones.** `libmtp` recognises a phone and gives its USB device to `dialout`. There are several
ways to reach its files:

- **In Dolphin.** Unlock the phone, set it to file transfer, and open it from the Device Notifier,
  which shows it in Dolphin as `mtp:/`.
- **With Android File Transfer,** from Kickoff, which copies to and from the phone with no mount.
- **As a directory.** Run `aft-mtp-mount ~/Phone` (from `android-file-transfer`). Any program can
  then read `~/Phone`, and `fusermount3 -u ~/Phone` unmounts it.
- **Over the network, with KDE Connect,** once the `kdeconnect` name is open in
  [the firewall](#opening-a-service).

libmtp's own `mtp-*` tools reach files by numeric ID only. `gphoto2` and `libgphoto2` cover still
cameras in PTP mode.

**Smart cards.** `pcscd` and `ccid` reach the reader, and `opensc-pkcs11.so` speaks PIV, CAC,
OpenPGP and national ID cards. Programs use the card in two ways:

- Its `opensc.module` registers it with p11-kit, so openconnect accepts a `pkcs11:` URI and GnuTLS
  programs see the card's certificates.
- `ssh -I /usr/lib/opensc-pkcs11.so` uses it directly.

`pkcs11-tool --list-slots` tells you whether the card is seen at all. Members of `wheel` reach
smart cards without `sudo`.

`/etc/default/pcscd` hides readers by name or adds text to every reader's name, through
pcsc-lite's `PCSCLITE_FILTER_IGNORE_READER_NAMES` and `PCSCLITE_FILTER_EXTEND_READER_NAMES`.
`sudo service restart pcscd` applies it (see
[Configuration](../06-reference/configuration.md#other-machine-files)).

## Printing

Read this section when you want to add a printer, find out why one is not found, or turn printing
off.

CUPS is the print system, started by `80_cups`. It is on by default, on the live medium and on an
installed machine. Two things turn it off: unticking CUPS on the installer's services page, or
`sudo service disable cups` followed by `sudo service stop cups`. A machine where CUPS is off turns
it back on with:

```sh
sudo service enable cups
sudo service start cups
```

**The two companion services.** `81_cups-browsed` and `82_ipp-usb` follow `cupsd`, the CUPS
daemon, since both exist to hand printers to it:

- `80_cups` starts them once `cupsd` is up and stops them before it, so `sudo service start cups`
  and `sudo service stop cups` take all three.
- While CUPS is off they skip with `CUPS is off`.
- A companion with its own marker (`sudo service disable cups-browsed`) stays off when CUPS
  starts.
- A scanner that reaches SANE, the scanner software, over IPP-over-USB goes with `ipp-usb`, so it
  also needs CUPS running.

**Adding a printer.** System Settings → Printers adds, configures and removes printers, makes one
the default and shows each queue's jobs. The print queue item in the tray shows what is printing.
`system-config-printer` does the same in another window.

The Printers page talks to CUPS as you. CUPS is built with `lpadmin` and `root` as its system
groups, so membership of `lpadmin` is the authority to manage printers. The `kdos` account has it,
and `sudo lpinfo` or `sudo lpadmin` works as well.

Which driver a printer gets depends on the printer:

- **A printer that advertises IPP Everywhere,** the driverless protocol, is set up with no driver
  at all.
- **A printer that needs a vendor driver** is offered the drivers ported with the system: HPLIP,
  Gutenprint, `brlaser`, SpliX and the Foomatic database.
- **Epson's ESC/P-R driver** for older Epson inkjets is a port too. Install it with
  `sudo kdos update install epson-inkjet-printer-escpr`.

From a terminal:

```sh
lpinfo -v                                        # the device URIs CUPS can reach
lpadmin -p <name> -v <uri> -m everywhere -E      # add and enable a driverless queue
lpstat -p -d                                     # the queues, and the default
```

**How printers are found.** `81_cups-browsed` adds printers shared on the network to CUPS as they
appear. `82_ipp-usb` serves each IPP-over-USB printer on localhost as it is plugged in, so a USB
printer is discovered the same way.

A printer found on the network is added by its `.local` name, as DNS-SD announced it. DNS-SD is
the protocol devices use to announce their services on a local network. The `45_mdns` service
answers `.local` names for every program, `ping` and `ssh` among them. libcups also asks Avahi,
the daemon that finds those announcements, itself, so the Printers page, `lpadmin` and `cupsd`
reach the printer even on a machine without NetworkManager (see
[Known gaps](../06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq)).

**Sharing a printer** with other machines needs the `ipp` name in
[the firewall](#opening-a-service), which System Settings'
[Firewall](../04-programs/kdos-settings.md#firewall) page opens.

## Media, colour and time

This section covers what the system can play and convert, how video decoding uses the graphics
card, how colour profiles are applied, and how the time zone and the clock are set.

**ffmpeg** is the program and library that converts and decodes audio and video. It is built with
the full set of codecs, the methods of encoding sound and picture:

- **Video and images:** H.264, HEVC, VP8/VP9, AV1 encode and decode, JPEG XL.
- **Audio:** MP3, Opus, Vorbis, FLAC, LC3.
- **Subtitles and colour:** subtitle burn-in, HDR tone mapping (`zscale`, `libplacebo`).
- **Sound processing:** high-quality resampling (`soxr`), time-stretch (`rubberband`).
- **Other inputs and outputs:** SVG input (`librsvg`), text recognition (the `ocr` filter, through
  `tesseract`), QR codes (`qrencode` and `qrencodesrc`).
- **The OpenCL filters:** `tonemap_opencl`, `nlmeans_opencl`, `unsharp_opencl`, `overlay_opencl`
  and the rest.
- **Hardware acceleration** through VA-API and Vulkan.

There is one encoder per format. There is no `ffplay`, because it needs SDL, and SDL depends back
on ffmpeg through PipeWire.

OpenCL is a standard for running calculations on a graphics card. The OpenCL filters run on Mesa's
rusticl, which is the `mesa-opencl`
[port](../06-reference/glossary.md#port). The installation medium does not carry it (it brings
clang): `kdos update install mesa-opencl` adds it. It offers an Intel or AMD GPU because
`/etc/profile.d/50-opencl.sh` sets `RUSTICL_ENABLE`. A machine with neither, or without
`mesa-opencl`, has no OpenCL device.

**The ffmpeg licence.** The build passes `--enable-gpl` (which x264, x265 and rubberband require)
together with `--enable-version3`, and ffmpeg's `configure` licenses that combination as GPL
version 3 or later. Everything that links it inherits that licence. `LICENSE.notice` in the ffmpeg
port (`ports/core/media-frameworks/ffmpeg/`) is the notice a redistributor should read.

**Hardware video decoding** hands the work of decoding video to the graphics card. It goes through
VA-API, the Linux interface for that, and the driver depends on the GPU:

| GPU | Driver |
|---|---|
| AMD (r600, radeonsi), NVIDIA through nouveau, virgl | Mesa's `gallium-va` |
| Intel, Broadwell and newer | `intel-media-driver` (`iHD`), over `intel-gmmlib` |
| Intel Sandy Bridge, Ivy Bridge, Haswell | `libva-intel-driver` (`i965`) |

libva tries `iHD` first and falls back to `i965`, so each machine loads the one that serves it.
With no driver, ffmpeg and mpv silently fall back to software decoding. `vainfo`, from
`libva-utils`, lists the profiles the loaded driver offers on this machine.

**Intel Quick Sync** is a second route to the same Intel hardware, from Tiger Lake on. It goes
through oneVPL, Intel's video library: `sudo kdos update install vpl-gpu-rt` and then
`sudo kdos update install intel-media-driver` add the runtime and the driver it runs on. GStreamer's `qsv` elements (`qsvh264enc`,
`qsvh265enc`, `qsvav1enc`, `qsvh264dec` and the rest) use it, and `gst-inspect-1.0 qsv` lists the
ones this machine's GPU answers. ffmpeg, OBS Studio, HandBrake and VLC are built without it (see
[Known gaps](../06-reference/known-gaps.md#intel-quick-sync-reaches-gstreamer-alone)).

**A virtual camera.** The kernel package carries the `v4l2loopback` module. It makes a video
device that one program writes into and every other program opens as a webcam.

- **From OBS Studio.** **Start Virtual Camera** loads the module, asking for an administrator's
  password. A program that reads a camera then lists *OBS Virtual Camera* among its devices.
- **By hand.** `sudo modprobe v4l2loopback exclusive_caps=1 card_label="Virtual Camera"` makes
  one device. `v4l2loopback-ctl`, from `sudo kdos update install v4l2loopback-utils`, adds more
  with `v4l2loopback-ctl add -n "<name>" -x 1`, lists them with `list` and removes one with
  `delete`. A member of the `video` group needs no root for it.
- **`exclusive_caps=1`** (`-x 1`) shows the device as a camera only while something is writing
  into it, which is what browsers need to list it.

Nothing loads the module at boot. A file in `/etc/modules-load.d` naming it does, with its options
in a file in `/etc/modprobe.d` (see [Modules and sysctl](../../kfs/16-wiki/modules-and-sysctl.md)).

**mpv** is the native player:

- **Rendering.** Its `--vo=gpu-next` renderer uses Vulkan where a device answers and OpenGL through
  EGL otherwise.
- **Subtitles.** An external subtitle in a legacy encoding (CP1251, GBK, Shift-JIS) is detected by
  `uchardet` and converted. `libass` breaks long subtitle lines where Unicode allows (through
  `libunibreak`), not only at spaces.
- **Media keys.** The `mpv-mpris` plugin, loaded from `/etc/mpv/scripts` for every user, puts mpv
  on the session bus, so the media keys and Plasma's media controller control it.

`mpd`, installed with `sudo kdos update install mpd`, reaches the same controller through
`kdos-mpctl mpris`, which the session starts.

**Optical discs.** What plays and what rips a disc:

- `mpv` opens `dvd://`, `bd://` and `cdda://`, and plays a DVD's titles and chapters without its
  menus.
- `mpd` and `cmus` play audio CDs once installed (`sudo kdos update install mpd`,
  `sudo kdos update install cmus`).
- `cd-paranoia` rips an audio CD with verified reads.
- `ffmpeg -f dvdvideo -i /dev/sr0` rips a DVD title with its chapters.
- GStreamer has `cdparanoiasrc`, `cdiocddasrc`, `dvdreadsrc` and `rsndvdbin`, and `rsndvdbin` plays
  DVD menus.

A CSS-encrypted DVD opens through `libdvdcss`, which `libdvdread` links. AACS-encrypted Blu-rays do
not open, and Blu-ray Java menus do not run (see
[Known gaps](../06-reference/known-gaps.md#encrypted-blu-ray-discs-do-not-play)).

**Other media abilities:**

- `cmus` plays `.m4a` (AAC and ALAC) through its ffmpeg input, alongside its own decoders for MP3,
  FLAC, Vorbis, Opus and the rest.
- GStreamer's `webrtcbin` is built, with ICE from `libnice` and SRTP from `libsrtp`, for
  peer-to-peer media pipelines.
- `mutool barcode` reads and draws QR codes and barcodes in a page or image, through `zxing-cpp`.
- Every pango text layout on the host, GTK's and GStreamer's `textoverlay` among them, breaks Thai
  text at word boundaries found by `libthai`, since Thai puts no spaces between words.

**Colour.** An ICC profile is a file that describes how a screen, printer or camera reproduces
colour. `lcms2` is the colour management engine, and the only thing on the host that can apply an
ICC profile.

**Time zones.** The zone data is a compiled zoneinfo tree, the set of files that say what the
local time is in each zone. [musl](../06-reference/glossary.md#musl), KDOS's C library, reads it
directly. Two details of the tree matter:

- **It is built in the "fat" format rather than "slim".** Applications in containers read the same
  tree, and a format they misread would make the host and its containers disagree about local
  time.
- **It carries `tzdata.zi`,** the text form of the same release, which C++ `std::chrono` time zones
  read. Without it libstdc++ falls back to the older copy compiled into it.

**Setting the zone and the clock.** The zone, the date and network time are set on System
Settings → Date & Time, or with `kdos timezone <Area/City>`. The two differ in who is asked for a
password:

- **The Date & Time page** asks for an administrator's password on every Apply, even one that
  changes only the zone, because KDE's page authorises setting the clock before it saves anything.
- **`kdos timezone`** changes the zone with no password for the person at the machine, and is how
  an account outside `wheel` changes it.

Both go through `kdos-settingsd`, which serves the clock interface KDE calls
(`org.freedesktop.timedate1`) and rewrites two files together:

- `/etc/localtime`, the link programs follow into the zoneinfo tree.
- `/etc/profile.d/20-timezone.sh`, which sets `TZ=:/etc/localtime` for every login shell.

Programs already running follow the new zone. KDOS's C library re-reads the link when a program
calls `tzset()`, which Qt does before every local time, so the panel clock moves at its next
update. A program that never calls it, such as a long-running C daemon, keeps the old zone until
it restarts. The same change writes the wireless regulatory country (see [Firmware](#firmware)).

On a machine where nothing has chosen a zone, `rcS` links `/etc/localtime` to UTC at boot.

The clock itself is kept by `chrony` (`35_chrony`). Turning network time off on the Date & Time
page disables that service.

`kdos timezone`, `kdos hostname`, `kdos locale` and `kdos keymap` read and set the same settings
from a prompt.

## Keeping it current

Read this section when you want to update the system, go back to the version before an update, or
install more software.

A KDOS release is the whole system, built and tested as one. It has three parts:

- the ports tree, which pins every package's version (a
  [port](../06-reference/glossary.md#port) is one piece of software as this repository describes
  it);
- the packages built from that tree;
- the root filesystem those packages make.

An update brings the next release onto the machine in one piece. A
[root slot](../06-reference/glossary.md#root-slot) is one of the two root filesystems, A and B, on
an installed disk. The update is written into the slot that is not running, and the machine
starts it at the next restart. A machine installed with one slot has no second slot to write
into: an update there goes over the running system, with no rollback (see
[Disk room, and a machine with one slot](installation.md#disk-room-and-a-machine-with-one-slot)).

A version that fails to start, or whose desktop never comes up, is rolled back by itself. The
previous version stays one restart away (see [A/B root slots](installation.md#ab-root-slots)).

One case is not rolled back. SDDM is the login screen. On a machine where it does not log you in
automatically, the login screen staying up for a minute keeps the new version. A desktop that
breaks only after a login is therefore kept. There are two ways to start the previous version
yourself:

- System Settings → System Versions → **Start This Version Next Time** on the other slot.
- `sudo kdos-bootctl try <slot>` on the recovery console (`Ctrl+Alt+F2`), where the desktop cannot
  open System Settings.

Going back is not a full undo. Your home folder is shared by both versions and stays as the newer
one left it, so a program may refuse a profile its newer release changed. Accounts, passwords and
system settings are each version's own, as they were when you left it. The next update is written
over the version you left, and one written from a release image erases what that slot alone holds
under `/var`, `/opt`, `/srv` and `/usr/local`. [What going back keeps](installation.md#going-back-to-the-other-slot) has each case.

**From the desktop.** Discover is where you find and install an update:

1. **Refresh** on Discover's Updates page fetches the newest signed release information, at most
   once an hour. The update tray in the panel says when an update is ready, and how many known
   vulnerabilities in the installed packages it closes. Nothing reaches the network on its own:
   the nightly job only compares what is already on the machine (see
   [Periodic jobs](#periodic-jobs)).
2. **Update** downloads the next release and writes it into the other slot, showing progress. The
   running system is not touched, so you keep working.
3. **Restart** starts the new version, on trial. It is confirmed once the boot scripts have
   finished and a Plasma session has run for a minute. A version that never gets that far is
   rolled back at the next start, and a notification says so.

**An update that stopped part way.** An update can stop while it is writing the other slot: you
cancel it, the disk fills up, or the power goes. That leaves the slot *unfilled*. A half-written
system is never started:

- The boot menu has no entry for it.
- `kdos-bootctl status` reports `unfilled b: an update stopped while writing this slot. The next
  update writes it again; to write it at once, run kdos update apply --mount as root`.
- Starting it next time is refused, from System Versions and from `sudo kdos-bootctl try b`.

The next update writes the slot again. To repair it now, with no newer release to wait for, run
`sudo kdos update apply --mount`. The slot is filled with the version you run, and it gets its
menu entry and its **Start This Version Next Time** button back. Nothing is put on trial.

**The System Versions page.** System Settings → System Versions lists both slots, with the
version, build date, tree and kernel each holds. It does three things:

- Its one button, **Start This Version Next Time**, boots the other slot once. That is the
  previous version after an update, or the new one again after a rollback.
- It sets where updates come from: the KDOS releases, a folder or removable medium, or another
  address.
- Under **Installing software**, it sets whether a terminal install downloads a program prebuilt
  or builds it on this computer, and whether a build also builds what the program needs (see
  [Installing host software](#installing-host-software)).

**From a prompt**, `kdos update` does the same steps. The comment after each command says what it
does:

```sh
kdos cve                   # which installed versions have known vulnerabilities, offline
kdos update check          # what is behind, what is offered, and the last problem
sudo kdos update fetch     # the newest signed ports tree, then the release index and what it names
sudo kdos update apply --mount   # write the next release into the other slot and arm it
kdos update notes          # the release notes of the version running
sudo kdos update install <port>   # one more port, or a group; see Installing host software
```

The table gives each subcommand in full:

| Command | Does |
|---|---|
| `kdos update fetch` | Downloads the latest release's ports tree, checks its signature against `/etc/kdos/keys/tree` and installs it as `/ports`. Beside the tree it downloads `kdos-update.idx`, the release's signed index of where every update file is. Through that index alone it downloads the signed binary-package index into `/var/lib/kdos/binhost` and the signed slot-image manifest into `/var/lib/kdos/image/offer`. Each is checked against `/etc/kdos/keys` and against the size and hash the index gives before it is kept. A tree older than the installed one is refused. `--from URL` or `--from DIR` (a stick holding the release's files) reads it from elsewhere |
| `kdos update check` | Lists installed packages whose version and release are older than the ports tree's, which of them the signed binary index covers, whether a newer signed slot image exists, what is offered, and the last problem: no tree, no network, or a fetch, a signature or an apply that failed. A signature that does not verify names `/etc/kdos/keys` and the release's public keys to put there. It asks no server: it reads what the last `fetch` left. On a machine that has never fetched it says `no fetch is recorded yet`, so run `sudo kdos update fetch` (or `sudo kdos update check --fetch`) first to learn whether a newer release is published. `--json` prints JSON and `--out PATH` writes it to a file, for Discover and the update tray. `--fetch` runs `fetch` first |
| `kdos update apply` | Writes the next release into the inactive slot and arms it, by one of three lanes (below). `--mount` mounts the inactive slot at `/run/kdos/slot-<x>` for the run. Without it, a slot nobody has mounted (as on a fresh install) is refused with `slot b … is not mounted, so there is nowhere to install the candidate`. `--acquire` and `--arm` run its two halves separately, as Discover does. `--dry-run` says what would happen. With `--mount` the dry run names the slot it would mount and stops there. When that slot is unfilled, it says an update stopped while writing it and that `--mount` finishes it (the refusal without `--mount` says the same). `--in-place` updates the running root of a machine with one slot, and gives up the rollback |
| `kdos update install <port\|group>` | Installs one port, or every member of a group, and every package it lacks, into the running system. The packages come prebuilt from the release's signed binaries, or are built here with `--source`. Discover's host-software installs run it |
| `kdos update remove <port>` | Removes a port somebody installed that nothing installed needs. The packages it brought that nothing else needs go with it, and so do their cached packages. `--dry-run` lists what it would take. `kdos update removable` lists the ports it accepts. See [Removing a port](applications.md#removing-a-port) |
| `kdos update groups` | Lists every native group, whether it is installed, the members missing, and its download size from the cached index |
| `kdos update notes` | Prints the release notes of the version this boot runs; `--json` for a program |
| `kdos update theme` | Re-runs the theme generators for your home directory after an artwork upgrade |

`fetch`, `apply`, `install` and `remove` run as root, which is why the examples above put `sudo`
in front of them. Every download is HTTPS, or a file on a local medium. A redirect to plain HTTP
is refused.

**The three lanes.** A lane is one way for `kdos update apply` to bring the next release in. It
takes the first lane that applies, and `--image`, `--binhost` or `--source` names one.

A machine with one slot never takes the slot image, because the image has nowhere to go. There,
`check` offers none, and `apply` says `a slot image is on offer, but this machine has one slot;
installing from the binhost` and installs the binary packages into the running system. The
[binhost](../06-reference/glossary.md#binhost), short for binary host, is a directory of prebuilt
packages with a signed index.

| Lane | What arrives | Network |
|---|---|---|
| The slot image | The release's base as it was built and tested: a signed manifest of every file with its hash, and the bundles that carry the files. Files the slot or the running system already hold are copied and checked. Next comes the delta from the version this machine runs, which holds only what changed, often as a patch against the same file. The full image supplies whatever is still missing. Every file is checked against the signed manifest before it is kept, so a damaged or altered bundle is refused and the full image used instead. Then everything installed on purpose (the world set) and what it needs goes into the slot, prebuilt from the same release's binhost or, for a package that was built here, built in the slot. Before anything is written, a prebuilt package the binhost does not hold refuses this lane and names how many | The delta, usually far smaller than the release, and the packages of the world set |
| The binary packages | When no newer image is published, or the machine has one slot: each package behind its recipe, installed into the slot by the way it came. That is prebuilt from the release's signed binary index, or fetched and built in the slot when it was built here. Used only when the index covers every package behind it that came prebuilt; `kdos update check --json` counts the builds as `builds` | The packages that changed, as deltas where the previous package is still cached, and the sources of those built here |
| `--source` | Every source the newer recipes name, then every package that is behind, compiled here | Every changed source; a large set takes hours to build |

**What an update keeps.** Arming a slot makes it ready to start at the next restart. Whatever the
lane, arming carries this machine's own state into the slot:

- **A configuration file you edited** keeps your copy. So does one the installer or a program
  wrote for this machine, such as the host name. The release's new default is put beside it as
  `<file>.kdos-new`. Inside a directory whose name ends in `.d`, where every other file is read as
  configuration, the new default is the hidden `.<file>.kdos-new`. `kdos update notes` lists every
  such file after the release notes.
- **A configuration file you did not edit** takes the new default. That includes the files KDOS
  itself puts in `/etc`, such as `/etc/os-release` and the service scripts. On a slot armed by
  KDOS 0.2 those are corrected when the new slot first starts, before anything reads them.
- **The account databases** are merged by name. An account the new release adds comes in. An
  account this machine removed stays removed, the live account `kdos` that the installer renamed
  or dropped among them.
- **These follow as they are:** the machine's network connections, Bluetooth pairings, crontabs,
  the login screen's state, the packages you added with `kdos update install`, and the paths named
  by `carry =` lines in `/etc/kdos/update.conf`. The added packages are recorded as the world set,
  `/var/lib/kdos/world`, and the way each package came is recorded in `/var/lib/kdos/origin`.
- **These stay behind:** the rest of `/var`, such as the disks of virtual machines on libvirt's
  system connection under `/var/lib/libvirt/images`, Samba's passwords and the folders shared from
  Dolphin, the containers Podman runs as root, and every server's store under `/var/lib`, such as
  PostgreSQL's; and everything under `/opt`, `/srv` and `/usr/local`. The new version starts
  without them and the old slot keeps them (see
  [Known gaps](../06-reference/known-gaps.md#data-under-varlib-stays-in-the-slot-it-was-written-in)),
  until the next update written from a release image into that slot erases them. A `carry =` line
  brings a path along.
- **A deleted file comes back.** The carry copies files and not deletions. Services are the
  exception: one you switched on, such as the SSH server, which ships switched off, stays on.

The new slot's own `fstab` keeps its own root. The pack store and every home are on the shared
volume and are not in either slot. The record of which data packs are grafted is on the shared
volume too: the slot that boots grafts every one it names into its own `/usr/share`.

`tree =`, `binhost =` and `image =` in `/etc/kdos/update.conf` set where each comes from instead of
the latest release. `binhost =` and `image =` name a place holding a `kdos-update.idx`, such as a
copy of a build's `build/binhost` on a stick.

**Vulnerabilities.** `kdos cve` compares your installed versions against a copy of Alpine's
security database shipped in `/usr/share/kdos/secdb.txt`. It uses no network.

- It exits 1 when any package is behind a recorded fix and 0 otherwise.
- A package that database does not carry is counted as *unknown*, not clean, and the summary says
  how many there are.
- A library a program compiles into itself, such as the AWS-LC inside six Rust programs, is listed
  under *bundled copies* with its version, and checked like a package.
- Every run prints the database's date, and warns when it is more than 180 days old.

On an installed system, a notification after login says how many known vulnerabilities the
installed packages have. The live medium shows none, since an update installed there lasts only
until the restart; `kdos cve` still answers there.

**The ports tree.** What counts as "newer" is the ports tree, so every image carries one at
`/ports`. It holds:

- each port's `kpkgbuild`, `build.sh` and patches;
- `ports/shelves` and `ports/sources.idx`;
- KDOS's own programs under `/ports/src`;
- the two books they render under `/ports/docs`.

It holds no source archive.

`PORT_REPO` in `/etc/kpkg.conf` names where `kpkg`, the package manager, looks. It is a
space-separated list of recipe directories, by default the five of that tree, `/ports/core
/ports/src/system /ports/src/art /ports/src/desktop /ports/src/daemons`. A repository is searched
for a port at `<name>/` and one shelf down, never deeper. For a complete checkout of the KDOS
repository at `DIR`, the line is:

```sh
PORT_REPO="DIR/ports/core DIR/src/system DIR/src/art DIR/src/desktop DIR/src/daemons"
```

A stick built with `KDOS_ISO_SOURCES=1` also carries the whole tree, fetched sources included,
under `/mnt/iso/sources` (see [kdos rebuild](#kdos-rebuild)). Without a ports tree `kdos update
check` says so and exits 2. The [ports catalogue](../06-reference/ports-catalogue.md) lists every
port by shelf, and [How KDOS is built](../05-developer/how-kdos-is-built.md) follows a port from
recipe to installed package.

**After an update,** `kdos restarts` lists the running programs still using code the update
replaced. A notification after login offers to log out when the desktop itself was updated.

**Applications** from the catalogue are updated in one of three ways:

- `kdos app update <id>` updates one.
- `kdos app update --all` updates every one.
- Discover lists them with its updates.

An application is a stack of images this machine built. The update builds again the images the
catalogue now describes differently and makes the box again over them, keeping its settings and
files. The build reads the Debian snapshot the catalogue names, so its packages move to a newer
snapshot when a KDOS update ships a catalogue naming a later date. See
[Applications](applications.md#updating).

### Installing host software

Read this when the program you want is a native port that the system does not carry yet.

The live ISO and an installed machine carry the base. Every other native port is installed from
Discover, or from a prompt with `kdos update install`. An install takes one of two routes: the
port is downloaded prebuilt, or it is built on this machine. The comments say what each command
does:

```sh
sudo kdos update fetch                        # the release's signed package index, among the rest
kdos search krita                             # which port, group or boxed application that is
sudo kdos update install krita                # prebuilt from the release's binhost
sudo kdos update install --source bat         # built here; what it lacks downloaded prebuilt
sudo kdos update install --source --build-deps=source bat   # built here, what it lacks built too
sudo kdos update install office               # a group: each member as the port it is
sudo kdos update install --pending            # the groups the installer recorded while offline
kdos update install --dry-run kdenlive        # what would be downloaded or built, changing nothing
sudo kdos update install --root /mnt/other gimp   # into a root that is not running, prebuilt only
sudo kdos update install --dev zlib           # zlib again whole: its headers, libz.a and manuals
sudo kdos update install --dev --deps qt6-qtbase   # Qt and what a build against it needs: libglvnd, mesa, …
```

**Choosing the route.** `/etc/kdos/update.conf` names the route a terminal install takes when no
flag does. The image ships no such file. System Settings → System Versions writes it, or you
create it yourself with one `key = value` line per setting.

| Key | Values | Decides |
|---|---|---|
| `install =` | `prebuilt` (the default), `source` | Whether the port asked for is downloaded or built here |
| `build-deps =` | `prebuilt` (the default), `source` | For a build, whether each dependency the machine lacks is downloaded or built too |

Any other value makes `kdos update install` exit 2. System Settings → System Versions →
**Installing software** writes both lines through `kdos-sysupdated`, behind an administrator's
password. Discover offers *Prebuilt* and *Built from source* for every port the binhost holds,
opens the one `install =` names, and asks for the password every time it builds.

**What each route does:**

- **A prebuilt install** checks every package against the signed index before it installs any.
  When the index does not cover one, it refuses as a whole and names
  `kdos update install --source <port>`.
- **A build** fetches every source first, then compiles under `/etc/kdos/chroot.env`, the build
  environment the binhost's packages were made in.
- **Either way,** an install never rebuilds a package already installed. It refuses when an
  installed dependency is older than its recipe, so update the system first.

Each package records its route in `/var/lib/kdos/origin`, and an update keeps it: a package built
here is built here again.

**Disk space for a build.** A build needs room in `/var/cache/kpkg/work`, on the root. Before the
first build, an install, or an update that builds, estimates that room from the source archives:
about six times those of the largest build, plus the other archives once, plus 512 MiB.

- When the root has less free, the install refuses, and the dry run does too, with
  `building <ports> needs about <size> in /var/cache/kpkg/work and the root has <size> free`. For
  an update into the other slot the message says `the slot`.
- `--dry-run` prints the estimate as `build-space <bytes>`.
- The estimate is checked twice: once before anything is fetched, and again once every source is
  fetched. In the first check, an archive not on the machine yet is counted at the size the server
  it would be downloaded from gives.
- An archive no server gives a size for counts nothing in the first check. The dry run names it:
  `the size of <n> source archive(s) (<files>) is not known until they are downloaded; the space
  is checked again after the download`.

A build that fails anyway removes its work directory, so the space comes back, and says why:

| Message | Means |
|---|---|
| `<port> did not install: the root filled up while building it (<size> left), and its work directory was removed` | The root ran out of space during the build |
| `<port> did not install: the root filled up while building <dep>, which it needs (<size> left), and the work directory of <dep> was removed` | The same, during the build of a dependency |
| `<port> did not install: its build failed; the log is above` | The build failed for any other reason |
| `<port> did not install: the build of <dep>, which it needs, failed; the log is above` | A dependency's build failed |
| `<port> did not install: the root is full (<size> left); the log is above` | The build succeeded and the install after it failed on a full root |
| `<port> did not install; the log is above` | The build succeeded and the install after it failed for another reason |

A build Discover started ends each of those with `the build's log is in
/var/log/kdos-build/<port>.log` instead of `the log is above`. That file is where Discover's
builder keeps the run's output.

Packages the run installed before the failure stay installed. A build stopped with Ctrl-C keeps
its directory, as a plain `kpkg install` keeps a failed one to read. Delete
`/var/cache/kpkg/work/<port>` yourself afterwards, or build the port again, which empties it
first.

**Development files.** The image installs each package without its development and documentation
files: headers, static libraries, man sections 2 and 3, and `/usr/share/doc`. You need them when
you compile your own software against a library.

- `kpkg facets --list <port>` says what a package left out.
- `kdos update install --dev` brings those files back.
- `--dev --deps` also brings back those of everything a build against the port compiles against.
  For example, a CMake project with `find_package(Qt6 COMPONENTS Widgets)` configures after
  `--dev --deps qt6-qtbase`, where `--dev qt6-qtbase` alone leaves Qt's CMake files looking for
  the OpenGL headers of `libglvnd` and `mesa`.

What comes back is the recipe's whole closure, everything it depends on directly or through
another package, so it can be large. For Qt, `llvm`'s and `clang`'s development files are among
it. `kdos update install --dry-run --dev --deps qt6-qtbase` prints each `dev` line and the total
download first.

**The compiler.** `kdos update install build-tools` installs the compiler and build tools. It
brings the fortify-headers that every build's `_FORTIFY_SOURCE` hardening needs on
[musl](../06-reference/glossary.md#musl), KDOS's C library. It also restores the development files
of `gcc`, `musl` and `linux`, so `cc` builds a C program against the C library's and the kernel's
headers.

A build here first installs the members of the `build-tools` group it lacks, and brings back the
development files of everything it compiles against.

Groups, the routes and every output line are in
[The kdos command](../04-programs/kdos-command.md#install-routes-and-groups), and the groups by name
in [Applications](applications.md#native-groups).

### Licences and source code

Read this when you want to know the licence a package is under, or where its source came from.

- **A package's licence.** `kpkg info <port>` prints it as an SPDX expression, a standard short
  way of writing licence names, on its `License:` line.
- **The licence texts.** `/usr/share/licenses/<port>/` holds the texts the package was distributed
  with.
- **KDOS's own MIT text** is `/usr/share/licenses/kdos/LICENSE`, and it covers every package KDOS
  wrote under MIT. Each such package carries a `LICENSE` link to it in its own directory, whether
  the image holds it or `kdos update` installed it later. The text itself belongs to no package,
  so `kpkg check --all` lists it as unowned.
- **Sources with no text.** A few sources carry no text at all and have no directory:
  public-domain or CC0 code and data such as `sqlite`, `debian-dep11` and `fwupd-snapshot`, and
  data such as `iana-etc`.
- **Where the source came from.** `/usr/share/kdos/SOURCES` names the commit of the KDOS
  repository the system was built from, and the archive releases that hold every upstream source
  an installed package was built from. `/ports` is that commit's recipes.

Every licence, with the ports under it, is listed in
[Licences](../../kfs/17-appendices/licences.md).

## Diagnosing

Read this section when something is wrong and you want to find out what. These commands report on
the machine:

```sh
kdos doctor        # checks kernel, hardware, session, container and desktop set-up
kdos doctor --json # the same, as JSON
kdos status        # what this machine is and what it is running
kdos restarts      # which running processes still use code an upgrade replaced
kdos why <thing>   # what provides something, and why it is that way
kdos cve           # known vulnerabilities (kdos doctor --cve runs the same report)
```

Run `kdos doctor` first when something is wrong. System Settings' Health page, also in Info
Center, shows the same report and runs it again on **Check Again**. Under it the page lists every
device and whether it works, which is [`kdos hardware`](../04-programs/kdos-command.md#kdos-hardware)
in a terminal.

Each line of the report is `ok`, `warn`, or `skip` with a reason. The `skip` exists because much
of what it checks cannot be answered in a virtual machine, and reporting those as `ok` would claim
something never tested.

It exits 0 when nothing warned and non-zero otherwise, in both the text and the JSON form, so a
script can act on the status alone. `--cve` runs the vulnerability report instead (see
[Keeping it current](#keeping-it-current)).

The checks are grouped into sections:

| Section | Checks |
|---|---|
| Kernel | Landlock, the kernel's unprivileged file and network sandbox that [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox) uses, is present and enabled; the initramfs carries this CPU's microcode, and the running revision |
| Hardware | The wireless regulatory database is signed and loaded, and the domain is not the world domain `00`; Intel audio firmware (`sof-firmware`); GPU firmware; device nodes you cannot open, naming the group that owns each (see [the udev rules](#the-device-groups-and-the-udev-rules)); the boot medium |
| Boxes | The application packs; the parts every box is made from (`kdos-boxsock`, which carries a box's Wayland connection, a box's own init, and `xdg-dbus-proxy`, which filters its session bus); and what each running box can reach |
| Boot | `rcS` ran to its last line; on a machine with A/B slots, this boot was confirmed; the login screen has not exited three times in a minute and fallen back to a console login |
| Session | `WAYLAND_DISPLAY` names a socket that exists; `XDG_RUNTIME_DIR` is set; the session bus answers; elogind knows the session; KWin, the Plasma shell, the KDE portal, the polkit agent and the password store are running (in a Plasma session only) |
| Services | The root daemons the desktop leans on: `kdos-powerd`, `kdos-energyd` (a `skip` where there is no RAPL energy counter, as in most virtual machines), `kdos-oomd`, `kdos-settingsd`, `kdos-sysupdated`, udisks2 and the others, each running; and the last update check found no problem |
| Containers | The mount namespace root is `/`; `/etc/subuid` and `/etc/subgid` carry your range; `podman info` opens your container store |
| Desktop | The accent is applied; Xwayland is installed for X11 applications; the lock screen's PAM stack and `unix_chkpwd` are in place, so the lock screen can check a password; the setuid bits on `newuidmap` and `newgidmap`, and on `dbus-daemon-launch-helper` with group `messagebus`; `fcitx5` is running when it is installed; `~/.local/bin` is on `PATH` |
| Security | Run as root only: whether the `kdos` account still has the shipped password `kdos` |

Two of those checks need a word more:

- **`unix_chkpwd`.** PAM is the set of modules that checks a password at a login or an unlock, and
  `unix_chkpwd` is the helper program it runs to check yours. Without it, the lock screen cannot
  check a password and locks you out of your own session, recoverable only from `tty2`. The check
  prints the fix.
- **The shipped password.** This check needs to read `/etc/shadow`, the file that holds the
  password hashes. An ordinary user's run therefore has no Security section at all, rather than a
  check that pretends to have looked. Run `sudo kdos doctor` to get it. Expect the session and
  container checks of that run to warn or skip, since root has no desktop session.

`service list` and `service status <name>` show each service's state.

After an upgrade, `kdos restarts` lists the running processes that still use code the upgrade
replaced or removed. Each keeps the old version until it restarts. See
[kdos restarts](../04-programs/kdos-command.md#kdos-restarts).

### Logs

A log is a file where a program writes down what it did and what went wrong. Read this when you
want to see what happened at a particular time.

`syslogd` (from sysklogd) writes the system log. It reads the kernel's messages itself, so there is
no separate `klogd`. `/etc/syslog.conf` routes them:

| File | Holds |
|---|---|
| `/var/log/messages` | Everything except authentication, the kernel's messages included; readable by root and `wheel` |
| `/var/log/auth.log` | Logins, `sudo`, polkit and other authentication; readable by root and `wheel` |
| `/var/log/kern.log` | Kernel messages; readable by root and `wheel` |
| `/var/log/cron` | The `cron` facility: cronie's record of each user's crontab jobs, and their output |

Emergency messages are also written to every logged-in terminal.

**Rotation.** To rotate a log is to start a new file and keep the old one under another name, so
the log cannot grow without limit. `syslogd` rotates each file itself at 1 MB and keeps six old
copies: `messages.0`, then `messages.1.gz` to `messages.5.gz`, compressed. No `logrotate` job
exists as a result. The limit matters on the live medium, where `/var/log` is in RAM and an
unbounded log would take memory rather than disk.

**Who can read them.** `/var/log/auth.log`, `/var/log/kern.log` and `/var/log/messages` are
`root:wheel`, mode `0640`. That means root and the members of the `wheel` group can read them and
nobody else can.

- An administrator reads them, in KSystemLog or with `less`. Any other account cannot. `sudo`
  reads them for anyone who may use it.
- `22_syslog` creates each file and sets that owner and mode before `syslogd` starts.
- `/usr/libexec/sysklogd/rotated`, which `syslogd` runs after each rotation, sets them on the new
  file, so the `.0` copies and the compressed ones are the same.
- `syslogd` would otherwise make them `0644`, and every account could read the kernel's lines that
  `dmesg` refuses it.

**How lines are written.** Two options to `syslogd` shape what you see in the files:

- **`-8`** writes a message in UTF-8 as it was sent, so the files stay text that a plain `grep`
  reads. Only ASCII control characters are rewritten, as `^x`.
- **`-T`** makes every line carry the time it was logged, in the machine's own time zone. musl's
  `syslog()` stamps a message in UTC, which would otherwise put a program's lines an offset away
  from the kernel's.

**Other places to look.** Eight more places hold what the system log does not, or what it missed
while `syslogd` was not running:

| Where | Holds |
|---|---|
| `dmesg` | The kernel's ring buffer, including messages from before `syslogd` started |
| `/run/kdos-init.<name>.log` | The output of each service script at boot (see [Services](#services)) |
| `/run/kdos-svc.<name>.log` | A supervised daemon's own output and its supervisor's lines, the last 64 KB, with one older file beside it as `.old` |
| `/run/kdos-fsck.log` | The boot-time filesystem check (see [Storage](#storage)) |
| `/var/log/sddm.log` | The login screen |
| `~/.local/share/sddm/wayland-session.log` | Your desktop session's start, and what Plasma and KWin wrote before anything else did |
| `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log` | One of your own services, such as `pipewire` or `timers` |
| `/var/log/kinstall.log` | The installer, on the machine it ran on |

A supervised daemon's output goes to the system log under the service's name and to
`/run/kdos-svc.<name>.log`, not to the script's boot log. Its supervisor's restarts and final
exits (`[KDOS] (name) Exited with code …`) go to the same two places. The file is what is left of
the lines written before `syslogd` started or while it restarted.

## Copying and rebuilding the medium

The [medium](../06-reference/glossary.md#medium) is the USB stick or disc image KDOS boots from.
Read this section when you want a second stick like the one you have, or want to build KDOS on a
machine that is running it. There is one command for each:

```sh
sudo kdos clone /dev/sdb          # write this medium to another stick
sudo kdos rebuild /mnt/disk/work  # run the build from a source tree on this machine
```

### kdos clone

`kdos clone` copies the medium this system booted from onto another device, byte for byte, then
reads it back to verify. The boot arrangement is whatever the medium already carries, so the copy
boots exactly what the original boots. With no device named, it lists the devices it would accept.
It opens the target device for writing, and where the system refuses that for your account the
error ends `— try sudo`, which is why the example above starts with `sudo`.

| Option | Does |
|---|---|
| `--source <path>` | Clone an image file or another device instead of the boot medium. Required on an installed system, which has no boot medium to copy |
| `--extent` | Print the image's exact length and stop |
| `-y`, `--yes` | Do not ask before overwriting. Required when not run from a terminal |
| `--no-probe` | Skip the counterfeit-capacity test (`f3probe`) |
| `--no-verify` | Skip the read-back, and say what that costs |

**What it copies.** The length copied comes from the image's own description, not from the device,
so a 3 GB image on a 64 GB stick copies 3 GB.

**The safety checks.** Writing to the wrong device destroys what is on it, so `kdos clone` checks
before it writes anything:

- To confirm, you type the device's *name*, not `y`.
- It refuses the medium the system booted from, any disk with a filesystem mounted, anything named
  in `/etc/fstab`, and any device smaller than the image.

**The counterfeit test.** Before writing, `f3probe` tests whether the stick really has the
capacity it reports. A counterfeit stick silently wraps around and loses data. The test writes and
reads the whole stick and takes minutes. Its lines are shown as they come, with the elapsed time
between them.

**The read-back.** The verify drops the page cache, the kernel's in-memory copy of recently used
file data, before reading back. Otherwise the kernel would return the bytes it just wrote from
memory, not what the flash stored, and a counterfeit stick would pass.

### kdos rebuild

`kdos rebuild <work-directory>` runs the KDOS build on a booted system, with no network. It runs
as root, because the build enters a [chroot](../06-reference/glossary.md#chroot): its processes
have their root directory changed, so that they see one directory tree as `/`.

**Where it finds the source tree.** It looks in these places, in order:

1. Wherever `KDOS_SOURCES` points. Pass the variable through `sudo` as
   `sudo env KDOS_SOURCES=<dir> kdos rebuild …`, since `sudo` clears the environment.
2. `/mnt/iso/sources`.
3. `/kdos`.
4. The current directory.

It accepts a tree that has `script/kdosbuild.sh`, `ports/core`, `fs/etc` and
`src/devtools/kdosbuild`.

**A stick that carries the sources.** A stick built with `make build KDOS_ISO_SOURCES=1` carries a
copy under `/mnt/iso/sources`: the ports tree with every fetched source beside its recipe, `src/`,
`script/`, the `fs/` overlay of system files, the `Makefile` and the `Dockerfile`.

`kdos rebuild` copies the tree to the work directory and runs the build there. `KDOS_WORKSPACE`
names the copy, so that the host phases read `fs/` from it rather than from `/workspace`.

No rebuild from a medium has been run through every phase; see
[Known gaps](../06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end),
[Why KDOS](../01-philosophy/why-kdos.md#kdos-can-build-kdos) and
[The kdos command](../04-programs/kdos-command.md#kdos-rebuild).

| Option | Does |
|---|---|
| `--dry-run` | Run the checks and stop. It creates, copies and builds nothing: a work directory that does not exist yet is checked through the directory it would be made in |
| `--iso-only` | Rebuild only the image phase, `70_image`, which produces the ISO |

**The checks before it starts** are what make it safe to start:

- The work directory needs about 25 GB.
- The work directory is refused if it is on a temporary or overlay filesystem. A live stick's root
  is RAM, so a rebuild started there reports gigabytes free, fills memory and dies hours in.
- It stops if a compiler, `make`, `bash`, `tar` or `xz` is missing.
- It warns that no ISO will be produced if `mksquashfs`, `xorriso` or `mkfs.fat` is missing.

## Tuning for this machine

Read this section when you want to know whether a port would run faster if it were compiled for
this machine's processor. Newer x86-64 processors have extra instructions, grouped into levels
above the baseline that every x86-64 processor has. `kdos march` builds a port for this
processor's level and measures the difference, one port at a time.

```sh
kdos march probe          # which instruction set levels this CPU has
sudo kdos march run lz4   # build lz4 twice and measure
kdos march report         # the ledger: kept, reverted, unmeasurable
```

**`kdos march probe`** reports which of the x86-64 instruction set levels beyond the baseline
(`x86-64-v2`, `-v3` and `-v4`) this CPU supports.

**`kdos march run <port>`** measures one port in four steps:

1. It downloads any of the port's sources this machine lacks, with `kpkg fetch`. A source it
   cannot have, offline or with a copy that does not match its hash, stops the port before
   anything is built.
2. It builds the port with and without `-march=`, the compiler option that names the level to
   build for, set to the highest of those levels.
3. It runs the benchmark named by the `bench =` line in that port's recipe against both builds,
   taking the median of five runs by default.
4. It records a verdict.

On a CPU with only the baseline level there is nothing to measure, and `run` says so.

`run` needs root, since the ledger, the source cache `/var/cache/kpkg/sources` and `kpkg`'s work
directory, `/var/cache/kpkg/work`, are root's.

The verdicts are:

| Verdict | Recorded when |
|---|---|
| `kept` | Only where the gain exceeds 3 per cent plus this machine's own measured noise |
| reverted | The difference is inside the noise |
| unmeasurable | The port has no `bench =` line |
| unbuildable | The port's `-march=` build fails |

**`kdos march report`** prints the verdicts, which are kept in `/var/lib/kdos/march.ledger`. It
lists reverted ports as prominently as kept ones.

The ledger is a record and nothing else. A `kept` verdict installs nothing and changes nothing
about how `kpkg` or `kdos update apply` builds that port. To use the faster build, rebuild the port
by hand with the level in its flags, as
[Measuring a port with kdos march](../../kfs/16-wiki/local-rebuilds-and-march.md#measuring-a-port-with-kdos-march)
shows. A package built for a level runs only on a processor that has it.

## Backups

Read this section when you want to back up your files, or to get one back from a backup.

Backups are [restic](https://restic.net/) snapshots. A snapshot is a saved copy of your files as
they were at one moment. The snapshots are kept in a *repository*, and they are encrypted,
deduplicated (data that appears twice is stored once), and readable with `restic` alone on any
machine. There are two ways to make them, and both can share one repository.

**Kup**, System Settings → System → Backups, is the one set up with the mouse. A *plan* names
three things:

- **What to back up.**
- **Where to:** a folder, an external drive, or a restic repository at any address restic reaches.
- **When:** by hand, on a timer, or after an amount of active use. A plan on an external drive
  runs when the drive is connected and a backup is due.

Kup on KDOS has restic as a backup type beside its own rsync synchronisation. Its bup type cannot
be chosen, because `bup` is not on the image.

A restic plan does four things:

- It creates the repository when it is empty.
- It saves a snapshot tagged `kup`.
- It can check the repository.
- It can remove old snapshots by one fixed policy: every snapshot of two days, then daily for a
  month, weekly for six months, monthly for two years, yearly after. It touches only snapshots
  tagged `kup`.

The plan's password is kept in KWallet, the desktop's password store, and reaches restic through a
pipe, never as an argument. With the wallet turned off, as on the live medium, the password field
says Not set and the plan needs a password file.

The Backups applet in the tray shows when each plan last ran. The settings page shows the status
it read when it opened, so reopen it to see a run that finished meanwhile.

**`kdos backup run`** is the one written in a file, for the nightly timer and for a prompt. Set it
up in five steps:

1. Create the repository: `restic -r <repo> init`. It asks for a password twice and does not store
   it anywhere.
2. Put that password, and nothing else, in `~/.config/kdos/backup.pass`, and make it private with
   `chmod 600 ~/.config/kdos/backup.pass`. `kdos backup run` refuses to run while the file is
   readable by anyone else.
3. Edit `~/.config/kdos/backup.conf` (one `key = value` per line, `#` starts a comment):

   | Key | Means | Repeats |
   |---|---|---|
   | `repo` | Where the repository is | No; the last line wins |
   | `include` | A path to back up | Up to eight; more are ignored |
   | `exclude` | A restic pattern to leave out, such as `*.iso`, passed as written | Up to eight; more are ignored |
   | `password-file` | The password file, when it is not `~/.config/kdos/backup.pass` | No; the last line wins |

   No shell reads the file, so `~` and `$HOME` are not expanded. Write every path in full.

4. Run `kdos backup run` and check that it succeeds.
5. To run it nightly, uncomment the `backup` line in `~/.config/kdos/timers.d/10-backup.timer`.

Every snapshot it makes is tagged `kdos`. Kup's pruning removes only `kup` snapshots, so it never
removes one of these.

`kdos backup run` waits for restic, prints restic's own summary and errors, and exits with restic's
status:

- 3 for a snapshot that missed files it could not read;
- 10 for no repository;
- 11 for a locked one;
- 12 for a wrong password.

It refuses with 1, before touching restic, when `backup.conf` names no `repo` or no `include`, or
the password file is missing or readable by others. An enabled timer with no configuration
therefore does nothing harmful.

**Restoring.** There are two ways to get files back:

- **In Dolphin,** the file manager. It opens a restic repository as a folder, `restic:/`, with one
  folder per snapshot, and `latest` is always the newest. Copy what you need out of it. Dolphin
  reads without taking the repository's lock, so it works while a backup runs and from read-only
  media.
- **From a terminal.** The restore is
  `restic -r <repo> --password-file <file> restore <snapshot> --target <dir> --include <path>`,
  and `restic help restore` lists the options.

[Restoring a file or folder](../../kfs/16-wiki/backups.md#restoring-a-file-or-folder) walks through
both.

## Mail

Read this section when you want to read and send mail from a terminal.

Mail is four programs sharing one directory. `~/Mail` is a Maildir, a mail folder format that
keeps one file per message, and each program is pointed at it:

| Program | Does |
|---|---|
| `mbsync` | Fetches: makes an IMAP mailbox and `~/Mail` the same, in both directions |
| `notmuch` | Indexes and searches what is there. It never fetches and never sends |
| `aerc` | Reads and writes |
| `msmtp` | Sends. `/usr/sbin/sendmail` and `/usr/bin/sendmail` both link to it |

`notmuch new` is the one command you type. A hook is a script a program runs for you at a set
point, and `notmuch new` has two:

- Its `pre-new` hook runs `mbsync -a` before the scan.
- Its `post-new` hook removes the `new` tag from what arrived.

One command therefore fetches and indexes.

The `pre-new` hook steps aside (exit 0) if `mbsync` is not installed, `~/.mbsyncrc` is unreadable,
or that file names no `Channel`, so an unconfigured machine still indexes. Otherwise a failed
fetch fails `notmuch new` too, because indexing after a fetch that did not happen would report
"0 new messages" and look like an empty inbox.

### Setting up an account

There are three files to fill in, all shipped with commented examples. The Mode column is the
file's permissions: 600 means only you can read and write it, and 644 means others can read it
too.

| File | Holds | Mode |
|---|---|---|
| `~/.mbsyncrc` | The incoming (IMAP) server | 600 |
| `~/.msmtprc` | The outgoing (SMTP) server | 600 |
| `~/.config/notmuch/default/config` | Your own address | 644 |

The two mode-600 files hold, or fetch, a password. `msmtp` refuses to send through an `.msmtprc`
that carries a `password` line and is readable by others. The image build sets both modes in the
skeleton copied into each new home.

`~/.config/aerc/accounts.conf` is not shipped. aerc refuses to start with one that anyone else can
read. Its own setup wizard writes the file at mode 600 the first time you run `aerc`, so let the
wizard do it.

Keep passwords out of all of them. `pass`, the password store described under
[Passwords and one-time codes](#passwords-and-one-time-codes), is installed, and the templates
show `PassCmd "pass show …"` (mbsync) and `passwordeval "pass show …"` (msmtp).

### Rendering attachments

A mail message can carry parts that are not plain text: a web page, a PDF, a picture. This
subsection says how aerc shows them in a terminal.

Five kinds of message part are shown as text. `~/.config/aerc/aerc.conf` sends each to one
script, `kdos-part`. Plain text, delivery reports and attached messages go through aerc's own
`colorize`. A type not listed gets aerc's *No filter configured* card, with its `:open`, `:save`
and `:pipe` hints.

The `[filters]` section replaces aerc's whole default set rather than adding to it, which is why
the plain-text rows are written out.

| Part | Shown as |
|---|---|
| HTML | `w3m -dump`, which lays tables out on the grid, so marketing mail is readable |
| An invitation (`text/calendar`) | aerc's calendar filter, run through `gawk`. It only reads: a filter runs every time a message scrolls past, and one that imported invitations would accept every meeting you looked at |
| PDF | `mutool draw -F txt` |
| An image | `chafa`, as coloured symbols, the same in every terminal. With no filter for images, aerc would instead draw a JPEG or PNG through the terminal's graphics protocol, which Konsole supports |
| A `.docx` | `docx2txt` |

`kdos-part` saves the part to a temporary file first, because `mutool` opens a document by path and
cannot read a pipe.

HTML is rendered where it cannot reach the network, so a tracking image has nowhere to report to.
`kdos-part` does this in one of two ways:

- It first tries `unshare --map-root-user --net`, which runs `w3m` with no network at all.
- Where the system refuses a new user namespace, it runs `w3m` behind an unreachable proxy instead.

It tests whether the namespace works rather than whether the `unshare` program exists. aerc's own
HTML filter checks only the program, and where namespaces are refused it shows
`unshare: Operation not permitted` in place of the message.

### OAuth

Some mail providers do not accept a password from a mail program. They ask the program to present
a token instead, which you obtain by signing in. XOAUTH2 and OAUTHBEARER are two ways of
presenting that token.

XOAUTH2 sign-in works in the three programs that talk to a server:

- `aerc` speaks it itself.
- `msmtp` has it built in.
- `mbsync` reaches it through `cyrus-sasl` and its `libxoauth2.so` plugin, which the image
  carries. SASL is the standard framework a mail program uses to sign in to a server, and
  `cyrus-sasl` is a library that implements it.

`pizauth` obtains and refreshes the token. The plugin takes whatever SASL returns as the password
and sends it as the token, so `PassCmd` is the only configuration `mbsync` needs:

```text
IMAPAccount work
AuthMechs XOAUTH2
PassCmd   "pizauth show work"
```

OAUTHBEARER is not available to `mbsync`, because the plugin implements XOAUTH2 only. A provider
that offers only OAUTHBEARER can be read in `aerc` and sent to through `msmtp`, but has no local
Maildir. Without a Maildir there is no `notmuch` index and no offline search. See
[Known gaps](../06-reference/known-gaps.md#mbsync-has-xoauth2-but-not-oauthbearer-and-no-synchroniser-has-met-a-server).

## Passwords and one-time codes

Read this section to learn where programs keep the passwords they remember for you, and how to
keep your own passwords and one-time codes.

**The session's password store** is KWallet. Programs that keep a secret for you keep it there:
a network's passphrase, a mail account's password, a browser's or a backup plan's. That holds
whether they are KDE programs or speak the freedesktop Secret Service, the common desktop
interface for storing secrets, as GTK and Electron programs do.

- **Opening it.** KWallet opens with your login password, so you are not asked again. With
  automatic login, or once you change your password elsewhere, it asks for its own the first time
  a program needs it.
- **Looking inside.** KWallet Manager browses and edits it.
- **KeePassXC** is installed for KeePass databases, with its own Secret Service switched off. Two
  providers of the same name at login race, and the loser's programs see an empty store.

**`pass`** is a password store for a prompt. It keeps one file per entry in a git repository, each
encrypted with `gpg`. There is no database and no format to migrate. Even without `pass`, `gpg -d`
reads every entry.

**One-time codes.** For a site that asks for a six-digit code, save the `otpauth://` link its QR
code contains, then ask for a code when you need one:

```sh
pass otp insert site/example        # paste the otpauth:// link
pass otp site/example               # the code for right now
pass otp -c site/example            # and copy it to the clipboard
```

A copy with `-c` is marked as a password, so Klipper, the clipboard manager, keeps it out of the
clipboard history. After 45 seconds the clipboard goes back to what it held before.

Nothing needs enabling, because `pass` loads its installed extensions automatically. The code
comes from `oathtool`, which also works on its own: `oathtool --totp -b <secret>`.

There is no one-time code for logging in to this machine. PAM is the set of modules that checks a
login, and the login stack is the file that lists them. `oath-toolkit`'s PAM module is not built,
because a wrong line in that stack locks everyone out, including whoever is trying to fix it.
These codes are for other people's websites.

## Calendar and contacts

Read this section when you want a calendar and an address book in a terminal, or want to sync
them with a server.

Calendars and contacts are plain files, like the mail. `~/.local/share/calendars` holds calendars
and `~/.local/share/addressbooks` holds address books. Each is a *vdir*: one directory per
collection, one `.ics` or `.vcf` file per item. That can be searched with `grep`, compared with
`diff` and backed up by copying. A file holding two events is not a valid vdir entry, so use
`khal import` to bring one in.

| Program | Does |
|---|---|
| `khal` | Prints what is on: `khal list today 7d`, `khal import invite.ics` |
| `ikhal` | The same calendar, full screen, to move around in. This is the *Calendar* menu entry |
| `khard` | The address book: `khard list`, `khard show`, `khard new` |
| `vdirsyncer` | Keeps a server's collection and the local vdir the same, as `mbsync` does for mail. Unconfigured, `vdirsyncer sync` does nothing and exits 0 |

**Where the files are.** `khal` and `khard` refuse to start with no store configured. The shipped
configuration therefore names one empty collection for each, and the image build creates both in
the `kdos` home. An account added later makes its own (see [Users and groups](#users-and-groups)).

- **`khal`** reads every directory under `~/.local/share/calendars/`. The image ships one,
  `personal`, which is the calendar `khal import` and `khal new` write into.
- **`khard`** reads the one address book `~/.local/share/addressbooks/personal`.
- **To add a calendar,** make a directory under `~/.local/share/calendars` and put `.ics` files in
  it. `khal` discovers it with no registration.
- **`~/.local/share/contacts`** is the default address book of Akonadi, the KDE service that
  stores calendars and contacts. KAddressBook and Merkuro use it. Akonadi treats every directory
  in it as its own, and nothing else writes there.

**The desktop side.** These are the terminal's calendar and address book. On the desktop,
Thunderbird is the default calendar and address book, and KOrganizer, Merkuro and KAddressBook
keep theirs through Akonadi. CalDAV and CardDAV are the standard protocols for keeping calendars
and contacts on a server. Each of those programs can subscribe to the same CalDAV and CardDAV
server `vdirsyncer` syncs with, so the two sides meet on the server. `ikhal` is on `Meta+Shift+C`.

**Syncing with a server** is `vdirsyncer`, configured in `~/.config/vdirsyncer/config`. A *pair*
is two storages plus the rule for settling conflicts. There is no safe default for that rule:
`a wins` discards the server's edit and `b wins` discards yours, so the shipped example makes you
choose. Run `vdirsyncer discover` once, then `vdirsyncer sync` whenever you like. Keep the
password out of the file with `password.fetch = ["command", "pass", "show", "…"]`.

**In a script.** `khard list` exits 1 on an empty address book and prints `Found no contacts`.
That is its answer for "nothing matched", not a failure, so a script that uses it has to treat
that exit as an empty result.

## Finding a file by name

Read this section when you know part of a file's name and want to find where it is.

`plocate` searches an index instead of the disk. A search by name across your whole home reads one
index file instead of walking the tree as `fd` does. Type `plocate` followed by part of the name.
`locate` is the same program under its usual name.

**The index is per user:**

- A timer in `~/.config/kdos/timers.d/` rebuilds it nightly at 03:05.
- It covers only `$HOME` and is written to `~/.cache/kdos/plocate.db`, so it can only contain
  paths you could already list.
- `LOCATE_PATH`, set in `/etc/profile.d/40-plocate.sh`, points `plocate` at it.
- An account with no index yet, a new one or a live session, gets its first at login. The timers
  service builds it in the background with `kdos-updatedb --if-missing`, which does nothing when
  the index exists.
- Run `kdos-updatedb` to rebuild it now.

`updatedb` is plocate's, in `/usr/sbin`. findutils' own `locate` and `updatedb` are not installed,
because they read and write a different index format.

Upstream plocate is a setgid program, one that runs with the rights of a group whoever starts it,
reading one shared index for the whole machine. KDOS ships neither the setgid bit nor the shared
index. The reasoning is in
[the security model](../03-architecture/security-model.md#no-setgid-binaries-and-a-per-user-locate-index).

## Language

Read this section to learn which languages the system can show, write and type, and how to set
the formats for dates and numbers.

**Menus and messages.** KDOS is in English, and only English. Every package is made without its
translations. The message catalogs, the Qt translations, the translated KDE handbooks and the
translated manual pages are removed as it is built (see
[the size and language policy](../05-developer/writing-ports.md#size-and-language-policy)), so
there is no other language for a program to switch to.

`/etc/locale.conf` ships `LANG=en_US.UTF-8`. SDDM gives that to every session, and `/etc/profile`
gives it to a login shell that has no `LANG`. It means American English, with dates such as
`11/9/26` and the dollar sign. Setting `LANG` or `LC_MESSAGES` to another language changes no
program's menus or messages. A Plasma session takes its formats from your own Region & Language page,
which Plasma fills from `/etc/locale.conf` at your first login. A later change to that file reaches
only accounts that have not logged in yet; yours changes on that page.

**Reading and writing.** Writing in another language is unaffected. What can be drawn depends on
the fonts:

- **Latin, Greek and Cyrillic** are drawn by the base's Noto Sans and DejaVu.
- **Arabic, Hebrew, Armenian, Georgian, Devanagari, Bengali, Gujarati, Gurmukhi, Kannada,
  Malayalam, Oriya, Tamil, Telugu, Sinhala, Thai, Lao, Khmer, Myanmar and Ethiopic** are drawn by
  `noto-fonts-extra`, also on the base.
- **Emoji** are drawn by Noto Color Emoji.
- **Chinese, Japanese and Korean** have no face on the base and show as boxes, in documents and in
  web pages alike (the Chinese paragraph of `example.com` among them). They are drawn once that
  language's group (below) or the faces alone (`sudo kdos update install noto-cjk`) are installed
  ([known gaps](../06-reference/known-gaps.md#chinese-japanese-and-korean-text-needs-a-font-that-is-not-on-the-base)).

**Typing.** The keyboard layout is yours to choose on System Settings → Keyboard. The input
methods below type Hindi, Tamil and the other Indic scripts from the base, and Chinese, Japanese
and Korean once their group is installed.

**Formats.** System Settings → Region & Language sets the formats (dates, numbers, currency and
paper size) for each account, by any region Qt's locale data knows. Every KDE program follows them
from the next login. The installer starts every account on English as written in the time zone's
country, in `/etc/xdg/plasma-localerc` (see [3. Time](installation.md#3-time)).

A program that formats through the C library instead (`date`, `ls -l`) names days and months in a
region's language only for the seventeen regions `locale -a` lists, and writes numbers and
currency the C way for every region.

What is missing is listed in
[Known gaps](../06-reference/known-gaps.md#every-program-speaks-english).

## Input methods

An input method turns the keys you press into characters a keyboard layout cannot produce on its
own. Read this section when you want to type such a language.

`fcitx5` is the input method framework, for typing languages that need more than a keyboard
layout. An engine is a plug-in that gives the framework its input methods. The base carries the
framework, its settings page and the m17n engine. The m17n methods type Hindi (Inscript and the
phonetic `itrans`), Tamil 99, Bengali, Telugu, Kannada, Malayalam, Gujarati, Punjabi, Odia,
Sinhala, Thai and many more.

On a machine set up for India, whose keyboard layouts include `in` or whose time zone is
`Asia/Kolkata`, a new account's profile names Hindi Inscript and Tamil 99. With no Chinese,
Japanese or Korean group installed, the first `Ctrl+Space` there turns on Hindi Inscript. On any
other machine, add an m17n method on System Settings → Input Method first, as below.

Each other language's engine, and the CJK fonts (CJK stands for Chinese, Japanese and Korean), are
a group. The comment after each command says what the group brings:

```sh
sudo kdos update install lang-zh   # Chinese: pinyin, shuangpin and the table methods, and Noto CJK
sudo kdos update install lang-ja   # Japanese: Anthy, and Noto CJK
sudo kdos update install lang-ko   # Korean: Hangul, and Noto CJK
sudo kdos update install lang-in   # Indic tables (Tamil Remington, Malayalam phonetic…) and Sinhala Sayura
```

Vietnamese (`fcitx5-unikey`), more Chinese tables (`fcitx5-table-extra`), Rime (`fcitx5-rime`,
Chinese through Rime's pinyin, Bopomofo, Cangjie and stroke schemas) and Chewing
(`fcitx5-chewing`, Traditional Chinese by Zhuyin) are installed by name,
`sudo kdos update install fcitx5-rime`. They bring no fonts; Chinese text needs Noto CJK, which
`lang-zh` carries, or `sudo kdos update install noto-cjk` alone.

**Which CJK face is used.** Each group also makes its language's variant of Noto Sans CJK the
first CJK face for `sans-serif`, `serif` and `monospace` (`noto-cjk-prefer-zh`, Simplified
Chinese; `noto-cjk-prefer-ja`; `noto-cjk-prefer-ko`). The reason is that Chinese, Japanese and
Korean draw many of the same Han characters differently, and the session's `en_US.UTF-8` gives
fontconfig, the library that picks fonts, no language to choose by. Without the preference, every
kanji and hanzi (Han characters in Japanese and in Chinese text) takes the Korean forms. With two
groups installed, Japanese comes before Korean and Korean before Chinese. `fc-match -s sans-serif | grep -m1 CJK` names the face in force.

**Adding an engine.** Once a group is installed:

1. Log out and back in, so fcitx5 restarts.
2. Open System Settings → Input Method → **Add Input Method…**.
3. The list opens with **Only Show Current Language** ticked. The session's language is always
   English, so the list shows only English keyboard layouts and hides Pinyin, Anthy, Hangul and
   the m17n methods. Untick it, or type the engine's name in the list's **Search…** field.
4. Choose the engine, then **Add** and **Apply**.

fcitx5 keeps in its list only the engines that are installed, so an engine installed later is
always added there by hand. System Settings → Input Method adds and orders the input methods.

**How programs reach it.** KWin, the window manager, starts fcitx5 as the session's input method
and restarts it if it dies, as `[Wayland] InputMethod` in `kwinrc` names. System Settings →
Keyboard → Virtual Keyboard chooses another, such as the on-screen keyboard.

Qt 6, GTK 3 and GTK 4 programs reach it through KWin's text input, each toolkit choosing by
itself, so no `QT_IM_MODULE` or `GTK_IM_MODULE` is set. fcitx5's own GTK module, which each
language group brings, serves a GTK program under Xwayland
([Input methods](../03-architecture/session.md#input-methods)).

**The keys:**

- **`Ctrl+Space`** turns the input method on and off, between the keyboard layout and the method
  used last. That is fcitx5's own binding. Pressed again with `Ctrl` still held, the second
  `Space` turns it off and each one after steps through the methods of the group. The method can
  also be chosen from the input method's tray menu.
- **`Meta+Alt+Space` and `Meta+Alt+Shift+Space`** cycle fcitx5's input-method groups, which the
  Input Method page adds. The image ships one group, so they change nothing until a second
  exists. They are set in `/etc/xdg/fcitx5/config`, off fcitx5's default `Meta+Space`, because
  `Meta+Space` opens KRunner and KWin's shortcuts are matched before a key reaches the input
  method.
- **`Meta+Alt+K`** is KWin's, and switches keyboard layouts. Keyboard layouts added on System
  Settings → Keyboard are KWin's, not fcitx5's. `/etc/xdg/fcitx5/conf/wayland.conf` turns off
  fcitx5's *Allow Overriding System XKB Settings*. That setting would otherwise write fcitx5's own
  `us` into `~/.config/kxkbrc` at every start and on every input-method change, replacing the
  layouts the installer and the Keyboard page set.

**The candidate window** is the small window that lists the characters you can choose. fcitx5
draws it beside the text being typed, in a program that tells it where the cursor is. It is dark
under a dark accent and light under Paper, with its highlight in the accent.
`/etc/xdg/fcitx5/conf/classicui.conf` arranges that by turning on fcitx5's *Follow system
light/dark color scheme* and *Follow system accent color*.

Cloud pinyin is compiled out, because it would send what you type to a remote service.

## See also

- [Configuration](../06-reference/configuration.md): every file and key named here.
- [The daemons](../04-programs/daemons.md): what each root service owns.
- [KDOS settings pages](../04-programs/kdos-settings.md): the Firewall, Health, System Versions
  and Backups pages.
- [Discover](../04-programs/discover.md): system updates, firmware and the KDOS backend.
- [Boot and init](../03-architecture/boot-and-init.md): the boot path and the service convention.
- [The kdos command](../04-programs/kdos-command.md): every diagnostic on this page.
- [Packaging](../03-architecture/packaging.md): ports, the binary host and updates.
- [The ports catalogue](../06-reference/ports-catalogue.md): every port `kdos update` can install,
  by shelf.
- [How KDOS differs](../01-philosophy/how-kdos-differs.md): why services, packages and settings
  are arranged this way.
- [Security model](../03-architecture/security-model.md): what `wheel` means and what is not
  protected.
- [Installation](installation.md): the services, accounts and swap the installer sets up.
- [Known gaps](../06-reference/known-gaps.md): what does not exist.

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 10.* Previous: [9. Theming](theming.md) · [Contents](../README.md) · Next: [11. Accessibility](accessibility.md)
