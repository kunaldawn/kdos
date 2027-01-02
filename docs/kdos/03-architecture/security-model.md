# The security model

This chapter says who may do what on a KDOS machine, what enforces each rule, and what is not
protected at all. If you read one section, read the last one,
[What is not protected](#what-is-not-protected).

A *box* is a rootless container that runs an application, and a *pack* is the read-only image a box is
made from. Both are described in [Packs and boxes](packs-and-boxes.md).

## What this model is for

KDOS is a single-user workstation. The person who installs it makes one account, in the group `wheel`,
and `wheel` is trusted: its members are the administrator. The live medium has the account `kdos`,
uid 1000, in the same groups.

The design defends against four things:

- **Outside software misbehaving**: an application from another distribution, run in a box, doing what
  a desktop application has no reason to do.
- **A tampered artefact**: a package, an index, a system image or a pack that is not what it claims to
  be.
- **Privilege escalation** through the few programs that need privilege.
- **A catastrophic mistake** by an administrator, made through an interface that should not have
  allowed it.

It does not defend against the person at the keyboard, or against software running as that person.

Where a risky mechanism can be made unnecessary, KDOS removes it. It ships no setuid program of its
own, `locate` needs no setgid binary, and no KDOS daemon accepts a path from a client.

## setuid binaries

Eighteen programs are setuid root. None is KDOS's own:

| Binary | From | What it is for |
|---|---|---|
| `sudo` | sudo | Running a command as another user |
| `su` | shadow | Switching to another account |
| `passwd`, `chage`, `gpasswd`, `chfn`, `chsh`, `newgrp` | shadow | Account management |
| `newuidmap`, `newgidmap` | shadow | Mapping user ids into a rootless container. No boxed application starts without them |
| `pkexec`, `polkit-agent-helper-1` | polkit | polkit's privileged actions, and checking the password typed into its dialog |
| `ssh-keysign` | OpenSSH | Host-based authentication |
| `dbus-daemon-launch-helper` | dbus | Starting system-bus services. Owned `root:messagebus`, mode `4110` |
| `mount.nfs` | nfs-utils | Mounting an NFS share from `fstab` as an ordinary user |
| `unix_chkpwd` | pam | Checking your own password for a program that is not root. The lock screen needs it |
| `fusermount3` | fuse | Mounting userspace filesystems: kio-fuse, sshfs, gocryptfs, the document portal, `rclone mount`, `restic mount` |
| `crontab` | cronie | Writing your own crontab into `/var/spool/cron` |

To list those of a machine, run this. Use `sudo`, or it misses the directories you cannot read:

```sh
find / -xdev -perm -4000 -type f
```

One `chown` or one careless copy can drop a setuid bit, and nothing reports it. `kdos doctor` checks the
four that matter most (`unix_chkpwd`, `newuidmap`, `newgidmap` and `dbus-daemon-launch-helper`) and
prints the repair. It also checks that `/etc/subuid` and `/etc/subgid` exist, without which no rootless
box starts.

KDOS uses setuid bits and not file capabilities because the package archive does not keep a file
capability.

### Programs that are deliberately not setuid

| Program | What happens instead |
|---|---|
| `mount`, `umount` | `udisksd` mounts removable media and asks polkit |
| `ping` | `/etc/sysctl.conf` lets every user open the socket it needs. `arping` needs root |
| `dumpcap`, `bandwhich`, `trippy`, `sniffnet` | Run them as root, or grant the capability yourself. Until then Wireshark's menu entry lists no interfaces; it still opens a saved capture |
| `bwrap` | It uses an unprivileged user namespace |
| `chrome-sandbox` | Not built. Chromium and QtWebEngine use user namespaces |
| `ksu` | Deleted. Use `sudo` |
| `pppd`, `qemu-bridge-helper` | Only root runs them |
| `spice-client-glib-usb-acl-helper` | Not built. USB redirection reaches only devices you can already open |
| LinuxCNC's `rtapi_app` | LinuxCNC runs without real-time priority, as its simulator |
| `kwrited` | The bit is removed, because its login records go nowhere on musl |

### No setgid binaries, and a per-user locate index

No recipe installs a setgid binary. Check with the same `find` and `-perm -2000`.

Upstream's `plocate` is setgid, over one database that names every file on the machine. On KDOS each
user has an index of their own home instead, so it can hold only what its owner can already list:

| Piece | Where |
|---|---|
| The builder | `/usr/local/bin/kdos-updatedb` |
| The index | `${XDG_CACHE_HOME:-$HOME/.cache}/kdos/plocate.db` |
| The schedule | `~/.config/kdos/timers.d/20-updatedb.timer` |
| How `locate` finds it | `$LOCATE_PATH`, from `/etc/profile.d/40-plocate.sh` |

## The login stacks

Every login is checked through PAM, by a stack in `/etc/pam.d`:

| Stack | Used by | What it does |
|---|---|---|
| `system-auth`, `system-account`, `system-password`, `system-session` | The others | `pam_unix` and `pam_limits`. New passwords are hashed with SHA-512 |
| `system-login` | Every login that starts a session | The four above, then `pam_turnstile` and `pam_elogind` |
| `login` | Console and serial logins | Three seconds' wait after a failure; `/etc/nologin` refuses everyone but root |
| `sudo` | `sudo` | A fingerprint if one is enrolled, otherwise the password |
| `sddm` | A password at the login screen | `system-login`, and opens the wallet |
| `sddm-autologin` | The automatic login | No password. Refuses every account below uid 1000 except `plasma-setup`, the first-boot wizard's |
| `sddm-greeter` | The login screen itself, as `sddm` | Starts its own small session |
| `kde`, `kde-fingerprint` | The lock screen | The password; a fingerprint only if you turn it on in the lock screen's settings |
| `turnstiled` | Your user services | The `audio` group's limits, and an elogind session |
| `other` | Any service with no stack | Refuses everything, and logs it |

`su` is the exception. It checks `/etc/shadow` itself and uses no PAM, so a `su` shell gets no session,
no resource limits and no delay after a wrong password.

No stack uses a security key. To add one, see
[A security key for sudo](../02-user-guide/administration.md#a-security-key-for-sudo).

**Resource limits** come from `/etc/security/limits.d` at each login:

| File | Gives |
|---|---|
| `25-pw-rlimits.conf` | The `audio` group: real-time priority 95, nice −19, 4 MiB of locked memory, for PipeWire |
| `30-kdos.conf` | Every login: real-time priority 1, for KWin, and up to 524288 open files. A program still starts with 1024 and raises its own limit |
| `30-sddm.conf` | The login screen: real-time priority 1 |

### How a password is checked

`pam_unix` reads `/etc/shadow` directly in a program that runs as root. In one that runs as you, such
as the lock screen, it calls `unix_chkpwd`, which checks only your own password. Without that program's
setuid bit the lock screen refuses every password, and you can leave the session only from another
console.

An account with an empty password logs in, and unlocks the screen, with an empty field. No account on
the image has one. On the live medium both `kdos` and `root` have the password `kdos`.

**Automatic login.** The installer offers it only for a machine with one account and an encrypted root.
By default such a session starts behind the lock screen. The setting is a `kscreenlockerrc` in
`/etc/kdos/autologin-xdg`, which only an automatic login reads.

**The wallet** opens with the password you type at the login screen. After an automatic or a console
login it asks for its own password the first time something needs it. Unlocking the screen never
opens it. The live medium has the wallet turned off.

### The mode of `/etc/shadow`

`/etc/shadow` must be mode 0600 and root's, or every account can read the password hashes. Git cannot
record that mode, so the build sets it, in the `FSMODES` table of
`script/phases/10_bootstrap/000_file_system.sh`. The same table makes `/etc/polkit-1/rules.d` and
`/etc/udev/rules.d` root's. Add a path there when it needs a mode narrower than 644 or a fixed owner.
Anyone who could write a polkit or udev rule could become root. `testing/preflight.sh` checks the built
tree.

## System accounts

Each daemon that gives up root becomes an account of its own. None of them can log in: each has the
shell `/sbin/nologin` and the password `!`.

| Account | uid:gid | Used by |
|---|---|---|
| `dhcpcd` | 999:999 | `dhcpcd`'s child processes |
| `messagebus` | 997:997 | The system bus |
| `sshd` | 996:996 | `sshd`'s privilege separation |
| `tss` | 993:993 | The TPM's device files |
| `nobody` | 99:99 | `kiwix-serve`, `llama-server`, `kdos-mdnsd` once its port is bound |
| `sddm` | 64:64 | The login screen |
| `utmp` | 14:14 | `utmpd` and `wtmpd`, the [login records](boot-and-init.md#login-records) |
| `lp` | 10:10 | CUPS |

A port can create more from its `postinstall.sh`. Each of those has a number fixed in
[`ports/accounts`](../05-developer/build-system.md#account-numbers), the same in every release, because
an update keeps the machine's files and a number that moved would hand one account's files to another.

If you add an account or a group:

- Give every id a line in both `/etc/passwd` and `/etc/group`. Otherwise another port's `groupadd -r` can
  take the number.
- Create every group a udev rule names. A rule with an unknown group grants nothing.
- Let no upstream install step create one. `testing/accountcheck.py` stops the image for an account
  that nothing records, or a system account that can log in.

An update never brings back an account you removed. In particular it does not bring back the live
account `kdos`, whose password is published.

### The groups of the desktop account

The desktop account is in `wheel`, `lpadmin`, `audio`, `video`, `render`, `input`, `kvm`, `cdrom`,
`dialout`, `tty` and `users`. An account without administrator rights is not in `wheel`, which also
keeps it from `sudo`, the polkit grants and the daemons' settings. Every account made later joins
`audio`, for PipeWire's limits.

- No account is in `tss`, so run the `tpm2_*` tools with `sudo`.
- Put an account in `sambashare` to let it share folders from Dolphin.
- The group `libvirt` has no member. Its members manage virtual machines with no password.
- You need no group for the screen, the input devices or a removable drive: elogind gives them to
  whoever is at the machine. That includes `/dev/uinput`; see
  [known gaps](../06-reference/known-gaps.md#any-program-of-the-user-at-the-desk-can-create-a-keyboard).
- In a VirtualBox guest, every account can open `/dev/vboxuser`, as with VirtualBox's own installer.

## Root daemons

Six KDOS daemons run as root. What each one does, and its commands, are in
[The daemons](../04-programs/daemons.md). This table says who may ask it for something:

| Daemon | Answers on | Admits |
|---|---|---|
| `kdos-powerd`: the firewall, the accent before login, the splash, file sharing | `/run/kdos-powerd.sock` | Anyone: `ping`, `firewall list`, `firewall knocks`. Root and `wheel`: changes, with no prompt. Anyone else: what polkit answers without a prompt, so the person at the machine may set the accent and the splash but not open a port |
| | `io.kdos.Power1` | polkit. The firewall: an administrator's password, and only at the machine. The accent, the splash, starting Samba: yes at the machine |
| `kdos-energyd`: energy by application | `/run/kdos-energyd.sock` | Root and `wheel` |
| `kdos-oomd`: kills a process when memory runs out | `/run/kdos-oomd.sock` | Root, `wheel` and whoever is at the machine; `ping` and `status` only |
| `kdos-packd`: mounts and installs packs | `/run/kdos-packd.sock` | Root and `wheel` |
| `kdos-settingsd`: the machine's name, clock, language, keyboard, encrypted DNS | `org.freedesktop.hostname1`, `timedate1`, `locale1`, `io.kdos.Dns1` | polkit. Time zone and network time: yes at the machine. The rest: an administrator's password |
| `kdos-sysupdated`: updates and the system slots | `org.freedesktop.sysupdate1`, `io.kdos.Slots1` | polkit. Checking for an update and confirming a boot: yes at the machine. Every change: an administrator's password, asked each time for a version you picked by hand |

Every socket is mode 0666, and that is deliberate. The daemon asks the kernel who is connecting, which a
client cannot forge, and answers `err not permitted` to anyone it does not admit. To see how
`kdos-powerd` would treat an account:

```sh
kdos-powerd --explain <user>
```

A client never names a path. It names a service, an accent or a splash from a list inside the daemon.
The one exception is installing a pack, where the client gives a file name, with no slash, in
`/var/lib/kdos/packs/staging`.

The daemons also refuse these:

- `kdos-packd` refuses a pack whose hash or signature fails, and replacing or removing a pack a running
  box uses. It follows no link inside a home.
- `kdos-settingsd` refuses a value that does not parse, before anyone is asked for a password.
- `kdos-sysupdated` refuses to write the other slot while the running system is itself on trial.
- `kdos-energyd` never gives out the raw energy counter, which could be used to recover cryptographic
  keys. It samples every ten seconds, and no client can change that.

`kdos-mdnsd` is root only until it has bound UDP `127.0.0.1:5380`, and then becomes `nobody`.

## The firewall

The firewall is nftables. It drops connections that start from outside, apart from a short list, and
lets everything out. `/etc/init.d/25_nftables.sh` loads `/etc/nftables.conf` at boot.

| Chain | Policy | Accepted |
|---|---|---|
| `input` | drop | Replies; loopback; ping and the ICMP errors networking needs; mDNS (UDP 5353); NetBIOS answers (UDP 137 to 137) and WS-Discovery answers (UDP from 3702, from private and link-local addresses), for Dolphin's network view; `kdos share` (UDP 9999, TCP 9009 to 9013, from private and link-local addresses); DHCPv6 replies (UDP 546); DNS and DHCP from `10.42.0.0/16`, a hotspot's clients |
| `forward` | drop | Replies, and anything to or from `10.42.0.0/16` |
| `output` | accept | Everything |

The script checks the rules before it applies them. If they do not pass, it reports `[FAIL]` and keeps
what was running; at boot it leaves out your drop-in files, and as a last resort loads a minimal ruleset
that lets nothing new in.

### Opening a service

```sh
kdos-power firewall list          # anyone
kdos-power firewall ssh on        # root or wheel
```

You open a service by name, never by port number. The names are `ssh`, `http`, `https`, `ipp`, `smb`,
`kiwix`, `mqtt`, `xmpp`, `nfs`, `babel`, `nut`, `snmp`, `mumble`, `caldav`, `mail`, `irc`, `dlna`,
`tryton`, `caddy`, `mosh`, `syncthing`, `kdeconnect`, `vnc` (TCP 5900), `rdp` (TCP 3389) and `xonotic`.

`ssh` also switches the server: turning it on removes `/etc/service.disabled/sshd` and starts `sshd`, and
turning it off stops it again. System Settings'
[Firewall](../04-programs/kdos-settings.md#firewall) page does the same as the command. When another machine
tries to reach one of a few desktop programs you have running, a notification
[asks whether to open its service](../04-programs/kdos-settings.md#allow-on-this-network).

### Drop-in files

Every `*.nft` file in `/etc/nftables.d/` is loaded after the table:

- `40-podman.nft` and `40-libvirt.nft` let containers and virtual machines reach the network.
- `50-kdos-services.nft` holds the services you opened. `kdos-powerd` rewrites it whole at each change,
  so **a rule you add to it by hand is lost**. Put your own rules in another file there.

### File sharing and the `smb` name

Two things control Samba. The server, `smbd`, starts at boot once the `sambashare` group has a member or
a share exists. The firewall's `smb` name is yours to open, and until you do, TCP 445 is closed whether
`smbd` runs or not.

## polkit and the authentication agent

Daemons ask polkit whether you may do something, and polkit shows the password dialog. Each action has
three default answers, and polkit picks one by where you are:

| Caller | Answer read |
|---|---|
| The person at the machine, in the session on the screen | `allow_active` |
| A local session you switched away from | `allow_inactive` |
| Anything else: an SSH login, a cron job, a daemon | `allow_any` |

An answer is yes, no, or a password. `auth_admin` takes the password of a member of `wheel`, and an
answer ending in `_keep` is remembered for a few minutes. Away from a graphical session there is no
dialog, so a request that needs a password is refused. In a terminal, run `pkttyagent` to be asked there.

The `polkit` port carries `turnstile-session.patch`. It makes polkit treat a program started by your
session bus as yours; without it, Plasma's Shut Down would be refused.

### Who asks polkit

elogind, NetworkManager, ModemManager, `udisksd`, AccountsService, the KDOS daemons, `bolt`, `fwupd`,
`upower`, `fprintd`, `pcscd` and `libvirtd` ask it directly. Plasma's own helpers, such as Kate's for
saving a file as root, ask through KAuth. GParted, the installer, Discover's port helpers and
`kdos-migrate-helper` run as root through `pkexec`.

Without a password, the person at the machine can mount a removable drive, join Wi-Fi, start a hotspot,
suspend, power off, and change the brightness, the time zone and the accent. Two helpers need a word:

- **`kdos-migrate-helper`** opens a Windows volume for
  [Move from Windows](../04-programs/plasma-shell.md#move-from-windows), under `io.kdos.migrate.open`. It
  asks for an administrator's password at the machine and refuses anywhere else, because such a volume
  holds every Windows account's files. It mounts the volume read-only, with `nosuid`, `nodev`, `noexec` and
  `nosymfollow`, and reads a BitLocker key from its standard input, never from its arguments.
- **Smb4K's mount helper** mounts a Windows or Samba share with no password for the person at the
  machine, and refuses a remote login. It mounts only below `/run/smb4k/<user>/`, with `nosuid,nodev`.

### What `50-kdos.rules` changes

`/etc/polkit-1/rules.d/50-kdos.rules` changes these defaults. A grant to `wheel` holds only at the
machine; over SSH the defaults apply, and you have `sudo`.

| Action | Answer | For |
|---|---|---|
| `org.freedesktop.NetworkManager.settings.modify.system` | Yes, for `wheel` | Editing and deleting a saved network, and showing its password |
| `org.freedesktop.udisks2.` `filesystem-mount-system`, `filesystem-unmount-others`, `filesystem-take-ownership`, `encrypted-unlock-system`, `encrypted-lock-others`, `eject-media-system`, `loop-delete-others`, `open-device`, `open-device-system`, `modify-device-system` | Yes, for `wheel` | Mounting, unlocking, formatting and partitioning an internal disk, and writing an image to a raw device |
| `com.feralinteractive.GameMode.` `governor-helper`, `cpu-helper`, `procsys-helper` | Yes, for `wheel` | GameMode tuning the processor while a game runs. `gpu-helper` stays refused |
| `org.gnome.gparted`, `org.kde.k3b.updatepermissions`, `org.kde.ktexteditor6.katetextbuffer.savefile`, `org.libvirt.unix.manage`, `net.nokyan.Resources.kill` | An administrator's password, kept, for `wheel` | GParted, K3b, Kate saving a root-owned file, virt-manager, ending another user's process |
| `org.freedesktop.fwupd.update-internal`, `org.freedesktop.bolt.enroll`, `authorize` and `manage`, `org.gtk.vfs.file-operations`, `file-operations-helper` | An administrator's password, kept, for anyone at the machine | Unsigned system firmware, a Thunderbolt device, `admin://` in a GTK file manager |
| `local.kcron.crontab.save` | No | The system crontab, which `crond` does not read |
| `org.kde.powerdevil.chargethresholdhelper.setthreshold`, `setconservationmode` | No | Battery charge limits, which are TLP's |

Changing the storage layout under a running system and running an arbitrary command with `pkexec` keep
their defaults, and so ask for a password. Firmware signed by the LVFS installs without one for anyone at
the machine: that is fwupd's default.

Two more rules files exist. plasma-setup's lets only the first-boot wizard's account set up the machine.
On the live medium, `49-kdos-installer-live.rules` lets the live session run the installer, KDE Partition
Manager and `kdos persist create` without a password, since that password is published. The installer does
not copy the file.

### Why `settings.modify.system` is granted

It lets an administrator at the machine forget a network, or show a saved Wi-Fi password, without typing
theirs. It gives nothing new: `sudo cat` prints the same files under `/etc/NetworkManager`.

### How polkit and ModemManager are started

`/etc/init.d/41_polkitd.sh` and `/etc/init.d/42_modemmanager.sh` start them, not the bus. Starting a
system service from the bus needs the setuid `dbus-daemon-launch-helper`, and if its group or mode is
wrong, every call is refused and the only trace is `Spawn.ExecFailed` in the log.

**A daemon that [`ksvc`](../06-reference/glossary.md#ksvc) runs must not be startable from the bus as
well.** Otherwise the bus can start a second copy first, and the supervised one restarts for ever without
getting its name. Delete the activation file from such a port. Each of these daemons' scripts waits, for
at most ten seconds, until the daemon owns its name; rcS waits for TLP's at the end of the boot instead.

These are still started by the bus, and so depend on the helper: `wpa_supplicant`, `fprintd`, `fwupd`,
`boltd`, `upower`, `udisksd`, `geoclue`, the KAuth helpers and NetworkManager's dispatcher.

### What polkit logs

Very little. polkitd records no allow or deny decision. Its own messages are in `/var/log/auth.log`. To
record a decision, call `polkit.log()` from a rule of your own; the line goes to the same file.

## Containers

A box is rootless: podman runs as you, and the program in the box runs as you too. Being a non-root user
inside the box is not a boundary. What a box may reach is set by its profile,
`~/.config/kdos/boxes/<name>.conf`, and applied when the box is made. `kdos-box profile <name>` prints
what enforces each key, and says so where nothing does.

| Key | Default | What the private value does |
|---|---|---|
| `home` | Shared: your whole home, and every stick and disk under `/run/media` | A home of the box's own. A pack box or a store box also loses `/run/media`; a development box keeps it |
| `network` | `host` | `private`: a network of its own. `none`: no network |
| `ipc` | Shared | Its own shared memory and message queues |
| `processes` | Private for a pack or store box, shared for a development box | Its own process list |
| `devices` | The host's `/dev` and `/sys` | No host `/dev`. `gpu = yes` puts the graphics card back |
| `wayland`, `audio`, `x11` | `yes` | `no` keeps that socket out of a pack box or a store box |
| `memory`, `cpus`, `pids` | Unlimited | A limit the kernel enforces |
| `grant` | None | See [Granting a box past the allowlist](#granting-a-box-past-the-allowlist) |

Every key is in [kdos-appbox](../04-programs/kdos-appbox.md).

**The runtime directory.** A pack box or a store box sees a private directory as its
`/run/user/<uid>`. It holds the box's own Wayland sockets, its filtered bus, the audio sockets, the
accessibility bus while you use assistive technology, and an X11 cookie unless the box has `x11 = no`. The
session's own Wayland socket and bus are never in it. A box made from somebody else's image shares the
session's directory and reaches all of it, whatever its keys say. It also sees the host's whole file system
under `/run/host`.

**The session bus.** A box gets a filtered bus. It can use the portals, notifications, the tray, media
controls and its own application's name. Every other name is hidden, among them KWin, which can take a
screenshot for any caller, plasmashell, the clipboard and the password store. `grant = secrets` opens the
password store.

**How firmly a box is held** is recorded when it starts and drawn in its title bars:

| State | When | Badge |
|---|---|---|
| Confined | The tag, the private directory and the filtered bus all held, and it was given no X11 display | A solid box |
| Tagged | KWin tags its windows, but it can reach the session's directory, an unfiltered bus or an X11 display | A dashed box |

A launch that could not be tagged is refused.

**Resource limits** hold only for a box started in a login that you own, and a box with a limit does not
start from root's. When memory runs out, `kdos-oomd` prefers a box that is over its `memory` limit.

**Images.** A pulled image is not verified: `/etc/containers/policy.json` is upstream's default, which
checks no signature. You trust the registry and the connection to it. No SELinux or AppArmor policy
applies to a box.

**Flatpaks** have a sandbox of their own, made by `bwrap`. flatpak has no root daemon, no polkit action
and no setuid program here. Each account installs its own under `~/.local/share/flatpak`. Only root, with
`sudo flatpak`, installs one for everybody, in `/var/lib/flatpak`. No remote is configured until you add
one. KWin refuses a Flatpak what it refuses a box, and no `grant` applies to it.

**A Flatpak that has sound can record the microphone without asking.** The camera goes through a portal
that asks. To deny the microphone, take the sound socket away, which silences the application too:

```sh
flatpak override --user --nosocket=pulseaudio <id>
```

## Sandboxed clients

KWin draws every window and delivers all input, so a program that can use all of KWin can read and drive
the whole desktop. A boxed program reaches KWin through a socket of its own, which
[`kdos-boxsock`](../04-programs/daemons.md#kdos-boxsock) makes and KWin tags with the box's name. The
program can neither see nor forge the tag.

KWin refuses a tagged program the interfaces that reach past its own windows:

- the list of windows, and acting on them
- emulated keys and pointer
- recording the screen, and reading every clipboard
- panels and overlays, and placing a window anywhere
- the lock-screen overlay
- changing or turning off the displays
- the keyboard state, screen edges and virtual desktops
- making tags of its own

It keeps everything its own windows need, text input and the ordinary clipboard included. A boxed screen
recorder therefore has to ask [the ScreenCast portal](session.md#screen-capture-and-the-clipboard), and
the portal asks you.

A program with no tag is offered all of it, and every program on the host is one. So is anything in a box
that can reach the session's own Wayland socket, which is why such a box is at most *tagged*.

### Granting a box past the allowlist

The `grant` key gives one box back something KWin refuses boxes:

```ini
grant = screencast, data-control
```

| Grant | What it puts at risk |
|---|---|
| `window-list` | The title of every window, and closing, moving and raising any of them |
| `fake-input` | Typing and clicking into every other window |
| `screencast` | Recording any screen or window without being asked |
| `data-control` | Reading and setting the clipboard at any time, copied passwords included |
| `layer-shell` | Drawing over everything, a fake login prompt included |
| `output-management` | Changing or turning off the displays |
| `dpms` | Turning the displays off |
| `plasma-shell` | Placing a window anywhere, over or under the panel |
| `input-method` | Nothing: KWin offers that only to its own input method |
| `secrets` | Every secret in the unlocked wallet |

A name not in the table grants nothing. A change reaches the programs the box starts next, never one
already running. The lock-screen overlay and the making of tags are never granted. A pack box or a store
box sees the profile directory read-only, so it cannot grant itself anything.

## The kernel

The configuration is `kdos.config` in the `linux` port. Six settings are there to remove a way in. The
build fails if a later kernel stops honouring one:

| Setting | Value | What it stops |
|---|---|---|
| `CONFIG_X86_X32_ABI` | off | A second way into every system call, which nothing here uses |
| `CONFIG_UEVENT_HELPER` | off | A program the kernel runs as root for every device event |
| `CONFIG_PM_AUTOSLEEP` | off | The kernel suspending by itself |
| `CONFIG_LDISC_AUTOLOAD` | off | Any user loading a line-discipline module from a terminal |
| `CONFIG_PROC_MEM_FORCE_PTRACE` | on | Writing to another process's read-only memory without attaching to it as a debugger |
| `CONFIG_BUG_ON_DATA_CORRUPTION` | on | Running on after the kernel finds its own memory corrupted |

`/etc/sysctl.conf` closes more. It protects links, FIFOs and files in shared directories such as `/tmp`
(`fs.protected_*`), ignores ICMP redirects, sends none, drops packets whose source has no route back
(`rp_filter` 2, which VPNs and the hotspot still pass), and hides kernel addresses from ordinary users
(`kernel.kptr_restrict`).

Only root can read the kernel log, so use `sudo dmesg`. `/var/log/kern.log` and `/var/log/messages` are
readable by root and `wheel`.

### Security modules

`cat /sys/kernel/security/lsm` prints the ones that run: `capability,landlock,lockdown,yama`.

| Module | What it does here |
|---|---|
| Landlock | Lets a program limit its own files and network. [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox) uses it, and only when you ask |
| Lockdown | Nothing, until root writes `integrity` or `confidentiality` to `/sys/kernel/security/lockdown`, or a `lockdown=` boot option names one |
| Yama | A process may trace only its own children. `gdb -p` and `strace -p` on another process need root, or start the program under the tracer |

SELinux, AppArmor and several others are compiled in, and none of them runs.

### Module signing

Every kernel module is signed when the kernel is built, but the signature is not enforced. Root can load a
module that is unsigned or signed by another key. The kernel then marks itself tainted and logs
`module verification failed`.

The key is `build/keys/linux-module-signing.pem` on the machine that builds KDOS. The first kernel build
makes it and later ones reuse it. `make clean` keeps it, and git ignores it. If you lose it, the next
kernel gets a new one. A kernel built by `kdos update apply` on an installed machine uses a key made for
that build alone.

## Mount options

| Mounted | Options |
|---|---|
| Application packs | `ro,nosuid,nodev` |
| Data packs | `ro,nosuid,nodev,noexec` |
| Removable media | Always `nosuid,nodev`, among udisks's other options |
| Shares Smb4K mounts | `nosuid,nodev` |
| `/tmp` | tmpfs, `mode=1777,nosuid,nodev` |
| `/run` | tmpfs, `mode=0755,nosuid,nodev` |
| `/sys/kernel/tracing`, `/sys/kernel/debug`, `/sys/kernel/security` | `nosuid,nodev,noexec` |
| `/sys/fs/bpf` | `nosuid,nodev,noexec,mode=0700` |

`nosuid` is the one that matters: without it, a setuid program on a USB stick would make any user root.

## Signing and trust

A KDOS machine trusts the public keys in three directories. Each holds `.pub` files, and each is for one
purpose:

| Directory | Trusted for | Shipped with |
|---|---|---|
| `/etc/kdos/keys` | The release index, prebuilt packages and system images | `kdos-binhost.pub` and `kdos-release.pub`, the keys of whoever built the image |
| `/etc/kdos/keys/packs` | Application packs and their indexes | `kdos-packs.pub` |
| `/etc/kdos/keys/tree` | The ports tree `kdos update fetch` downloads | `kdos-release.pub` |

To trust a key, copy its `.pub` file in. To stop trusting it, delete the file. There is no revocation list
and no online check. A directory holds at most sixteen keys, read in name order, and a tool names each one
past that as not trusted.

**Put a key only in the directory for its purpose.** A pack-signing key in `/etc/kdos/keys` could also
sign packages for the host.

To trust packages from a build machine of your own:

```sh
kpkg keygen builder                    # on the machine that builds
sudo cp builder.pub /etc/kdos/keys/    # on every machine that should trust it
```

`builder.key` is the secret half and stays where it was made. `kpkg` and `kdos-pack` refuse to sign with a
secret key that other users can read. For packs, use `kdos-pack keygen` and `/etc/kdos/keys/packs`.
Nothing KDOS builds is signed with `kdos-packs.pub`'s secret half; delete that file if you want only your
own.

An image built without the keys ships those directories empty. It then takes no prebuilt package, no
system image and no fetched tree until you copy a key in. If you delete the keys in `/etc/kdos/keys`, the
machine can still update by building from source. To follow a tree you publish yourself, replace the key
in `tree/`. How each thing is signed is in [Packaging](packaging.md#signing).

### Signed updates

Everything is checked before it is used:

| What | The signature | What is checked against it |
|---|---|---|
| The release index, `kdos-update.idx` | `/etc/kdos/keys` | The size and SHA-256 of every file it names |
| A system image | `kdos-image.manifest`, `/etc/kdos/keys` | Every file written into the slot |
| Prebuilt packages | `PACKAGES`, `/etc/kdos/keys` | Every package |
| The ports tree, for building from source | `/etc/kdos/keys/tree` | Every source, by the `sha256` in its recipe |

A file that does not match is thrown away. An index for another release is refused, and so is a tree or an
image older than what you run, so nobody can replay an old release. Downloads use HTTPS or a local file,
and follow no redirect to plain HTTP. See [Packaging](packaging.md#updating-a-machine).

### Software a person installs

`kdos update install` has two routes, and they ask for different trust:

| Route | What you trust | Discover asks for |
|---|---|---|
| Prebuilt | The signed index, which holds each package's hash | An administrator's password, kept for a few minutes (`io.kdos.ports.install`) |
| Built here | The signed ports tree. **Each recipe runs as root** and can do anything root can | An administrator's password every time (`io.kdos.ports.build`) |

Removing a program asks under `io.kdos.ports.remove`. Neither grant covers another step, because the
programs and the verbs are named apart. The route a terminal takes by default is `install =` in
`/etc/kdos/update.conf`.

### TLS trust anchors

The certificate authorities for HTTPS are a separate matter from the keys above.

| File | What it is |
|---|---|
| `/usr/share/ca-certificates/mozilla.pem` | Mozilla's list, from the `ca-certificates` port |
| `/etc/ca-certificates/trust-source/anchors/` | Your own |
| `/etc/ssl/cert.pem` | Generated: both together. `/etc/ssl/certs/ca-certificates.crt` and `/etc/ssl/ca-bundle.crt` link to it |

To trust a certificate authority of your own, copy its certificate in and regenerate the file. It must be
in PEM form, the text one that begins `BEGIN CERTIFICATE`:

```sh
sudo cp root.crt /etc/ca-certificates/trust-source/anchors/
sudo update-ca-certificates
```

GnuTLS and NSS programs read the first two directly. OpenSSL programs and Python's `certifi` read the
generated file, so they need the second command. If one kind of program rejects every server while `curl`
works, GnuTLS has lost its list: check that the first two paths exist. Firefox, LibreWolf and Thunderbird
keep their own list, so add yours in their certificate settings. `caddy trust` does both steps for Caddy's
own authority.

GnuTLS also reads `/etc/gnutls/config`, a system-wide limit on protocols and ciphers, if you write one. The
image ships none.

### How an application is verified

A boxed application comes one of two ways:

| | Built by Discover from the catalogue | Imported, as a `.ktar` set or a pack |
|---|---|---|
| Comes from | Debian's archive or another registry, over the network | A file |
| Checked by | The archive's own signature, and nothing KDOS controls | `kdos-packd`, when it installs the pack |

`kdos-packd` checks an imported pack in this order:

1. If the set has an index signed by a key in `/etc/kdos/keys/packs`, the pack must match the hash in it.
2. Otherwise the pack must match its own recorded hash, and its own signature, if it has one, must verify.
   A signature that no key here can check is refused.
3. A pack with no signature is accepted, and logged as unsigned.

**An unsigned pack is protected against damage, not against tampering**: whoever changes it can rewrite its
hash. To sign one, use `kdos-pack sign <pack> <key>`. To sign a whole set, give `kdos app export` a key in
`KDOS_PACK_KEY`.

An AppImage is neither: see [below](#opening-an-appimage).

To refuse unsigned packs, add `export KDOS_REQUIRE_SIG=1` to `/etc/init.d/59_packd.sh`, above its
`supervise` line, and restart the daemon. This covers neither a pack used straight from an installation
medium nor an image pulled from a registry. `kdos-pack verify` reads the same variable from your own
environment.

### Opening an AppImage

**An AppImage is a stranger's program, and nobody has checked it.** KDOS checks no signature in it. The window
shows its SHA-256, and the install refuses a file whose hash has changed since.

- **It never runs on the host.** A double click opens a window that asks, and that is all.
- **Its name and picture are read in a sandbox** with no network, none of your files, nothing to write to, and
  limits on time and memory.
- **It is unpacked inside an image build** with no network, as an ordinary user.
- **Its box starts closed**: a home of its own, private devices and shared memory, and no grants. It does have
  the internet, X11, sound and the microphone.
- **It may not take the bus name** of the desktop, of KDOS, or of a program installed on the host. It can take
  the name of an application in another box.

## What is not protected

- **There is no mandatory access control.** A process running as you can do anything you can do.
- **There is no verified boot and no signed kernel.** Anyone with physical access can boot a changed kernel
  and take the machine over. A signed update protects what is written, not what is on the disk afterwards.
- **Module signatures are not enforced.** Root loads any module.
- **Anyone who can edit the boot command line gets a root shell**, with `rdinit=/bin/sh`. The single-user
  entry does ask for root's password, and with root locked, the installer's default, it opens no shell.
- **The live image has known passwords and logs in by itself.** `root` and `kdos` both have the password
  `kdos`, and a serial console on `ttyS0` is a root shell with none. The SSH server is off and its port is
  closed until you open `ssh`. An installed system does not carry these passwords: the installer asks for a
  new one, locks root by default and makes the serial console ask for a login.
- **An automatic login is a login nobody typed.** The disk passphrase is then what protects the session,
  with the lock screen after it by default.
- **Disk encryption protects a machine that is off.** It does nothing once the machine is running, and the
  key is a passphrase, not one sealed in the TPM.
- **A box is not a jail.** By default it shares your home, the disks under `/run/media`, your network,
  `/dev`, `/sys` and `/tmp`. A malicious application in it can read and destroy your files, and can write
  `~/.bashrc` or `~/.config/autostart` and so run outside every box at your next login. `home = private` is
  the key that stops this, except that a development box keeps `/run/media`.
- **A box from somebody else's image, or one given X11, reaches past its tag.** Its badge is dashed. The
  first also sees your home under `/run/host`, even with `home = private`.
- **A box is as privileged as its grants.** Nothing warns you when it uses one, and any native program of
  yours can change the profile that names them.
- **A native application is not sandboxed.** A browser or an office suite built as a port runs as you, and
  KWin offers it everything, screen recording and emulated input included. You can start one under
  [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox), which limits its files and TCP traffic but
  not its reach to KWin and the session bus.
- **The session bus trusts everything on it.** Any native program of yours can take a screenshot through
  KWin, load a script into it, and read every secret once the wallet is unlocked.
- **`wheel` is effectively root**, through `sudo` and through every daemon's socket.
- **An image pulled from a registry is unsigned**, and it is somebody else's.
- **An unsigned pack is accepted** unless you set `KDOS_REQUIRE_SIG`.
- **A recipe is trusted code.** A port built on your machine runs its `build.sh` as root, so the ports tree
  is the root of trust for everything on the host.
- **Updates are never installed by themselves, and there is no security-advisory service.** The machine
  checks once a day against what it last fetched, and Discover fetches the signed index when you open it, at
  most once an hour. A fix reaches you only in a release, and only the newest release gets fixes.
  `kdos cve` lists the known vulnerabilities in what you have. [`SECURITY.md`](../../../SECURITY.md) says
  how to report one privately.
- **Which process `kdos-oomd` kills among several large ones is not proved under real pressure.** It has
  been tried against recorded process tables, and against a single large process in a virtual machine.

## See also

- [How KDOS differs](../01-philosophy/how-kdos-differs.md#the-security-model) — this model beside the ones
  other distributions use
- [The session](session.md) — user services, the portals and what a box receives
- [KWin](../04-programs/kwin.md#boxes-at-the-compositor) — how the compositor tags and badges a box
- [Packaging](packaging.md) — signing, the package index and system images
- [Packs and boxes](packs-and-boxes.md) — the pack format and composition
- [kdos-appbox](../04-programs/kdos-appbox.md) — box profiles and the launch path
- [The daemons](../04-programs/daemons.md) — each root daemon's commands
- [Known gaps](../06-reference/known-gaps.md) — everything else that does not exist

<!-- book-nav -->
---

*Part III — Architecture, chapter 17.* Previous: [16. Packs and boxes](packs-and-boxes.md) · [Contents](../README.md) · Next: [18. The design language](design-language.md)
