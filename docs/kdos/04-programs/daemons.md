# The daemons

Your desktop runs as you, so it cannot open a port in the firewall or set the machine's clock. KDOS
has six small daemons that run as root and do those jobs when they are asked. Each one answers a few
fixed requests and nothing else.

This chapter says what each of them does, who may ask it, which file configures it, and how to find
out why a request was refused. It also covers `kdos-mdnsd` and `kdos-boxsock`, which do not run as
root, and the services from other projects that run beside them.

Why the checks are made this way is in [The security model](../03-architecture/security-model.md). How
services start is in [Boot and init](../03-architecture/boot-and-init.md).

## At a glance

| Daemon | Does | Reached by | Service | Not started when |
|---|---|---|---|---|
| `kdos-settingsd` | Name, clock, time zone, locale, keyboard, encrypted DNS | System bus | `settingsd` | — |
| `kdos-sysupdated` | Installs a system update into the other slot, and confirms it | System bus | `sysupdated` | — |
| `kdos-powerd` | Firewall services, and the look of the boot and the login screen | `/run/kdos-powerd.sock`, system bus | `powerd` | — |
| `kdos-energyd` | Says which application uses the processor's energy | `/run/kdos-energyd.sock` | `energyd` | The processor has no energy counter |
| `kdos-oomd` | Ends a program before memory runs out | `/run/kdos-oomd.sock` | `oomd` | The kernel does not report memory pressure |
| `kdos-packd` | Installs and mounts application packs | `/run/kdos-packd.sock` | `packd` | The kernel has no EROFS |
| `kdos-mdnsd` | Finds `.local` names, as `nobody` | UDP `127.0.0.1:5380` | `mdns` | Avahi is missing or disabled |

Use the service name with `service`:

```sh
service list                # every service, and whether it starts at boot
service status powerd
service restart settingsd
service disable oomd        # do not start it at boot
```

`service status` and `start` also take part of a name. `service disable` and `enable` need it exactly:
`service disable pack` reports success and disables nothing. The rest of the command is under
[ksvc and service](kdos-command.md#ksvc-and-service).

### Who may ask for what

A daemon with a socket asks the kernel who is calling, and answers root and the group `wheel`. A daemon
on the bus asks polkit, and never asks it about root.

| Daemon | `wheel` | The person at the machine | Anyone else |
|---|---|---|---|
| `kdos-settingsd` | As polkit says | Time zone and network time without a password. The rest with an administrator's | Refused |
| `kdos-sysupdated` | As polkit says | Checking for an update without a password. Installing with an administrator's | Checking answers from the last result. The rest needs an administrator's password |
| `kdos-powerd`, bus | As polkit says | Accent and splash without a password. The firewall with an administrator's | Reading only |
| `kdos-powerd`, socket | Everything | Reading, accent and splash | Reading only |
| `kdos-energyd` | Everything | Refused | Refused |
| `kdos-oomd` | Everything | Everything | Refused |
| `kdos-packd` | Everything | Refused | Refused |

To see why a user is refused by `kdos-powerd` or `kdos-oomd`, ask the program itself. It needs no
rights:

```sh
kdos-powerd --explain <user>
```

A change of group counts from the next request, without a new login.

## The shape they share

### Supervision and logging

[`ksvc`](../06-reference/glossary.md#ksvc) starts each daemon from its script in `/etc/init.d`, and
starts it again five seconds after it exits. To stop one, it asks first, and kills after five
seconds.

What a daemon prints goes to syslog under its full name, and to `/run/kdos-svc.<full name>.log`:

```sh
cat /run/kdos-svc.kdos-powerd.log
```

That file holds 64 KiB. Then it becomes `.log.old` and a new one starts. Read it when syslog is not
running.

If a daemon cannot work on this machine, its script says `[SKIP] <name>: <reason>` at boot and does
not start it. A daemon that starts and keeps failing shows as `[FAIL]` in `service status`, with its
exit status.

The daemons on the bus start again when the bus does. `kdos-settingsd` and `kdos-sysupdated` exit
with status 3, and are not started again, when another program already owns their name. D-Bus
starts none of these daemons by itself.

A daemon started by hand gets the same environment as at boot, and nothing from your shell.

### The socket

Every user may connect to a socket in `/run`. The daemon reads the caller's identity from the kernel
and answers `err not permitted` to one it does not accept. So do not expect the file's mode, 0666, to
say who is allowed.

A client sends one short line and reads the answer, and the connection closes. No request names a
path: it names a service, an accent or a pack from a list the daemon itself gives.

## kdos-powerd

`kdos-powerd` opens named services in the firewall, and changes what is drawn before anyone logs in:
the boot menu, the splash, the text console and the login screen.

| Request on the socket | Does |
|---|---|
| `ping` | Answers `ok` |
| `firewall list` | Lists the services: name, `on` or `off`, and what it is for |
| `firewall knocks` | Lists how many packets were turned away from each closed service |
| `firewall <service> on\|off` | Opens or closes one service |
| `accent <scheme>` | Changes the colours |
| `splash phosphor\|snow\|modern` | Changes the motion of the boot splash |

Anyone may send the first three. Every refusal is logged with the caller's user id.

On the system bus the same things are `io.kdos.Power1`, which the Firewall page uses. Its polkit
actions are:

| Action | The person at the machine | Anyone else |
|---|---|---|
| `io.kdos.firewall.set` | An administrator's password | Refused |
| `io.kdos.accent.set`, also for the splash | Allowed | Refused |
| `io.kdos.filesharing.start` | Allowed | Refused |

### The client

```sh
kdos-power firewall list|knocks|<service> on|off
kdos-power accent <scheme>
kdos-power splash phosphor|snow|modern
kdos-power ping
kdos-power suspend|poweroff|reboot
```

The last line does not use the daemon. It runs `loginctl`, as the Leave menu does, so polkit
decides about you and the screen is locked before the machine sleeps.

| Exit status | Means |
|---|---|
| 0 | Done |
| 1 | The daemon refused, failed or is not running |
| 2 | Wrong usage |

If the daemon is not running, start it with `service start powerd`.

### firewall

You open a service by its name. The daemon decides which ports the name means, so a program that asks
it can never open any other port.

| Service | Opens | For |
|---|---|---|
| `ssh` | TCP 22 | Logging in over SSH. This also starts `sshd`, now and at boot; `off` stops it |
| `http`, `https` | TCP 80, TCP 443 | A web server |
| `ipp` | TCP 631 | Sharing a printer |
| `smb` | TCP 445 | Sharing files with Windows (Samba) |
| `nfs` | TCP 2049 | Sharing files over NFSv4 |
| `kiwix` | TCP 8080 | Kiwix |
| `mqtt` | TCP 1883, 8883 | Mosquitto |
| `xmpp` | TCP 5222 | Prosody |
| `irc` | TCP 6667, 6697 | An IRC server |
| `mumble` | TCP and UDP 64738 | A Mumble server |
| `mail` | TCP 25, 143, 465, 587, 993 | Maddy |
| `caldav` | TCP 5232 | Radicale |
| `tryton` | TCP 8000 | GNU Health |
| `caddy` | TCP 8443 | The HTTPS site in the shipped `/etc/caddy/Caddyfile` |
| `dlna` | TCP 8200, UDP 1900 | MiniDLNA |
| `syncthing` | TCP and UDP 22000, UDP 21027 | Syncthing |
| `kdeconnect` | TCP and UDP 1714–1764 | KDE Connect |
| `vnc` | TCP 5900 | Sharing this desktop with Krfb |
| `rdp` | TCP 3389 | Sharing this desktop with KRdp |
| `mosh` | UDP 60000–61000 | Mosh. Open `ssh` as well |
| `babel` | UDP 6696 | Mesh routing with Babel |
| `nut` | TCP 3493 | Telling other computers about the UPS |
| `snmp` | UDP 161 | SNMP queries |
| `xonotic` | UDP 26000 | A Xonotic server |

Opening a name does not start the program behind it, except for `ssh`. Start its service yourself
([Opening a service](../02-user-guide/administration.md#opening-a-service)).

If you give a program another port in its own settings, no name here opens it. Write a rule of your own
([Adding your own rules](../02-user-guide/administration.md#adding-your-own-rules)).

The daemon writes `/etc/nftables.d/50-kdos-services.nft` whole at every change, so never edit that
file. Put your rules in another file in the same directory. Before a change is loaded, `nft --check`
tests the whole ruleset. If it does not load, the old file is put back and the answer is
`err the ruleset would not load; nothing changed`. Rules of containers and hotspots are not touched.

The count of refused packets starts again at every change. Packets from this machine are not counted.
`-1` means that nothing was counted, which is not the same as zero.

### accent

`accent` takes one of the eight [accents](../02-user-guide/theming.md#the-eight-accents): `phosphor`,
`amber`, `ice`, `bone`, `norton`, `borland`, `perfect` or `paper`. It changes:

- `/etc/kdos/accent`, from which the boot takes the splash's colour;
- the boot menu and `/etc/vtrgb`, the console's colours, through `kdos-bootctl theme`;
- the login screen, by copying a set from `/usr/share/kdos/greeter/<accent>/` into the home of the
  account `sddm`.

It does not change a desktop session. `kdos theme` does that, and sends this request for the rest.

A part that cannot be written is not an error. On the live medium the answer is
`ok <scheme> (boot menu unchanged)`.

### splash

| Motion | Shows |
|---|---|
| `phosphor` | A CRT switching on |
| `modern` | A still mark |
| `snow` | The mark with snow falling, and the winter picture on the login screen |

The daemon writes `kdos.splash=` into the boot menu through `kdos-bootctl splash`. `/etc/kdos/season`
exists while `snow` is chosen. `kdos phosphor on|off` and `kdos season on --splash` send this request.

### Starting Samba for a shared folder

`smbd` starts at boot only when somebody can share: the group `sambashare` has a member, a folder is
already shared, or `/etc/samba/smb.conf` defines a share. It must be running before the first folder
can be shared.

Dolphin's Share tab adds you to `sambashare`. At your next login the session asks `kdos-powerd` to
start Samba, so you do not have to restart the machine. That request is refused while the service
`samba` is disabled.

Nothing stops `smbd` when the last share goes, until the next boot.

### What happens around a suspend

elogind suspends the machine, and `kdos-powerd` has no part in it:

1. The Leave menu, `kdos-power suspend`, PowerDevil or the lid asks elogind, and polkit decides.
2. elogind waits up to five seconds, while the screen is locked and NetworkManager takes its devices
   down.
3. The hooks in `/usr/lib/elogind/system-sleep` run, TLP's among them.
4. The kernel suspends to memory. Hibernation takes the same steps; see
   [Hibernation](../03-architecture/boot-and-init.md#hibernation).
5. On waking, the hooks run again and the network comes back.

The lid suspends unless the machine is docked. That is set in
`/etc/elogind/logind.conf.d/50-kdos.conf`.

The power key shuts the machine down, at the login screen and in a session. In a session every window
is asked to close first. After ten seconds a notification offers **Cancel Logout**. After two minutes
the machine shuts down anyway, and **unsaved work is lost**. Only that notification stops it: Cancel
in an application's own window does not. To change what the key does, use System Settings' Power
Management page.

### Testing it

Each of these runs one request's rules without the socket, and needs the same rights to write:

```sh
kdos-powerd --firewall list|knocks
kdos-powerd --firewall <service> <on|off>
kdos-powerd --accent <scheme>
kdos-powerd --splash phosphor|snow|modern
kdos-powerd --file-sharing
```

Set `KDOS_POWERD_ETC` to a scratch directory to keep them off your own `/etc`, the kernel's rules and
the boot menu.

## kdos-energyd

`kdos-energyd` says which application is using the processor's energy:

```sh
kdos-energy            # the report
kdos-energy --json
kdos-energy ping
```

```text
KDOS energy  —  30 s of samples, RAPL package-0

  firefox-esr (appbox kdos-apps)          75.5%  gpu 75.0%
  kwin_wayland                            15.4%  gpu 25.0%
  gimp (appbox kdos-apps)                  0.4%  gpu  0.0%
  short-lived and exited processes         8.7%
```

Read the report like this:

- The figures are shares of the energy above idle. They are never watt-hours, because the counter,
  Intel's [RAPL](../06-reference/glossary.md#rapl), sees only the processor and not the screen, the
  radio or the disk.
- The daemon samples every ten seconds and takes the lowest power it has seen as idle. With fewer than
  30 samples the report says that the idle figure is still falling, and early shares read low.
- A process that started and ended between two samples has no name. Its share is in the last line.
- The `gpu` column is time on the graphics card, not energy. A driver that does not report it has no
  column.
- Time the machine spent asleep is left out.

Only root and `wheel` get an answer, because the report is a list of what everyone on the machine is
running. System Monitor's KDOS sensors use the same report.

The client exits 1 when the daemon is not running. Most virtual machines have no energy counter, and
there the daemon is never started and the client says so.

`kdos-energyd --fixture <dir>` prints the report from recorded samples, and `--json` gives it as JSON. It
needs neither root nor a counter.

## kdos-oomd

`kdos-oomd` ends the program that is starving the machine of memory, before the desktop freezes. The
kernel has such a killer too, but on a machine with swap it often acts minutes after the desktop has
stopped answering.

### How it decides

**When.** The kernel wakes the daemon when every running task has waited for memory for 150 ms within
one second. The daemon then looks at `/proc/meminfo`, and acts only if memory is short:

- at most 10% of it is available;
- or at most 25%, when swap is full.

A large copy can make the machine wait with plenty of memory free, and nothing is killed then. After
a scan that found memory short the daemon waits ten seconds before it scans again.

**What.** It takes the first of these that exists:

1. the largest process of a box that is over the `memory` in its
   [profile](kdos-appbox.md#memory-and-grants);
2. the largest process in any box, if it is at least half the size of the largest on the machine;
3. the largest process on the machine.

**What it never kills.** Process 1, kernel threads, and the desktop: `kwin_wayland`,
`kwin_wayland_wr`, `plasmashell`, `ksmserver`, `kded6`, `plasma_session`, `kglobalacceld`,
`kscreenlocker_g`, `Xwayland`, `xdg-desktop-por`, `polkit-kde-auth`, `ksecretd`, `sddm`,
`sddm-helper`, `sddm-greeter-qt`, `elogind`, `turnstiled`, `dbus-daemon`, `ksvc`, `kdos-powerd`,
`kdos-energyd`, `kdos-oomd`, `kdos-settingsd`, `accounts-daemon`, `wireplumber`, and every name that
starts with `pipewire`. The names are cut to 15 characters, as the kernel keeps them.

**To protect a program of your own**, start it as root with a low `oom_score_adj`. A process at -500
or lower is never chosen, and the programs it starts inherit the value:

```sh
choom -n -1000 -- <program>
```

Each kill is logged with the program, its box, its size, and how much memory was available:

```sh
grep 'kdos-oomd: killed' /var/log/messages
```

The socket answers `ping`, `status` (how many were killed, and the last one) and `protected` (the list
above). It takes no other request, so nobody can use it to kill something.

### Testing it

`kdos-oomd --fixture <dir>` reads a recorded `/proc`, prints what it would kill, and kills nothing. It
exits 1 when it would leave everything alone. `kdos-oomd --protected` prints the protected names, and
`--explain <user>` says whether that user may read the socket. `testing/oomd-fire.sh` runs a virtual
machine out of memory on purpose.

## kdos-packd

`kdos-packd` is the only program that installs and mounts application
[packs](../06-reference/glossary.md#pack). What a pack is, how one is checked and how packs become a
box is in [Packs and boxes](../03-architecture/packs-and-boxes.md#installing-a-pack). This section is
what you can ask the daemon.

| Request | Does |
|---|---|
| `list` | Lists the packs: id, version, kind, state, size, and `store` or `medium` |
| `info <id>` | Prints one pack's metadata, state and mount point |
| `mount <id>`, `unmount <id>` | Mounts a pack or releases it. One that a box uses stays mounted |
| `compose <box> <id>…` | Builds your box's root from up to 32 packs |
| `decompose <box>` | Takes it apart |
| `install <file> [<index>]` | Checks a file in the staging directory and installs it |
| `remove <id>` | Deletes a pack |
| `rollback <id>` | Puts back the newest earlier version that was kept |
| `graft <id>`, `ungraft <id>` | Links a data pack's files where programs look for them, or removes the links |
| `status` | Prints the directories, how packs are mounted, the counts, and each composed box |
| `ping` | Answers `ok` |

`kdos-appbox`, `kdos-box` and Discover send these for you. None of them sends `unmount` or
`rollback`, so write those to the socket yourself. Only root and `wheel` get an answer:

```sh
echo 'rollback app.scribus' | socat - UNIX-CONNECT:/run/kdos-packd.sock
```

| Path | Holds |
|---|---|
| `/var/lib/kdos/packs` | The installed packs, as `<id>.kpack` |
| `/var/lib/kdos/packs/staging` | Files waiting to be installed. Anyone may write here |
| `/var/lib/kdos/packs/mnt` | The mount points |
| `/var/lib/kdos/packs/pack-manifest` | The links that grafts made |
| `/mnt/iso/packs` | The packs on the boot medium |
| `/etc/kdos/keys/packs` | The keys packs are checked against |
| `/etc/kdos/packd.conf` | The configuration |

`install`, `remove` and `rollback` refuse while a box uses the pack. Stop the box first. An install
needs room for a second copy of the pack while it runs.

### Keeping earlier versions

`/etc/kdos/packd.conf` says how many earlier versions of each pack to keep:

```ini
retain = 1
```

The default is 1 and the most is 8. With 0 there is nothing to roll back to. Old versions are deleted
after an install and at no other time. After you change the file, run `service restart packd`.

Two variables in the daemon's environment change its rules. `KDOS_PACK_RETAIN` replaces `retain`, and
`KDOS_REQUIRE_SIG` refuses every unsigned pack.

### Testing it

`kdos-packd --fixture <store> [medium]` lists the packs in a scratch directory and prints how it would
compose and graft them. It mounts nothing. The other `--fixture-…` flags, which the self-test uses,
are in the usage text and in the comments of `main.c`.

## kdos-settingsd

`kdos-settingsd` sets the machine's name, clock, time zone, locale and keyboard. KDE asks for these
through interfaces that systemd defined, and KDOS has no systemd, so this daemon answers for
`org.freedesktop.hostname1`, `timedate1` and `locale1`. System Settings, `plasma-setup`, the login
screen and `kdos timezone|hostname|locale|keymap` all use it. What you see of it is under
[KDOS's settings pages](kdos-settings.md#kdos-settingsd).

### Where each setting is kept

Nothing is cached, so a file you edit by hand is what the next program reads.

| Setting | File |
|---|---|
| Name | `/etc/hostname`, and the `127.0.1.1` line of `/etc/hosts` |
| Pretty name, icon, chassis, location | `/etc/machine-info` |
| Time zone | `/etc/localtime`, and `/etc/profile.d/20-timezone.sh`, which sets `TZ=':/etc/localtime'` |
| Wi-Fi country | `/etc/modprobe.d/kdos-regdom.conf`, chosen from the time zone |
| Network time | On unless `/etc/service.disabled/chrony` exists |
| Locale | `/etc/locale.conf` |
| Console keymap | `/etc/keymap`, and a copy in `/boot/efi/EFI/kdos/keymap` for typing a disk passphrase |
| Desktop keyboard | `/etc/kdos/xkb.conf`, and `/etc/xdg/kxkbrc`, which is written whole |

What follows from a change:

- **Time zone.** Running KDE programs show the new time at once. Other programs may keep the old zone
  until they restart. The Wi-Fi country changes with the zone, and a zone with no country, such as
  `UTC`, takes the radio back to the limits that are allowed everywhere.
- **Locale.** The system `LANG` reaches an account at its first login. After that the account's own
  Region & Language page decides. A language the system does not have is refused.
- **Keyboard.** A new layout reaches the login screen and every account that has not chosen its own in
  System Settings. With no layout in `xkb.conf`, the one nearest to the console keymap is used.
- **Hardware clock.** It is always read and written as UTC. Nothing in KDOS tells the kernel to take it
  for local time, so `SetLocalRTC(true)` is refused. Beside Windows,
  [the clock can be wrong](../06-reference/known-gaps.md#beside-windows-the-clock-is-off-by-the-time-zone-until-network-time-sets-it)
  until you change a setting there.

Each value is checked before you are asked for a password, so a zone, keymap or layout that does not
exist is refused at once.

| What | polkit action | The person at the machine |
|---|---|---|
| Time zone, network time | `org.freedesktop.timedate1.set-timezone`, `set-ntp` | Allowed |
| Clock | `org.freedesktop.timedate1.set-time` | An administrator's password |
| Locale, keyboard | `org.freedesktop.locale1.set-locale`, `set-keyboard` | An administrator's password |
| Names | `org.freedesktop.hostname1.set-hostname`, `set-static-hostname`, `set-machine-info` | An administrator's password |
| Serial number and product id | `org.freedesktop.hostname1.get-hardware-serial`, `get-product-uuid` | An administrator's password |
| Encrypted DNS | `io.kdos.dns.set` | An administrator's password |

System Settings' Date & Time page asks for a password at every Apply, even for a time zone alone.
`kdos timezone` does not. A password prompt that stays open for five minutes counts as a refusal.

### Encrypted DNS

`io.kdos.Dns1` chooses who answers the machine's name lookups. Use the
[Encrypted DNS page](kdos-settings.md#encrypted-dns) for it. The services it offers are in
`/usr/share/kdos/dns-providers`.

When it is on, `dnscrypt-proxy` listens on `127.0.0.54` with the configuration
`/etc/kdos/encrypted-dns.toml`, as the service `encrypted-dns`. NetworkManager's `dnsmasq` sends it
every name that no VPN, private domain or `.local` rule claims, by
`/etc/NetworkManager/conf.d/50-kdos-encrypted-dns.conf`. If a step fails, the earlier choice is put
back. It cannot be turned on without `dnscrypt-proxy` or NetworkManager.

### Testing it

`KDOS_SETTINGSD_ETC`, `KDOS_SETTINGSD_SHARE` and `KDOS_SETTINGSD_SYS` replace `/etc`, `/usr/share` and
`/sys`. With the first one set, the daemon leaves the kernel's name and the clocks alone.

## kdos-sysupdated

`kdos-sysupdated` lets Discover offer and install a new version of KDOS, and confirms the new slot
after it has started. It runs `kdos update` and `kdos-bootctl` for all the work.

What an update is, is under [Updating a machine](../03-architecture/packaging.md#updating-a-machine).
What Discover shows is under [System updates](discover.md#system-updates).

**Discover** uses `org.freedesktop.sysupdate1`, another interface that systemd defined. Looking for an
update is `CheckNew`. Downloading and writing it is `Acquire`, and `Install` makes the machine start
it next.

- It fetches the signed indexes at most once an hour, and no package. It looks again at once when a
  stick is plugged in or taken out, and after a fetch that had no network.
- It refuses before it starts when something is not signed by a trusted key, when a package is
  missing from the release, or when the other slot cannot be mounted.
- It offers nothing while the running slot is still on trial.
- Without a second slot it offers no system update. Use `kdos update apply` in a terminal instead.

**System Versions** and the update notifier use `io.kdos.Slots1`. Its methods are `ListSlots`, `Try`,
`CancelTry`, `SetChannel`, `SetInstallRoute` and `Bless`. The channel and the route are saved as
`tree =`, `install =` and `build-deps =` in `/etc/kdos/update.conf`. A channel is a directory, or an
`https://` or `file:///` address; `http://` is refused.

| polkit action | For | The person at the machine | Anyone else |
|---|---|---|---|
| `org.freedesktop.sysupdate1.check` | Looking for an update | Allowed | An administrator's password |
| `org.freedesktop.sysupdate1.update` | Installing it, or cancelling | An administrator's password | The same |
| `org.freedesktop.sysupdate1.update-to-version` | Installing a version by name | An administrator's password, every time | The same |
| `io.kdos.slots.try`, `channel`, `install-route` | The System Versions page | An administrator's password | The same |
| `io.kdos.slots.bless` | Confirming a boot | Allowed | Refused |

### Confirming a boot

A new slot is kept only after it has proved itself: every service has started, and a desktop session,
or the login screen, has stayed up for a minute. The daemon then runs `kdos-bootctl mark-good`. The
two marks, and what counts on a machine without automatic login, are under
[Counting and confirming](../03-architecture/boot-and-init.md#counting-and-confirming).

A `kdos-bootctl` run that takes longer than 20 seconds is stopped and logged. The confirmation is then
tried again half a minute later.

### Options

The init script starts the daemon with none of these:

| Option | Default | Does |
|---|---|---|
| `--session` | off | Use the session bus. With `--root`, this runs it without root |
| `--root DIR` | `/` | Use every file under another directory |
| `--proc DIR` | `/proc` | Read processes from another tree |
| `--bless-after SECONDS` | 60 | How long the login screen must stay up |
| `--tick SECONDS` | 5 | How often the boot state is checked |
| `--refresh-after SECONDS` | 3600 | The least time between two fetches. `0` never fetches |
| `--sync-limit SECONDS` | 20 | How long a `kdos-bootctl` run may take |

When an update fails, its messages are in syslog under `kdos-sysupdated`.

## kdos-mdnsd

`kdos-mdnsd` lets every program find machines on the local network by name, as `<host>.local`. It asks
Avahi, which finds them. Other systems do this inside the C library, and
[musl](../06-reference/glossary.md#musl) has no place for it.

A lookup goes to NetworkManager's `dnsmasq`, which sends `.local` names to this daemon on UDP
`127.0.0.1:5380`. The rule is `/etc/NetworkManager/dnsmasq.d/kdos-mdns.conf`.

- An answer, or a miss, is kept for ten seconds.
- A name that nothing answers fails after three seconds.
- An IPv6 link-local address is left out.
- Names outside `.local` are refused.

It starts as root to take the port, then becomes `nobody`. It is not started when Avahi is missing or
disabled. `.local` names do not resolve on a machine whose network is not run by NetworkManager; see
[Known gaps](../06-reference/known-gaps.md#local-names-resolve-only-through-networkmanagers-dnsmasq).

To test it, `--port N`, `--socket PATH` and `--user NAME` change where it listens, which Avahi it asks
and which account it becomes. `kdos-mdnsd --answer QUERY-FILE AVAHI-REPLY` answers one recorded
packet.

## kdos-boxsock

`kdos-boxsock` gives each launcher of a [box](../06-reference/glossary.md#box) its own Wayland socket,
so that the desktop knows which box a window came from. It runs as you and not as root, one process
for each launcher, and `kdos-appbox` starts it at every launch.

```sh
kdos-boxsock [-s confined|tagged] <box> [<launcher-id>]
```

It makes the socket in `$XDG_RUNTIME_DIR/kdos/box/<box>` and registers it with KWin. Every window that
is opened through it then carries three things the application can neither see nor change:

| Tag | Is | Used for |
|---|---|---|
| Application id | The launcher id, `<box>` or `<box>.<stem>` | The icon, the pinned task and the window rule |
| Instance id | The box | Its `grant` lines, and the badge in the title bar |
| Engine | `io.kdos.appbox+private` or `+tagged` | Whether the box is fully closed |

It prints `ready <path>` and stays running for as long as the box needs the socket. If KWin cannot tag
it, it prints `error <reason>` and the application does not start, because an untagged socket would
have every right the desktop has. Wrong usage exits 2.

A box name has 1 to 63 characters from `A-Z a-z 0-9 . _ -`, and starts with a letter or a digit. The
same rule holds for a pack id and a service name.

## The other services ksvc runs

These come from other projects, and KDOS starts them the same way:

| Service | Does |
|---|---|
| `elogind` | Logins, seats, suspend and shutdown. Configured in `/etc/elogind/logind.conf.d/50-kdos.conf` and `sleep.conf.d/50-kdos.conf` |
| `polkitd` | Decides who may do what. KDOS's own rules are `/etc/polkit-1/rules.d/50-kdos.rules` |
| `accounts` | The Users page, and the pictures on the login screen |
| `iio-sensor-proxy` | Screen rotation and automatic brightness, where there is a sensor |
| `tlp` | Applies TLP's settings at boot and exits |
| `tlppd` | The power profiles of the battery applet |
| `turnstiled` | Each login's runtime directory and [user services](../06-reference/glossary.md#user-service). The login screen needs it |
| `crond` | Your own crontabs. The system's jobs are [timers](../02-user-guide/administration.md#periodic-jobs), and `/etc/crontab` is not read |

## utmpd and wtmpd

`utmpd` records who is logged in, and `wtmpd` keeps the history in `/var/log/wtmp`. They run as the
account `utmp`, and both are the service `utmps`. If you disable it, `who`, `w`, `users` and `last`
report nothing. See [Login records](../03-architecture/boot-and-init.md#login-records).

## Adding a root daemon

A new daemon follows these rules:

1. It runs in the foreground, and its script in `/etc/init.d` starts it with `supervise`. It has no
   D-Bus activation file. A script whose daemon owns a bus name calls `wait_bus_name` afterwards, or
   `wait_bus_name_later` when nothing in the boot needs it. If the daemon exits when it loses the bus,
   start it with `supervise --restart-with dbus`, so that it comes back with the bus. `--final-exit <n>`
   names an exit status after which it is not started again.
2. The script skips it, with a reason, on a machine where it cannot work. A daemon that starts and
   fails is started again every five seconds for ever.
3. It has one socket in `/run`, or names on the system bus that only root may own. It refuses to start
   there when it is not root.
4. On a socket it accepts root and `wheel`, by calling `kb_uid_allowed()`. Anyone else is let in by
   elogind or polkit, never by another group. On the bus it asks polkit without waiting for the
   answer, under an action with its own `.policy` file.
5. No request takes a path.
6. A client that says nothing, or a password prompt nobody answers, holds up nothing else.
7. It can be tried without root, on a scratch directory.
8. It runs other programs by absolute path with a list of arguments, never through a shell.
   `kdos-powerd`, `kdos-settingsd` and `kdos-sysupdated` find some of theirs through `PATH` instead.
9. It links no toolkit, and only libraries you are willing to run as root.
10. What it refuses is written in this chapter.

The source and the recipe go in `src/daemons/<name>/`, the port's name in
`script/phases/50_desktop/packages.txt` under `src-daemons`, and the script in
`fs/etc/init.d/<NN>_<service>.sh`. Scripts start in the order of their numbers, so a daemon on the bus
comes after `polkitd`, which is 41.

## See also

- [Filesystem and IPC](../06-reference/filesystem-and-ipc.md) — every socket, bus name and request
- [The security model](../03-architecture/security-model.md) — why the checks are made this way
- [Boot and init](../03-architecture/boot-and-init.md) — how services start and stop
- [Packs and boxes](../03-architecture/packs-and-boxes.md) — what `kdos-packd` installs
- [KDOS's settings pages](kdos-settings.md) — the pages these daemons serve
- [Administration](../02-user-guide/administration.md#services) — running services

<!-- book-nav -->
---

*Part IV — Programs, chapter 26.* Previous: [25. kdos-appbox](kdos-appbox.md) · [Contents](../README.md) · Next: [27. kinstall](kinstall.md)
