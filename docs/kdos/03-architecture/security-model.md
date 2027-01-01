# The security model

This chapter describes who may do what on a KDOS machine, which mechanism enforces each rule, and
what is not protected at all. Read it if you administer a KDOS machine, review its security, or
change one of its privileged programs.

The chapter uses the vocabulary of [Architecture overview](overview.md). Two words come up
throughout. A *box* is a rootless container that runs an application, and a *pack* is the
read-only image a box is composed from. Both are defined in the
[glossary](../06-reference/glossary.md) and described in [Packs and boxes](packs-and-boxes.md).

The chapter runs in this order:

1. the threat model, which says what the design defends against;
2. the setuid binaries;
3. the login stacks and how a password is checked;
4. the system accounts;
5. the root daemons;
6. the firewall;
7. polkit;
8. the containers and KWin's filter for boxed clients;
9. the kernel;
10. mount options;
11. signing and trust.

The last section, [What is not protected](#what-is-not-protected), is part of the specification
and not a footnote. A model that lists only its defences gets relied on for things it does not do.
If you have time for one section, read that one.

## What this model is for

This section says what the security design is meant to stop, and what it leaves alone. Every later
section is one mechanism that serves these aims.

KDOS is a single-user workstation. The person who installs it makes one account, and that account
is in the `wheel` group. `wheel` is trusted: its members are the administrator. The live medium
(the ISO you boot before installing) has the account `kdos` (uid 1000, the number the system knows
the account by), in the same groups.

The design defends against four things:

- **Outside software misbehaving.** An application from another distribution, run in a box, doing
  what a desktop application has no reason to do.
- **A tampered artefact.** A package, an index, a system image or an application image that is not
  what it claims to be.
- **Privilege escalation** through the small number of programs that need privilege.
- **A catastrophic mistake** by a `wheel` user, made through an interface that should never have
  let it be expressed.

It does not defend against the person at the keyboard, or against software running as that
person.

One pattern recurs in what follows. Where a risky mechanism can be made unnecessary, KDOS removes
it and does not try to make it safe. KDOS ships no setuid program of its own, `locate` needs no
setgid binary, and no root daemon accepts a path.

## setuid binaries

A *setuid* binary is a program that runs as its owner, here root, whoever starts it. It is how an
ordinary user reaches one privileged operation, such as changing a password. A fault in such a
program is a fault with root's power, so the list is worth knowing. This section lists every one
the recipes produce, says which programs are kept off the list on purpose, and shows how to check
a machine.

The recipes in the ports tree (the build instructions for each package) produce eighteen
setuid-root binaries. None of them is KDOS's own:

| Binary | From | What it is for |
|---|---|---|
| `sudo` | sudo | Running a command as another user |
| `su` | shadow | Switching to another account. util-linux's `su` is not built (`--disable-su`), so shadow's is the only one |
| `passwd`, `chage`, `gpasswd`, `chfn`, `chsh`, `newgrp` | shadow | Account management |
| `newuidmap`, `newgidmap` | shadow | Writing a rootless container's user-namespace map |
| `pkexec`, `polkit-agent-helper-1` | polkit | polkit's privileged actions, and checking a password typed into the authentication agent |
| `ssh-keysign` | OpenSSH | Host-based authentication |
| `dbus-daemon-launch-helper` | dbus | System-bus activation. Owned `root:messagebus`, mode `4110`, so only the bus daemon can run it |
| `mount.nfs` | nfs-utils | Mounting an NFS share listed in `fstab` as an ordinary user |
| `unix_chkpwd` | pam | Lets `pam_unix` check a password for a caller that is not root. The lock screen depends on it (see [How a password is checked](#how-a-password-is-checked)) |
| `fusermount3` | fuse | Mounting a userspace filesystem from a session with no user namespace: kio-fuse, sshfs, gocryptfs, fuse-overlayfs, the document portal, `rclone mount`, and `restic mount` through the `fusermount` link beside it |
| `crontab` | cronie | Writing the caller's own crontab into `/var/spool/cron`, which is mode 0700 and root's; it drops back to the caller for everything else |

### Where the bits come from

Most of these bits come from the upstream `make install`, the install step of each program's own
build. ("Upstream" is the project that writes a program, as opposed to KDOS, which packages it.)
Three recipes set a bit themselves:

- `shadow` repeats the mode on `newuidmap` and `newgidmap`, so that a configure change cannot drop
  it.
- `pam` sets it on `unix_chkpwd`.
- `cronie` sets it on `crontab`, which its install leaves 0755.

The `dbus` port's `postinstall.sh` restores the helper's group and mode after the package manager
has installed it as `root:root`. shadow's `login` is not installed. The console's `login` is
util-linux's, which needs no setuid bit because `agetty` runs it as root.

`newuidmap` and `newgidmap` are the reason every boxed application starts. The container engine
(podman) runs them to write a process's user-namespace map, the table that says which user ids
inside the container stand for which outside it. The kernel allows that write only from a process
that already holds `CAP_SETUID`. Podman checks the binaries first. If they are not setuid, it exits
with status 125 and prints `should have setuid or have filecaps setuid`. Without those two bits no
boxed application starts.

### Programs that are deliberately not setuid

None of the programs below is setuid on KDOS. Each entry says why, or what does the job in its
place.

- util-linux's `mount` and `umount` (built `--disable-makeinstall-setuid`). Removable media are
  mounted by `udisksd`, which runs as root and asks polkit.
- `kwrited`, which upstream installs setuid root so that it can write its own utmp record (an
  entry in the list of who is logged in). The `kwrited` recipe clears the bit. Its terminal
  library writes the record with musl's `utmpx` functions, which record nothing, so the bit would
  buy a setuid-root program and no record. ([musl](../06-reference/glossary.md#musl) is the C
  library KDOS is built on.)
- `bwrap` (bubblewrap). It sandboxes through an unprivileged user namespace, which is how
  `xdg-desktop-portal` runs its validators.
- `ksu`, Kerberos's `su`. The `krb5` recipe deletes it. Accounts are local and privilege
  escalation is `sudo`, so it would be an entry point nobody uses and nobody audits. Kerberos is
  present for `kinit`, an ordinary program.
- `pppd`, which NetworkManager starts as root, and `qemu-bridge-helper`, which serves only root.
- `wireshark`'s `dumpcap`, `bandwhich`, `trippy` and `sniffnet`. Run them as root or grant the
  capability yourself. The Wireshark window started from the menu runs as you, so it lists no
  capture interfaces until one of those is done. It opens a saved capture either way.
- Chromium's `chrome-sandbox`, which the `chromium` recipe does not build. Chromium's renderer
  sandbox, and QtWebEngine's, is built on unprivileged user namespaces, which the kernel has
  (`CONFIG_USER_NS=y`). Turning user namespaces off would leave Chromium needing the setuid helper,
  which would then join the list above.
- `spice-client-glib-usb-acl-helper`, which `spice-gtk` is built without (`-Dpolkit=disabled`). USB
  redirection from a SPICE viewer reaches only the devices whose nodes you can already open.
- LinuxCNC's `rtapi_app` and `linuxcnc_module_helper`, whose bit the recipe removes. LinuxCNC
  therefore runs its threads without realtime priority, which is its simulator.
- `ping`, iputils', built with neither a setuid bit nor a file capability. `/etc/sysctl.conf` sets
  `net.ipv4.ping_group_range` to `0 2147483647`, so every user may open an ICMP datagram socket and
  no privilege is needed. `arping` sends raw packets and needs root.

### Checking a machine

The list above is derived from the recipes. The built image is the authority. This command prints
every setuid file on the root filesystem of a machine. Run it with `sudo` to include the
directories your own account cannot read:

```sh
find / -xdev -perm -4000 -type f
```

Losing a setuid bit is a silent failure. One `chown` or one archive copy without the right flag is
enough, and nothing reports it. `kdos doctor` checks the four that matter most: `unix_chkpwd`,
`newuidmap`, `newgidmap`, and `dbus-daemon-launch-helper` with its `messagebus` group. When one is
wrong it prints the repair: `chown root` and `chmod 4755` for the first three,
`chown root:messagebus` and `chmod 4110` for the bus helper. The same check confirms that
`/etc/subuid` and `/etc/subgid` exist, because without them no rootless box can map a user.

### Why mode bits and not file capabilities

A *file capability* is a finer tool than setuid: it gives a program named pieces of root's power
and not all of it. The kernel stores it as an *extended attribute*, a piece of metadata
attached to the file beside its mode and owner.

KDOS uses mode bits because of how a binary reaches the image. Every host binary arrives inside a
[kpkg](../06-reference/glossary.md#kpkg) package, and the package archive is a GNU-format tar
written without `--xattrs`. A mode bit survives that archive. A file capability, being an extended
attribute, does not. The later copies (the squashfs system image, the installer's `rsync -aHAX`,
and a pack built with `mkfs.erofs` as root) would all carry an extended attribute, but by then it
has already been lost.

The same reason applies to KWin. Upstream gives it `CAP_SYS_NICE` as a file capability. On KDOS it
gets its real-time priority from a resource limit instead (see
[The login stacks](#the-login-stacks)).

### No setgid binaries, and a per-user locate index

A *setgid* binary is the group version of setuid: it runs with the group it belongs to, whoever
starts it. No recipe installs one. util-linux is built `--disable-makeinstall-chown`, so `wall`
and `write` are not setgid `tty`. The games (`nethack`, `moon-buggy`, `bsd-games`) keep their
scores without a shared setgid directory. The check is the same `find` with `-perm -2000`.

`plocate` (the `locate` command, which finds files by name from an index built ahead of time) is
the one program whose upstream design depends on setgid. Upstream installs it setgid to a
`plocate` group, with one shared database in `/var/lib` at mode 0640. That database names every
path on the machine. The binary reads it on the caller's behalf and filters out, per result, any
path the caller could not have reached.

KDOS ships none of that. The recipe resets the binary to 0755 and removes `/var/lib/plocate`, and
there is no `plocate` group. Each user's index is built by that user, from their own home
directory, into their own cache:

| Piece | Where |
|---|---|
| The builder | `/usr/local/bin/kdos-updatedb`, which runs `/usr/sbin/updatedb --require-visibility no --prune-bind-mounts yes --database-root "$HOME" --output <index>` |
| The index | `${XDG_CACHE_HOME:-$HOME/.cache}/kdos/plocate.db` |
| The schedule | `~/.config/kdos/timers.d/20-updatedb.timer`, a row of the user's own `timers` service (seeded from `/etc/skel`; see [The session](session.md#the-users-services)) |
| How `locate` finds it | `$LOCATE_PATH`, exported by `/etc/profile.d/40-plocate.sh` |

An index built this way can contain only paths its owner could already list, so the visibility
check has nothing to guard. Two of the builder's flags need a word:

- `--require-visibility no` is required. With the check on, `updatedb` insists on the `plocate`
  group and writes nothing.
- `--prune-bind-mounts yes` keeps a bind-mounted tree from being indexed twice. A bind mount is a
  directory made to appear at a second place, such as a box's graft into the home directory.

The port carries one behavioural patch, `locate-path-replaces-default.patch`. Upstream searches
its compiled-in `/var/lib` database first and exits on the first database it cannot open. On a
machine with no shared database, every search would fail before reaching the user's own. With the
patch, a set and non-empty `$LOCATE_PATH` replaces the default and does not follow it.

## The login stacks

This section covers what happens when somebody logs in: which checks run, in which order, and for
which program. Read it when a login, an unlock or a `sudo` behaves in a way you did not expect.

*PAM* (Pluggable Authentication Modules) is the library a login program calls to check an account.
Each program has a *stack*: a file in `/etc/pam.d` that lists the modules to run, in order. Every
login on the machine is a PAM login. The stacks are where an account is checked, its resource
limits are set, and its session is registered. The shared stacks come from the `pam` port, and
each login program's own stack comes from that program's port.

`su` is the one program here that switches accounts without PAM. shadow is built
`--without-libpam`, so its `su` checks `/etc/shadow` (the file that holds the password hashes)
itself and has no stack in `/etc/pam.d`. A `su` shell therefore gets nothing of `system-session`
or `system-login`: no `limits.d` real-time or locked-memory settings, no elogind session and no
delay after a wrong password. Why shadow is built that way is in [its port's
note](../../../ports/core/auth/shadow/kfs.md).

The table lists every stack, the program that uses it, and what it does:

| Stack | Used by | What it does |
|---|---|---|
| `system-auth`, `system-account`, `system-password`, `system-session` | Everything below, and polkit's `polkit-1` | `pam_unix` (password hashes in `/etc/shadow`, SHA-512 for a new password; `nullok`, so an account with an empty password logs in with an empty field) and `pam_limits` |
| `system-login` | Every login that starts a session | The four above, then `pam_turnstile` and `pam_elogind`, in that order, both optional |
| `login` | util-linux's `login`, on tty2, the serial line and the fallback prompt on tty1 | `pam_faildelay` (three seconds after a failure) and `pam_nologin` (`/etc/nologin` refuses everyone but root), then `system-login` |
| `sudo` | `sudo` | `pam_fprintd` first, as `sufficient` and skipped where fprintd is not installed, so an enrolled finger on a fitted reader is accepted; a refused or absent finger falls through to the password in `system-auth`. Then `system-account`, `pam_env` and `system-session` |
| `sddm` | A password at the login screen | `system-login`, then `pam_kwallet5` in the auth and session phases |
| `sddm-autologin` | SDDM's automatic login | No password. Refuses every account below uid 1000 except `plasma-setup`, the first-boot wizard's, so a `kde_settings.conf` naming `root` or a service account starts nothing. Then `system-login`, `pam_env` with `/etc/security/sddm-autologin.conf`, and the session half of `pam_kwallet5` |
| `sddm-greeter` | The login screen itself, as the `sddm` account | `pam_permit` for auth, `pam_limits`, `pam_unix`, `pam_elogind`, and `pam_turnstile` as `required`: turnstile is the only thing that makes the greeter's runtime directory, and its KWin will not start without one |
| `kde`, `kde-fingerprint` | The lock screen | `system-auth`; `pam_fprintd` for a fingerprint, used only when it is turned on in the lock screen's settings |
| `turnstiled` | The session `turnstiled` opens for a user's services | turnstile's own: `pam_limits` and `pam_elogind`, so PipeWire gets the audio group's limits and elogind sees the session |
| `other` | Any PAM service with no file | Refuses everything and logs it (`pam_warn`, `pam_deny`) |

No stack names `pam_u2f`, the module for FIDO2 and U2F security keys. It is a port that is not on
the image. Adding it to a stack, `sudo`'s for one, is the administrator's choice; see
[A security key for sudo](../02-user-guide/administration.md#a-security-key-for-sudo).

`pam_turnstile` comes before `pam_elogind` in `system-login`, the order Chimera Linux uses.
[turnstile](../06-reference/glossary.md#turnstile) makes the runtime directory and exports it
before [elogind](../06-reference/glossary.md#elogind) registers the session. What the two do for a
session is in [The session](session.md#starting-a-session).

**Resource limits.** `pam_limits` reads `/etc/security/limits.d` at every login. Three files there
set real-time limits:

- PipeWire's `25-pw-rlimits.conf` gives the `audio` group real-time priority 95, nice −19 and
  4 MiB of locked memory, which PipeWire's threads need.
- KDOS's `30-kdos.conf` gives every login real-time priority 1, the lowest. That is what KWin asks
  for its input and frame-commit threads.
- SDDM's `30-sddm.conf` gives the same to the `sddm` account, for the login screen's KWin.

A group entry outranks `*` whatever the file order, so a member of `audio` keeps 95.

A real-time thread runs ahead of every normal task, so something has to stop a process at
priority 1 from starving the rest of the machine. That is the kernel's fair-class deadline server
(`/sys/kernel/debug/sched/fair_server`). It runs normal tasks for a share of every second on each
CPU, however busy that CPU's real-time threads are. The real-time throttle bounds nothing on this
kernel: `kernel.sched_rt_runtime_us` equals `kernel.sched_rt_period_us` (1000000).

### How a password is checked

The login screen, `login`, `sudo`, polkit's agent and the lock screen all check a password
through `pam_unix`. `su` is the exception: it has no PAM stack and, being setuid root, reads
`/etc/shadow` itself.

How `pam_unix` reads the password hash depends on who is running it:

- Inside a program that is root, it reads `/etc/shadow` directly.
- Inside a program that is the user, it calls the setuid `unix_chkpwd` instead. That helper checks
  only the calling user's own password, and it is the one privileged step. The lock screen is such
  a program: kscreenlocker runs it inside the session.

Without the helper's setuid bit, the lock screen refuses every password, and the session can be
left only from another console. kscreenlocker is built with the password service `kde` and the
fingerprint service `kde-fingerprint`. Smart-card, face and second-factor unlocking are built off.

An account with an empty password would unlock the lock screen with an empty field, because
`system-auth` carries `nullok`. No account on the image has one.

On the live medium the account is `kdos` with the password `kdos`, as is `root`. Its session is
SDDM's automatic login, so the password is never typed to reach the desktop. An empty field does
not unlock the live lock screen; `kdos` does. The live medium turns the timed lock off
(`/usr/share/kdos/xdg-live/kscreenlockerrc`), so its screen locks only when asked: Meta+L and the
lock on resume still lock it.

**An automatic login can start behind the lock screen.** `sddm-autologin` runs `pam_env` with
`/etc/security/sddm-autologin.conf`, which puts `/etc/kdos/autologin-xdg` first in
`XDG_CONFIG_DIRS` (the list of directories a program searches for its configuration), ahead of
`/etc/xdg`. The session's own script then puts the live and virtual-machine overlays in front of
it where they apply (see [The session](session.md#the-environment-the-session-starts-with)), so a key the
directory shares with an overlay is the overlay's. The image ships no such directory, so on its
own the line changes nothing.

The installer creates the directory in one case: a single-account machine with an encrypted root
that asked for an automatic login. The directory then holds a `kscreenlockerrc` of
`[Daemon] LockOnStart=true`. The session comes up locked, and the lock screen is that machine's
login after the disk passphrase. The installer's "no password after the disk passphrase" answer
leaves the directory out.

The setting lives with the stack, and not in `/etc/xdg` or a home directory, because it belongs to
the automatic login and not to the account. A password login never reads the directory, so turning
the automatic login off later does not leave every password login locked as well.

**The wallet.** The wallet is the user's store of saved passwords. `pam_kwallet5`, from
kwallet-pam, opens it at login in two steps. In the auth phase it keeps the password typed at the
login screen. In the session phase it starts the user's secret store, `ksecretd`, with a hash of
that password, which unlocks the default wallet without a second prompt.

Nothing unlocks the wallet when there was no password to keep. After an automatic login, or a
login that was not a graphical one, the wallet asks for its own password the first time something
opens it. Unlocking the lock screen runs no session phase, so it never unlocks the wallet.

The live medium turns the wallet off (`/usr/share/kdos/xdg-live/kwalletrc`). Its automatic login
types no password to open a wallet with, and a wallet there would ask for a new password to guard
secrets gone at the next boot.

### The mode of `/etc/shadow`

`/etc/shadow` must be mode 0600, readable and writable by root alone, and the build has to set
that explicitly. A world-readable shadow file hands every password hash to every account and makes
`unix_chkpwd`'s setuid bit pointless.

The build cannot take the mode from the repository. Git records one permission bit (executable or
not), so a file under `fs/` cannot carry a mode narrower than 644, and the file-system build step
gives every non-executable file exactly that.

`script/phases/10_bootstrap/000_file_system.sh` therefore carries a table (the `FSMODES` block
near its end) of the paths whose mode or owner git cannot express:

| Path | Mode | Owner |
|---|---|---|
| `etc/shadow` | 600 | root |
| `etc/polkit-1/rules.d` | 755 | root |
| `etc/polkit-1/rules.d/50-kdos.rules` | 644 | root |
| `etc/udev/rules.d/` and everything under it | 644 (directories 755) | root |

A path in the table that is missing from the image is reported on standard error and skipped.

`testing/preflight.sh` checks the result on the built tree (`build/fs`), because the source tree
cannot express it. It accepts `/etc/shadow` at 600 or 640, and it requires the polkit and udev
rules and their directories to be owned by root.

The ownership matters because both daemons read every rule they find with no ownership check. A
rules directory the desktop user could write would let that user grant themselves any polkit
action, or run any command as root on the next device event through a udev `RUN+=`.

## System accounts

A *system account* is an account for a program, not for a person. A daemon (a program that runs
in the background) that starts as root and then gives up root's power needs an account to become.
This section lists those accounts, and the groups your own account belongs to.

Every daemon that drops privilege drops to an account of its own. None of these accounts can log
in: each has `/sbin/nologin` as its shell and `!` as its password. The image ships these in
`/etc/passwd`, `/etc/group` and `/etc/shadow`:

| Account | uid:gid | Used by |
|---|---|---|
| `dhcpcd` | 999:999 | `dhcpcd`'s privilege-separated children |
| `messagebus` | 997:997 | `dbus-daemon`, the system bus |
| `sshd` | 996:996 | `sshd`'s privilege separation |
| `tss` | 993:993 | The TPM: tpm2-tss's udev rules give `/dev/tpm*` to the user and `/dev/tpmrm*` to the group |
| `lp` | 10:10 | CUPS |
| `utmp` | 14:14 | `utmpd` and `wtmpd`, which own `/run/utmps` and `/var/log/wtmp` ([Login records](boot-and-init.md#login-records)) |
| `sddm` | 64:64 | The login screen. Home `/var/lib/sddm`, which `kdos-dm` makes and hands to the account at every start. The id is fixed below 101 because `useradd -r` hands out ids from 999 downwards, and a fixed id in that range could be one a tree that already holds those accounts gave to somebody else |
| `nobody` | 99:99 | `kiwix-serve` and `llama-server`, which only read, `kdos-mdnsd` once it has bound its port, and anything that asks for an unprivileged account by that name |

The group `sambashare` (gid 65) has no member until somebody is put in it. It is the group Samba
lets publish a share of their own from Dolphin, and its first member is what makes `smbd` start at
boot.

### Accounts a port creates

More accounts are created when their port is installed. The port's `postinstall.sh` makes them
with `groupadd -r` and `useradd -r`: `polkitd`, `avahi`, `avahi-autoipd`, `clamav`, `geoclue`,
`gnuhealth`, `kolibri`, `libstoragemgmt`, `maddy`, `minidlna`, `mosquitto`, `mumble-server`,
`ngircd`, `nm-openconnect`, `nm-openvpn`, `nut`, `pcscd`, `postgres`, `prosody`, `radicale`,
`tcpdump`, `tor` and `usbmux`. `libwebsockets`' upstream install step would also add `lwsws` and
`lwsws-priv` to the root it is built in; its port's patch stops that, and the image's account gate
refuses any account the repository does not record.

`useradd -r` takes the next free id, which in the build depends on the order the ports were
installed. The image does not keep those ids: it gives every account the one
[`ports/accounts`](../05-developer/build-system.md#account-numbers) fixes, the same in every
release. An update keeps the machine's ids and the new root's files keep the image's, so an id
that moved would give an account's files to another account. The accounts of 0.2 keep the ids its
image shipped, and an account added since has a fixed id from 70 up, which `useradd -r`, handing
out 101 to 999, never gives to an account a machine makes itself.

A few of these do more than create one account:

- `lsmd`, the storage-management daemon, starts as root and runs every plugin that does not need
  root as `libstoragemgmt`.
- `nut` is also put in `dialout`, for a UPS on a serial line.
- `libvirt`'s hook creates the account `qemu`, whose primary group is the shipped `kvm`, so the
  guests `libvirtd` starts can open `/dev/kvm`. It also creates the group `libvirt`, which
  libvirt's own polkit rule admits and which has no member.
- `brltty`'s hook creates the group `brlapi` and adds the desktop account to it. That is the group
  brltty's own polkit rule admits to its braille display interface.
- `virtualbox-guest-additions`' hook creates the group `vboxsf` and adds the desktop account to
  it. `VBoxService` mounts a VirtualBox guest's shared folders for root and that group, mode 0770.
- `/etc/init.d/62_plasma-setup.sh` creates the system account `plasma-setup` with
  `useradd --system` on a machine installed for somebody else. The first-boot wizard runs as that
  account.

The file-system build step merges these files and does not overwrite them, so accounts a hook
added survive a rebuild of `fs/`. Where the repository and the image disagree about an entry, the
repository wins.

Four rules keep the tables consistent:

- Every id a shipped account uses has its own line in both `/etc/passwd` and `/etc/group`. A
  primary gid with no `/etc/group` line looks free to `groupadd -r`, which would hand it to another
  daemon's group.
- Every group a udev rule names must exist. eudev logs `specified group '<x>' unknown`,
  carries on with gid 0, and grants nothing. `testing/preflight.sh` checks the rules under `fs/`
  for this.
- Every account and group the image carries is one `fs/` or a port's hook creates, and no system
  account has a login shell or a usable password. An upstream install that runs `useradd` in the
  build chroot writes the image's own `/etc/passwd`, with `/bin/bash` as the shell, and no
  package records the account; `libwebsockets` carries a patch that stops its install doing so.
  `testing/accountcheck.py` checks every account, and a finding stops the image (see
  [accountcheck.py](../05-developer/testing.md#accountcheckpy)).
- An update never gives a machine back an account it removed. The live account `kdos` has a
  published password, and the installer renames it or, on an OEM install, removes it; an update
  that added it again would give anyone who knows that password a login at the owner's uid 1000.
  The update's carry leaves out every account a list of the running root names and the root lacks,
  and the slot image holds no `kdos`, since 0.2's carry reads no list (see
  [Account lists](packaging.md#account-lists)).

### The groups of the desktop account

The desktop account belongs to `wheel`, `lpadmin`, `audio`, `video`, `render`, `input`, `kvm`,
`cdrom`, `dialout`, `tty` and `users`. An account the installer makes for a non-administrator is
left out of `wheel`. That also leaves it out of `sudo`, the polkit grants and every root daemon's
configuration verbs. Neither is in `tss`, so the TPM is root's: run the `tpm2_*` tools under
`sudo`.

Every account made later joins `audio`, whichever tool makes it, because that group's members
carry PipeWire's real-time limits. Two settings see to it:

- `/etc/default/useradd` sets `GROUPS=audio`, which System Settings' Users page and Plasma Setup
  reach through `useradd`.
- AccountsService is patched to add an administrator's `wheel` after `useradd` and not with `-G`,
  which would replace that default.

The person at the machine needs no group for the display, the input devices or a removable drive.
elogind gives the active session access to the devices udev tags `uaccess`, and takes it away when
the session is switched away from. `/dev/uinput`, which creates input devices, is one of them, by
KDE Connect's udev rule; what that allows is in
[Known gaps](../06-reference/known-gaps.md#any-program-of-the-user-at-the-desk-can-create-a-keyboard).

One device is open to every account. In a VirtualBox guest, `virtualbox-guest-additions`' udev rule
gives `/dev/vboxuser`, the unprivileged side of the guest device, mode 0666, as VirtualBox's own
installer does, because each session's clipboard agent opens it. `/dev/vboxguest`, which
`VBoxService` opens, stays root's.

## Root daemons

KDOS has a small set of background programs of its own that run as root, because what they do
(the firewall, system updates, mounting packs) needs root. A desktop program that wants one of
those things done asks the daemon to do it. This section says who may ask each daemon, how the
daemon checks, and what it refuses.

Two ways of asking appear below. A *socket* is a file under `/run` that a program connects to when
it wants to talk to the daemon. The *system bus* is D-Bus, the message service desktop programs use
to call a daemon by a name such as `io.kdos.Power1`.

Six KDOS daemons run as root. Each is started by its own init script under
[`ksvc`](../06-reference/glossary.md#ksvc), the supervisor that restarts a daemon that exits, and
never by D-Bus activation (the bus starting a daemon the first time something calls its name):

| Daemon | Answers on | What it does |
|---|---|---|
| `kdos-powerd` | `/run/kdos-powerd.sock`, and `io.kdos.Power1` on the system bus | The firewall's named services, the accent everything drawn before a login wears, and the splash's motion |
| `kdos-energyd` | `/run/kdos-energyd.sock` | Per-application energy use |
| `kdos-oomd` | `/run/kdos-oomd.sock` | Kills a process under memory pressure, sparing the desktop |
| `kdos-packd` | `/run/kdos-packd.sock` | Mounts, verifies, installs and composes application packs |
| `kdos-settingsd` | `org.freedesktop.hostname1`, `timedate1` and `locale1`, and `io.kdos.Dns1`, on the system bus | The machine's name, clock, time zone, locale and keyboard, for System Settings and the first-boot wizard, and encrypted DNS |
| `kdos-sysupdated` | `org.freedesktop.sysupdate1` and `io.kdos.Slots1` on the system bus | System updates for Discover, the A/B slots for System Settings, and the boot confirmation |

The requests each daemon understands, its *verbs*, are in
[the daemons](../04-programs/daemons.md). Suspend, power-off and reboot are not among them. Those
are elogind's, and polkit decides who may ask.

One more KDOS daemon, `kdos-mdnsd`, is root only while it starts. It binds UDP `127.0.0.1:5380`
and drops to `nobody` before it reads a packet. It answers NetworkManager's dnsmasq for `.local`
names from Avahi. It accepts nothing from outside the machine, and nothing can ask it to change
anything.

### Who may talk to them

A socket is checked on who is connecting, not on its permissions. Every socket is mode 0666, so
anyone may connect. The daemon then asks the kernel for the connecting process's user id
(`SO_PEERCRED`, which the client cannot forge) and answers `err not permitted` to anyone it does
not admit. The file mode is left open on purpose: a mode that looked like the authorisation would
be a mode somebody eventually loosens.

A bus interface works differently. It asks polkit about the calling process, and polkit may prompt
for a password through the session's agent. polkit has
[its own section](#polkit-and-the-authentication-agent) below.

| Daemon | Admits |
|---|---|
| `kdos-powerd`, socket | Anyone: `ping`, `firewall list` and `firewall knocks`. Root and `wheel`: the changes (`firewall`, `accent`, `splash`) with no prompt. Anyone else: whatever polkit answers about the same action for that process, asked without a prompt, so the person at the machine may set the accent and the splash and nobody outside `wheel` may open a port |
| `kdos-powerd`, `io.kdos.Power1` | polkit for every caller: `io.kdos.firewall.set` is an administrator's password at the machine, kept for a few minutes, and no elsewhere; `io.kdos.accent.set` (the accent and the splash) and `io.kdos.filesharing.start` (starting Samba for shares that already exist) are yes at the machine and no elsewhere |
| `kdos-oomd` | Root, `wheel`, and any account elogind reports as `active` (in the foreground of a seat); its only verbs are `ping` and `status` |
| `kdos-energyd` | Root and `wheel` |
| `kdos-packd` | Root and `wheel` |
| `kdos-settingsd` | polkit, under systemd's own action ids and `io.kdos.dns.set`: setting the time zone and switching network time are yes at the machine (System Settings' Date & Time page authorises setting the clock before any change, so it asks for the password even for those); the hostname, the locale, the keyboard, encrypted DNS and setting the clock are an administrator's password, kept for a few minutes, everywhere |
| `kdos-sysupdated` | polkit: checking for an update is yes at the machine; installing one, trying the other slot, changing the update channel and changing how software is installed (`io.kdos.slots.install-route`, prebuilt or built here) are an administrator's password, kept for a few minutes; installing a version picked by hand asks every time; the boot confirmation (`io.kdos.slots.bless`) is yes for the active local session and no for anything else |

The socket test lives in one function, `kb_uid_allowed()` in `libkbase`, and no daemon keeps a
copy of it. It admits uid 0, refuses a uid with no passwd entry, and otherwise checks the account's
primary and supplementary groups. Several copies would be a rule tightened on one socket and left
loose on the others.

This command shows how `kdos-powerd`'s socket would treat an account:

```sh
kdos-powerd --explain <user>
```

It asks the same function the socket does, so its answer cannot drift from the daemon's.

`kdos-oomd` asks elogind whether an account is active through `libelogind`. It opens that library
the first time it is needed and does not link it. The daemon exists for the minute memory runs
out, so a session library that failed to load must cost the read tier and never the killer.

`kdos-energyd` answers only root and `wheel`, which leaves the energy sensors of System Monitor
empty for an account outside `wheel`. The daemon exists because the CPU energy counter
([RAPL](../06-reference/glossary.md#rapl)) is root-only: fine-grained unprivileged reads can
recover cryptographic keys through a side channel. The daemon is built so that it does not hand
that same fine-grained reading back out:

- What leaves the daemon is a per-application percentage accumulated over minutes.
- It samples every ten seconds, an interval compiled in and not configurable.
- The raw counter is never republished.
- A client cannot drive the interval towards a fine-grained one.
- There is no write path into the power interface at all.

### Clients never name a path

Every configuration verb takes a name from a list compiled into the daemon: a firewall service, an
accent, a splash motion. A daemon that accepted a path would let anyone it admits write wherever
root can.

Three things hold for `kdos-settingsd`:

- It checks every value before it asks polkit, so a bad value is refused without a password
  prompt.
- It writes only its own files: `/etc/hostname`, `/etc/machine-info`, `/etc/localtime`,
  `/etc/locale.conf`, `/etc/keymap`, `/etc/kdos/xkb.conf` and the few beside them.
- Every program it runs, such as `loadkeys`, is an argument vector (a list of separate arguments,
  with no shell to reinterpret them), because every argument came over a bus.

The one exception is installing a pack. The client gives a file name, not a path, in a staging
directory the daemon owns (`/var/lib/kdos/packs/staging`, mode 01777). The name must match
`[A-Za-z0-9._-]` and contain no slash. That directory is the single place an unprivileged download
may land, and the daemon publishes its location so clients do not derive it.

### What each daemon refuses

| Daemon | Refuses |
|---|---|
| `kdos-powerd` | Anything but `ping`, `firewall list`, `firewall knocks`, and three verbs whose argument is checked before use: `firewall` (a service name from a table compiled into the daemon, then `on` or `off`), `accent` (one of the eight colour schemes in `libkcolor`'s table), `splash` (`phosphor` or `modern`) |
| `kdos-packd` | Paths as arguments; a staged name outside `[A-Za-z0-9._-]`; a pack whose hash or signature fails; replacing or removing a pack that is composed into a running box; making, chowning, linking or unlinking anything in a home through a link the home holds (a box's layer and a box graft are walked one directory at a time from the home, and an ungraft follows no link below the home) |
| `kdos-oomd` | Any argument at all: killing is its own decision or it does not happen |
| `kdos-energyd` | Republishing the raw energy counter; a client-chosen sampling interval |
| `kdos-settingsd` | A hostname, zone, locale or keymap that does not parse, or an encrypted DNS service not in its list, before polkit is asked; switching network time on where there is no `chrony` |
| `kdos-sysupdated` | Writing the inactive slot while the running boot is itself a trial; any work of its own: it runs `kdos update apply` and answers only once the child has said `verified` or `refused` |

`kdos-boxsock` is not a root daemon. It is installed in `/usr/bin` and runs as the desktop user,
one process per box launcher. It binds the box's tagged Wayland socket in the box's private
runtime directory and holds that socket's security context open until KWin exits or the process is
killed; see [Sandboxed clients](#sandboxed-clients).

## The firewall

The firewall decides which network traffic from other machines may reach this one. As shipped, it
turns away connections that start from outside, apart from a short list, and lets everything out.
Read this section to learn what is open, how to open a service such as SSH, and where a rule of
your own belongs.

The firewall is nftables, the packet filter in the Linux kernel. `/etc/init.d/25_nftables.sh`
loads it at boot from `/etc/nftables.conf`.

The script checks the whole file with `nft -c` first and never applies one that fails the check. A
ruleset applied halfway would leave the input chain's drop policy in place with its accept rules
missing. What happens after a failed check depends on what is running:

- With a ruleset already running, the script keeps it.
- With none running because a stop removed it, as in `service restart nftables`, it puts back the
  table the stop removed, which the stop copied to `/run/nftables-stopped.nft`.
- With none running, as at boot, it loads the file without its drop-ins. If that fails too, it
  loads a minimal drop policy (established and related traffic, loopback, the necessary ICMP and
  ICMPv6, the DHCPv6 client). It does not leave the ruleset empty, because an empty ruleset would
  accept everything while sshd and every other listener start.

In each of these cases the script reports `[FAIL]`, because the ruleset that was asked for is not
the one running.

The shipped `inet filter` table has three *chains*, one for each direction a packet can travel.
The *policy* is what happens to a packet no rule accepts:

| Chain | Policy | Accepted |
|---|---|---|
| `input` | drop | Established and related traffic; loopback; the ICMP and ICMPv6 types that keep a network working (unreachable, too big, time exceeded, parameter problem, echo request, and IPv6 neighbour and router discovery); mDNS (UDP 5353); NetBIOS name service answers (UDP from port 137 to port 137); WS-Discovery answers (UDP from port 3702, from a private or link-local address, to the kernel's ephemeral port range); croc's local discovery (UDP 9999) and connections (TCP 9009 to 9013), from a private or link-local address; the DHCPv6 client (UDP 546); DNS and DHCP from `10.42.0.0/16`, the range NetworkManager gives a hotspot's clients |
| `forward` | drop | Established and related traffic, and anything to or from `10.42.0.0/16` |
| `output` | accept | Everything |

The NetBIOS and WS-Discovery rules exist for Dolphin's network view, which looks for other
machines on the local network. A NetBIOS name query is a broadcast and a WS-Discovery probe is
multicast, and each host answers from its own address. Connection tracking therefore holds no
entry for the answers, and the first rule does not match them. Each rule is scoped to the shape of
an answer and does not open the service: nothing on the image listens on 137 or 3702.

The croc rules exist for `kdos share`, whose `croc` always runs with `--local`. The sender
announces itself by multicast on UDP 9999, and the receiver connects to the sender's own relay on
TCP 9009 to 9013; neither is an answer to a connection. They accept only private and link-local
sources. croc is the only program on the image that listens on those ports, and only while a
transfer runs, and the transfer is encrypted with the key both ends derive from the code word.

### Drop-in files

Every `*.nft` file in `/etc/nftables.d/` is included after the table above:

- `40-podman.nft` lets containers on a `podman*` bridge reach DNS and be forwarded.
- `40-libvirt.nft`, from the libvirt package, does the same for guests on a `virbr*` bridge and
  lets them reach the network's dnsmasq for DHCP.
- `50-kdos-services.nft` is written by `kdos-powerd` and holds the services an administrator has
  opened.

### Opening a service

Opening a port goes through the same rule as every other daemon verb: the client names a service,
never a port. These two commands show the list and open SSH. The comment after each says who may
run it:

```sh
kdos-power firewall list          # anyone
kdos-power firewall ssh on        # root or wheel
```

`kdos-powerd` carries the table of twenty-five names (`ssh`, `http`, `https`, `ipp`,
`smb`, `kiwix`, `mqtt`, `xmpp`, `nfs`, `babel`, `nut`, `snmp`, `mumble`, `caldav`, `mail`, `irc`,
`dlna`, `tryton`, `caddy`, `mosh`, `syncthing`, `kdeconnect`, `vnc`, `rdp`, `xonotic`), each with
the one rule it adds. A client that can only say `ssh` can open exactly TCP 22 and nothing else.
Three notes on the table:

- `vnc` is TCP 5900, where krfb shares the desktop, and `rdp` TCP 3389, where krdp does.
- `ssh` is also the switch for the SSH server. Turning it on removes `/etc/service.disabled/sshd`
  and starts `sshd`, and turning it off puts the marker back and stops it.
- mDNS has no name in the table: the base input chain accepts UDP 5353 on its own.

On each change the daemon rewrites `50-kdos-services.nft` whole from the names that are on, checks
the full ruleset with `nft --check`, and then reloads it. When the check refuses the ruleset or
the reload fails, the daemon puts the previous file back, so the file on disk is the ruleset the
kernel runs.

Because the file is rewritten whole, a rule written by hand into it is dropped on the next change.
A hand-written rule belongs in a file of its own beside it.

System Settings' Firewall page does the same through `io.kdos.Power1`.

`kdos-fwask` offers to open a service when a program you are running needs it. It starts with
each Plasma session and asks every ten seconds how many packets each closed service has turned
away. When the count rises for a service whose program runs in this session (KDE Connect, say) and
nobody has answered for this network, it asks once whether to open it. "Allow" opens the name for
every network, through the same polkit check. It can open nothing the settings page could not.

### File sharing and the `smb` name

Two separate things control Samba file sharing: whether the server `smbd` runs, and whether the
firewall lets anyone reach it.

`smbd` runs only once some account can share. That is the case when one of these holds:

- the `sambashare` group has a member, whose shares from Dolphin are usershares in
  `/var/lib/samba/usershares` (mode 1770, writable by the group);
- a share is already there or written into `smb.conf`.

Its service script starts it at boot only then. The first login of an account just added to the
group starts it through `kdos-powerd`'s `StartFileSharing`, which takes no argument and runs that
script; see
[Starting Samba for a shared folder](../04-programs/daemons.md#starting-samba-for-a-shared-folder).

The `smb` name in the firewall is separate and stays the administrator's choice. TCP 445 is closed
until `smb` is opened, whether `smbd` runs or not, and opened with `smbd` down it reaches nothing.
The firewall file holds what an administrator chose, not what is running, so no rule follows
`smbd`.

## polkit and the authentication agent

*polkit* is the system service that other daemons ask whether a user may perform an action. It is
what stands behind the password dialog that appears when a desktop program wants to do something
privileged, such as Kate saving a root-owned file. This section explains how polkit reaches its
answer, which answers KDOS changes, and where to look when a request is refused.

Each action has an id, such as `io.kdos.firewall.set`, and a `.policy` file that gives three
answers for it. polkit picks one by asking elogind where the caller is:

| Caller | Answer read | Who that is |
|---|---|---|
| In the active local session | `allow_active` | The person at the machine, in the foreground session |
| In a local session switched away from | `allow_inactive` | Another account's session on another terminal |
| Anything else | `allow_any` | An SSH login (OpenSSH opens no session), a cron job, a daemon |

Each answer is one of yes, no, or a *challenge*. A challenge is an answer of `auth_self` or
`auth_admin`, and it means "ask for a password first":

- polkit hands a challenge to the session's authentication agent,
  `polkit-kde-authentication-agent-1`. Plasma starts the agent from an autostart entry, and the
  agent shows the password dialog.
- `auth_admin` takes the password of a member of `wheel`.
- A `_keep` answer is remembered for a few minutes.
- A caller with no session has no agent to ask, so a challenge there is a refusal. In a terminal,
  `pkttyagent` asks instead.

### Programs the session bus starts

This part explains a patch KDOS carries so that polkit recognises every program of your session as
yours.

polkit is built `-Dsession_tracking=elogind` and carries `turnstile-session.patch`. The patch is
needed because of how turnstile registers a user's background services. It registers them as a
session of their own with no seat (a *seat* is a screen with its keyboard and mouse), and the
user's session bus is one of those services. Every program the bus starts (Plasma's
`plasma-shutdown`, KRunner and everything launched from it, `ksystemstats`) would therefore be
judged as a seatless caller, get `allow_any` and find no agent.

For a process in a turnstile session, the patch takes the user from that session
(`sd_session_get_uid`) and answers for the user's display session (`sd_uid_get_display`). The
decision and the agent are then those of the person at the machine. A user with no display session
leaves the process with no session.

The patch cannot fall back on polkit's own owner-uid lookup instead. elogind keeps each session's
processes in a `/cN/session` cgroup leaf, for which `sd_pid_get_owner_uid` fails.

Without the patch, three things would go wrong:

- Plasma's Shut Down and Restart would ask for an administrator's password and be refused.
- A program launched from KRunner would get no password dialog.
- The panel's network meter would be refused NetworkManager's statistics.

### Who asks polkit

polkit is installed and `polkitd` is started by the init system. Three kinds of program put
questions to it.

Daemons ask it directly: elogind (suspend, power-off, reboot), NetworkManager, ModemManager,
`udisksd`, `accounts-daemon`, `kdos-settingsd`, `kdos-sysupdated`, `kdos-powerd`'s bus face,
`bolt`, `fwupd`, `upower`, `fprintd`, `pcscd`, `libvirtd` and brltty's braille server. GeoClue
asks it on ModemManager's behalf.

`pkexec` is the command that runs one program as root after polkit agrees. GParted, the installer,
Discover's ports helper and ports builder, and `kdos-migrate-helper` run as root through it.

`kdos-migrate-helper` opens one Windows volume for
[Move from Windows](../04-programs/plasma-shell.md#move-from-windows), under
`io.kdos.migrate.open`: an administrator's password at the machine, kept for a few minutes, and no
elsewhere. Reading a volume there shows every Windows account's files, which is why it asks. The
helper takes a kernel device name and nothing else, refuses one that is mounted or unlocked already
or holds no Windows filesystem, and reads a BitLocker key from its standard input, never from its
arguments, where any user could see it. It opens the device read-only and exclusively, so nothing
else can mount it meanwhile, and mounts a read-only loop device over it, so the kernel refuses a
write through that mount from every program, root's included. The mount is for the
person who asked (`uid=`), with `nosuid`, `nodev`, `noexec` and `nosymfollow`, and ends with the
assistant.

The KAuth helpers of Plasma and KDE applications are checked through KAuth's polkit backend. KAuth
is the KDE library an application uses to hand one privileged step to a small helper program. The
helpers include Kate's save as root, K3b, kio-admin, KDE Partition Manager, the process list's
kill of another user's process, PowerDevil's charge limits and the rest.

Most of these need no rule: the shipped defaults already give the person at the machine what a
desktop needs. These are `allow_active` upstream: mounting a removable drive, joining Wi-Fi and
switching it off, a hotspot, a smart card, a modem, suspend and power-off, brightness, power
profiles, the time zone, network time and the accent. So are KAuth actions such as reading a
drive's SMART data, the hardware tables Info Center shows and a keyboard's colour profile.

### What `50-kdos.rules` changes

A *rules file* is a short script polkit consults for each request. It can replace the default
answer for a named action. `/etc/polkit-1/rules.d/50-kdos.rules` changes an answer only where KDOS
wants another, and names the action each time.

Every grant to `wheel` also tests `subject.local && subject.active`. The grant therefore reaches
the administrator in the foreground session and never an SSH login, a background job or a session
switched away from. Those get the defaults, and a `wheel` member there has `sudo`, which asks.

| Action | Answer | For |
|---|---|---|
| `org.freedesktop.NetworkManager.settings.modify.system` | Yes, for `wheel` at the machine | Editing and deleting a system connection, and reading its passphrase back (see [below](#why-settingsmodifysystem-is-granted)) |
| `org.freedesktop.udisks2.filesystem-mount-system`, `…filesystem-unmount-others`, `…filesystem-take-ownership`, `…encrypted-unlock-system`, `…encrypted-lock-others`, `…eject-media-system`, `…loop-delete-others`, `…open-device`, `…open-device-system`, `…modify-device-system` | Yes, for `wheel` at the machine | Dolphin and the device notifier mounting a second internal disk and unlocking its container, unmounting what another login mounted, an image writer or GNOME Disks reaching the raw device, formatting and partitioning an internal drive. Their removable twins are `allow_active` already |
| `com.feralinteractive.GameMode.governor-helper`, `…cpu-helper`, `…procsys-helper` | Yes, for `wheel` at the machine | GameMode (`gamemoded`) setting the CPU governor, taking cores offline and turning off the split-lock mitigation while a game runs, through `pkexec`. Their default is no for everyone, and a game cannot answer a password prompt. `…gpu-helper`, which writes GPU clocks, stays at its default, no |
| `org.gnome.gparted`, `org.kde.k3b.updatepermissions`, `org.kde.ktexteditor6.katetextbuffer.savefile`, `org.libvirt.unix.manage`, `net.nokyan.Resources.kill` | An administrator's password, kept, for `wheel` at the machine | GParted, K3b setting the burner's permissions, Kate saving a root-owned file, virt-manager on `qemu:///system`, Resources ending another user's process |
| `org.freedesktop.fwupd.update-internal`, `org.freedesktop.bolt.enroll`, `…authorize`, `…manage`, `org.gtk.vfs.file-operations`, `…file-operations-helper` | An administrator's password, kept, for anybody at the machine | Flashing unsigned system firmware, letting a Thunderbolt device onto the PCIe bus, gvfs's `admin://`. Held at a password whatever a later rules file says; away from the machine the defaults apply, and each is stricter there |
| `local.kcron.crontab.save` | No | The system crontab: `crond` is built not to read `/etc/crontab`, so a save there would write a file nothing reads. A user's own crontab needs no polkit |
| `org.kde.powerdevil.chargethresholdhelper.setthreshold`, `…setconservationmode` | No | Battery charge limits are TLP's, which sets them at boot and each time it applies a profile, so a limit PowerDevil wrote would not last |

The three kinds of answer in the table are chosen for different reasons:

- A `YES` is a grant nobody is asked about, so one exists only for something an administrator at
  the keyboard does as a matter of course.
- An `AUTH_ADMIN_KEEP` written out is a prompt that a broader rules file sorted after this one
  cannot turn into a silent yes.
- A `NO` is something this system does not do, refused where the defaults would have asked.

Some actions are left at their defaults on purpose:

- **Left at the defaults, and so a password:** the storage layout under a running system (`fstab`,
  `crypttab`, RAID, LVM, btrfs, swap), the firmware erases, NetworkManager's hostname and
  machine-wide DNS, and `pkexec` of an arbitrary command.
- **Left at fwupd's defaults, and so a yes with no password for anybody at the machine:**
  installing signed firmware, the system's (`org.freedesktop.fwupd.update-internal-trusted`) or a
  device's (`…update-hotplug-trusted`), and setting a device property (`…modify-device`). That is
  how Discover installs the LVFS-signed firmware it lists. Downgrading signed firmware and
  installing unsigned firmware still ask.

`testing/fixtures/polkit` holds the defaults measured from the shipped `.policy` files and the
table of answers this file must give, and `testing/selftest.sh` evaluates it against both.

#### Rules files from other packages

Two more rules files ship with packages.

plasma-setup's `/usr/share/polkit-1/rules.d/plasma-setup-polkit.rules` lets the `plasma-setup`
account, and nobody else, take the actions the first-boot wizard needs with no password: making
the first account, setting the hostname, locale, keyboard and time zone, and joining a network.

On the live medium, `63_live-installer` installs
`/etc/polkit-1/rules.d/49-kdos-installer-live.rules`. It lets the live session at the machine run
three things with no password:

- the installer (`io.kdos.installer.run`);
- KDE Partition Manager's helper;
- one `pkexec` command line, `/usr/local/bin/kdos persist create [/dev/<name>] --yes`.

That command line is matched narrowly. The rule compares the program's real path
(`/usr/sbin/ksvc`) and the whole command line against a pattern whose device is one word of
lower-case letters and digits under `/dev`, so no other `kdos` verb, no other argument and no other
program is covered. `create` only adds a partition in free space, or a partition table to a blank
disk.

The live account's password is published, so asking for it would protect nothing. `kinstall`
leaves the file out of every install.

Two packages bring a rule of their own as well. libvirt's own rule grants
`org.libvirt.unix.manage` to the `libvirt` group, which has no member, and brltty's grants the
braille display to `brlapi`.

### Why `settings.modify.system` is granted

A *system connection* is a NetworkManager profile every user of the machine may join. It is what
the network applet makes when "all users may connect" is ticked, what `nmcli` makes, and every
profile the installer wrote.

Changing or deleting one, or reading its passphrase back, is `settings.modify.system`, whose
default is a password even at the machine. The rule grants it to `wheel` at the machine, so the
administrator can forget a network or show a saved Wi-Fi passphrase without one.

A profile kept to its own user (`permissions` naming an owner) needs no grant. Its owner may change
it, and NetworkManager, built with elogind session tracking, connects it automatically while that
user has a session.

That grant lets anybody in `wheel` at the machine read every stored Wi-Fi passphrase. It is a
shortcut, not a new capability: the shipped sudoers line (`/etc/sudoers.d/00-sudo`) is
`%wheel ALL=(ALL) ALL`, and the passphrases are files under `/etc/NetworkManager` that `sudo cat`
prints.

### How polkit and ModemManager are started

There are two ways a bus daemon can come to run. An init script can start it at boot, or the bus
can start it the first time something calls its name, which is *D-Bus activation*. This section
says which daemons use which, and why the two are never mixed.

`polkitd` is started by `/etc/init.d/41_polkitd.sh` and ModemManager by
`/etc/init.d/42_modemmanager.sh`, and not by D-Bus activation. Activation of a root service goes
through `dbus-daemon-launch-helper`, which the bus may run only through the helper's `messagebus`
group. kpkg installs every package as `root:root`, and that group is on the helper only because
`dbus`'s `postinstall.sh` sets it back. Starting these two directly keeps the machine's network
authorisation off that dependency.

When activation fails it fails silently: the service never starts, every call is refused, and the
only trace is a `Spawn.ExecFailed` in the log. `kdos doctor` checks the helper's owner, group and
mode for that reason.

**A daemon the supervisor runs is never activatable as well.** The polkit, ModemManager, elogind
and AccountsService ports delete the activation file their builds install, and NetworkManager,
`kdos-settingsd`, `kdos-sysupdated` and `kdos-powerd` install none.

The reason is a race. With a file, a caller that asked for the name before the supervised daemon
held it would make the bus start a second copy outside the supervisor, and whichever lost the name
would exit. A supervised daemon that lost would be restarted every five seconds and fail to take
the name each time. NetworkManager asks for ModemManager as it starts and ModemManager asks for
polkit, so the race would be run at every boot. Without the files, a call to a name nobody owns
fails with `ServiceUnknown` and starts nothing.

The init scripts also keep the names in order. `40_dbus.sh`, `40_elogind.sh`,
`41_polkitd.sh`, `42_modemmanager.sh`, `43_settingsd.sh`, `44_accounts.sh`, `46_sysupdated.sh`,
`55_powerd.sh` and `56_tlppd.sh` each wait, through `wait_bus_name` in
`/etc/init.d/service_helper`, until their daemon owns its name before the next script starts, at
most ten seconds. The order the scripts sort in is therefore the order the names appear.

Left to D-Bus activation, and so dependent on the helper: `wpa_supplicant`, `fprintd`, `fwupd`,
`boltd`, `upower`, `udisksd`, `geoclue`, kio-admin's worker, the KAuth helpers, and
NetworkManager's dispatcher and privileged helper. None of these is also supervised.

### What polkit logs

Read this when you want to find out afterwards what polkit allowed. The short answer is that
little is recorded.

The list of action ids is the boundary, and the only record of its use is a log line.
NetworkManager is built `-Dlibaudit=no`, so an authorised change leaves no audit record beyond
NetworkManager's own message to syslog (the system log).

polkitd itself logs no allow or deny decision. Its output goes three ways:

- Its own messages, such as a rules file that does not compile, go to syslog as `authpriv`, so to
  `/var/log/auth.log`. The one exception is the line `Started polkitd version <n>`, which polkitd
  sends as `daemon` before it switches to `authpriv`, so each start of polkitd adds that line to
  `/var/log/messages`.
- A rule that wants a decision recorded calls `polkit.log()`, which polkitd prints on its standard
  error. `41_polkitd.sh` has `ksvc` forward that stream under `authpriv` too, so the line lands in
  `/var/log/auth.log` once, tagged `polkitd`, and not in `/var/log/messages`.
- polkitd's standard output repeats every line it sends to syslog. The script points it at
  `/dev/null` with execline's `redirfd` so that nothing is logged twice.

## Containers

This section says what separates a box from the rest of your session, and what a box shares with
it. Read it before you rely on a box to hold an application you do not trust.

Boxes are rootless: the container engine runs as you, maps your identity into the container,
and uses the setuid mapping helpers above for the one privileged step. A box is made in one of
three ways:

- A pack box is created with `podman create --rootfs` over the overlay `kdos-packd` composed.
  `kdos-appbox` creates it.
- A store box is created from the catalogue's container image, also by `kdos-appbox`.
- A box built from somebody else's OCI image goes through distrobox. An OCI image is a container
  image in the Open Container Initiative format, as a registry such as Docker Hub serves it.
  Distrobox is the upstream tool that wraps podman to make a container behave like part of the
  host. Such a box also shares the host's root at `/run/host`.

Three facts say how much the box itself protects:

- Inside the box you are a mapped non-root user (`--userns keep-id`: uid 1000 inside is uid
  1000 outside). The reason is that applications refuse to run as root. It is not a boundary: a
  process in your box is a process running as you.
- Ownership inside a box grants nothing, because packs are mounted `nosuid`, the mount option that
  tells the kernel to ignore setuid bits.
- No mandatory access control applies. Mandatory access control is a system-wide policy, such as
  SELinux or AppArmor, that limits what a program may do whichever user runs it. Boxes are created
  with `label=disable` and `apparmor=unconfined`, and the host runs neither SELinux nor AppArmor.

What a box shares with the host is set by its profile, the file
`~/.config/kdos/boxes/<name>.conf`. Several of its keys choose a *namespace*, the kernel feature
that gives a group of processes their own view of one kind of resource, such as the network or the
list of processes. Each namespace key maps onto one podman flag that the kernel enforces, and it
applies when the box is created. The command `kdos-box profile <name>` prints the flag for each
key. Where a key enforces nothing for this box, it says so beside that key.

| Key | Default | Private or `none` means |
|---|---|---|
| `home` | shared: your whole `$HOME`, and `/run/media` with every stick and second disk mounted in it | A home directory of the box's own. A pack box and a store box also lose `/run/media`; a development box keeps it, because distrobox binds it in at every start, and its profile says so in a `!` line |
| `network` | `host`: the host's network namespace | `private`: a namespace of its own; `none`: no interface at all |
| `ipc` | shared with the host | A private IPC namespace |
| `processes` | a pack box and a store box: a private pid namespace; a development box: the host's | A private pid namespace. In a pack box, a store box and a throwaway box its root also holds `CAP_CHECKPOINT_RESTORE`, counted only in the box's own user namespace, to choose the pid each application starts at, one of the box's tray pids. The box's `/proc/sys` stays read-only, and every application a launch starts drops the capability from its bounding set (see [The tray pids](../04-programs/kdos-appbox.md#the-tray-pids)) |
| `devices` | `/dev` and `/sys` bind-mounted from the host | No host `/dev`; `gpu = yes` binds `/dev/dri` back alone |
| `gpu` | `yes` | With `devices = private`, `yes` binds `/dev/dri` back and `no` leaves the box without it; with `devices` shared it follows `devices` |
| `wayland`, `audio`, `x11` | `yes`, `yes`, `yes` | Which sockets the box's private runtime directory holds: the tagged Wayland socket, links to the PipeWire and PulseAudio sockets, the X11 cookie |
| `memory`, `cpus`, `pids` | unlimited | `--memory`, `--cpus`, `--pids-limit` |
| `grant` | none | Named sets of KWin's refused protocols, and the password store on the bus (see [Sandboxed clients](#sandboxed-clients)) |

**The runtime directory is the boundary.** The runtime directory is the per-user directory,
`/run/user/<uid>`, where the programs of a login keep their sockets. A pack box or a store box sees
`$XDG_RUNTIME_DIR/kdos/box/<box>` as its `/run/user/<uid>`. What a launch puts there is all of
the session the box can reach:

- its own tagged Wayland sockets;
- its bus proxy;
- links to the audio sockets, when `audio` allows them;
- the accessibility bus, only while assistive technology is in use;
- the X11 cookie, unless the box says `x11 = no`.

The session's own Wayland socket (`wayland-1`) and `bus` are never in it, and nothing in
`kdos-appbox` falls back to them. A box `distrobox` made from somebody else's image is different.
It shares the session's runtime directory, and every socket in it is reachable whatever `wayland`,
`audio` and `x11` say.

**The session bus is filtered.** The session bus is the D-Bus message bus that the programs of
your login use to call one another. Each running box has a *keeper*, one `kdos-appbox` process
that stays beside it. A box's `DBUS_SESSION_BUS_ADDRESS` is its keeper's `xdg-dbus-proxy`, which
stands between the box and the bus. The proxy:

- passes the portals (`org.freedesktop.portal.*`), notifications, the tray's status-notifier
  watcher and the screensaver interface, each scoped to its own interface and path;
- lets the box own its application's id (so a single-instance application works),
  `org.mpris.MediaPlayer2.*` and, in a box with a pid namespace of its own, the tray icon names
  `org.kde.StatusNotifierItem-<pid>-<n>` and `org.freedesktop.StatusNotifierItem-<pid>-<n>` of the
  box's four tray pids;
- adds the accessibility bus while it is in use;
- adds the password store (`org.freedesktop.secrets`) with `grant = secrets`;
- hides every other name.

The hidden names include these:

- `org.kde.KWin`, whose `ScreenShot2` answers any caller and whose scripting interface loads code
  into the compositor;
- kglobalaccel;
- plasmashell, whose `evaluateScript` runs code in the shell;
- Klipper;
- KRunner;
- ksmserver.

A call scoped to notifications cannot reach plasmashell's other interfaces through its unique
name. The proxy gives a unique name only the rules of the well-known names its owner holds.

**The three states.** Which boundary held is recorded in the box's `.state` file when the box is
started, and shown on its windows:

| State | When | Engine on its windows | Badge |
|---|---|---|---|
| Confined | The tag, the private runtime directory and the filtered bus all held, and no X11 display was handed over | `io.kdos.appbox+private` | A solid box before the caption |
| Tagged | KWin tags its clients, but something else is in reach: the session's runtime directory (a distrobox box), an unfiltered bus, or an X11 display, which bypasses the tag because Xwayland is one client to KWin | `io.kdos.appbox+tagged` | A dashed box |
| Unconfined | Not even the tag held | — | A warning triangle |

A launch that would run untagged is refused, not started, so an unconfined window is one that
should not exist. The Task Manager's tooltip names the box as well ("In box: www"). A box's colour,
when it has one, tints its server-side title bar, which is the title bar the compositor draws for
a window. A program that draws its own title bar takes no colour, and the badge is then the only
mark. How KWin draws each is in [KWin](../04-programs/kwin.md#boxes-at-the-compositor).

**Resource limits** (`memory`, `cpus`, `pids`) become real cgroup limits when the box starts in a
login the user owns. A cgroup (control group) is the kernel's way of grouping processes so that a
limit applies to the whole group. Three pieces are involved:

- elogind, with `DelegateSessionCgroups=yes`, runs a login in `/sys/fs/cgroup/<session>/session`.
  For a login of the user's, the graphical session or the session of the user's services, the user
  owns `/sys/fs/cgroup/<session>`, its `cgroup.procs` and `/sys/fs/cgroup/<session>/delegated`. A
  login of root's is root's.
- `15_cgroups.sh` has enabled the `cpu`, `memory` and `pids` controllers at the root for elogind
  to pass on.
- `kdos-appbox` creates a pack box under `<session>/delegated/app-kdos-<box>-<n>.scope`, the name
  the portal and System Monitor read an application id from. It does so only when the user may
  write the `cgroup.procs` of `/sys/fs/cgroup/<session>` itself, because cgroup2 refuses an
  unprivileged move between two cgroups unless the mover can write their common ancestor's.

Every other box started in such a login gets a cgroup `crun` makes beside the login's `session`
cgroup, where the kernel holds it to the same limits; the portal names it no application. A box
with a limit does not start from a login of root's. See
[Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).

A store box and a distrobox box are never placed in a scope. In every case `kdos-oomd` reads the
profiles and prefers a box that is over its declared `memory` budget as a victim.

A pulled image is not verified. `/etc/containers/policy.json`, written by the
`containers-common` port, is upstream's default, `insecureAcceptAnything`, which checks no
signature. `/etc/containers/registries.conf` resolves an unqualified image name against
`docker.io`. So a base image is trusted as far as the registry and the TLS connection to it are,
and no further.

## Sandboxed clients

This section describes how KWin tells a boxed application apart from a program of your own, and
which parts of the desktop it withholds from one. KWin is the compositor: the program that draws
every window and delivers keyboard and pointer input. An application, its *client*, talks to it
over a Wayland socket.

A client in a box reaches KWin through a socket that `kdos-boxsock` created for its launcher in the
box's private runtime directory. `kdos-appbox` sets `WAYLAND_DISPLAY` to that socket before
anything in the box starts. `kdos-boxsock` registers the socket with KWin through
`wp_security_context_v1`, and gives it three labels:

- the engine, `io.kdos.appbox+private` or `+tagged`;
- the launcher's id, as the application id;
- the box, as the instance id.

KWin tags every client that connects on it. The client cannot see, choose or forge the tag, and
KWin gives each of its windows the tag's application id.

The tag decides which *globals* a client is offered. A global is an interface a Wayland compositor
advertises to its clients, and a client can use only the ones it is offered. Upstream KWin refuses
a tagged client seven globals:

- `org_kde_plasma_window_management` (the list of every window, and acting on them);
- `org_kde_kwin_fake_input` (emulated pointer and key events);
- `zkde_screencast_unstable_v1` (streaming outputs and windows);
- `org_kde_plasma_activation_feedback`;
- `kde_lockscreen_overlay_v1`;
- `ext_data_control_manager_v1` (every clipboard, as a clipboard manager sees it);
- `wp_security_context_manager_v1`.

KDOS's `sandbox-policy.patch` refuses it the rest of the desktop shell as well:

- `zwlr_layer_shell_v1` (panels and overlays);
- `kde_output_management_v2` and `kde_external_brightness_v1` (the displays' modes, layout and
  brightness);
- `wp_drm_lease_device_v1`;
- `org_kde_kwin_dpms_manager`;
- `org_kde_plasma_shell` (placing a window anywhere);
- `kde_screen_edge_manager_v1`;
- `org_kde_kwin_keystate`;
- `org_kde_plasma_virtual_desktop_management`.

Everything a client needs for its own windows stays offered: surfaces, the XDG shell, the seat,
buffers, outputs, decorations, text input, the ordinary clipboard and drag-and-drop, and the rest.

The input-method interfaces are offered only to the input method KWin itself started, fcitx5, and
to no other client, host or boxed. Text input is the application's half of an input method. It is
offered to a box, because denying it would deny input methods to the applications that need one
most.

The capture refusal is what makes the portal the sanctioned route. A boxed screen recorder cannot
bind the capture interfaces through its tagged socket. It asks the ScreenCast portal, which runs
on the host and asks which screen to share. See [the session](session.md#screen-capture-and-the-clipboard).

A client with no security context is offered every global, the capture and fake-input interfaces
included. Every program started on the host is such a client. KWin's own check is the tag. KWin is
built without libsystemd, so it does not also judge a client by its cgroup.

The tag holds only for a client that uses the socket it was given. In a confined box that is the
only Wayland socket there is. Two kinds of box can reach the session's `wayland-1`: a distrobox
box, and one handed the X11 display, whose Xwayland is a host client. Such a box can connect
untagged and is offered everything. That is why it is at most `tagged`, and its badge says so.

### Granting a box past the allowlist

A grant is how you give one box back something KWin refuses boxes. Without a grant, a screen
recorder in a box of its own could never be given the screen, even by the person who installed it.

The `grant` key of the box's profile names sets of the refused globals. KWin's patch reads the key
once per client whose engine is `io.kdos.appbox` or starts with `io.kdos.appbox+`, and for no
other client:

```ini
grant = screencast, data-control
```

| Grant | Unlocks | What it puts at risk |
|---|---|---|
| `window-list` | Window management, activation feedback, virtual-desktop management | The title of every window, and closing, moving and raising any of them |
| `fake-input` | `org_kde_kwin_fake_input` | Typing and clicking into every other window |
| `screencast` | `zkde_screencast_unstable_v1` | Recording any screen or window without being asked |
| `data-control` | `ext_data_control_manager_v1` | Reading and setting the clipboard at any time, passwords copied from a password manager included |
| `layer-shell` | `zwlr_layer_shell_v1` | Drawing over everything, a fake lock screen or login prompt included |
| `output-management` | Output management, external brightness, DRM leases | Changing or turning off the displays |
| `dpms` | `org_kde_kwin_dpms_manager` | Turning the displays off |
| `plasma-shell` | The Plasma shell surface, screen edges, the keyboard state | Placing a window anywhere, under the panel or over it |
| `input-method` | Nothing | KWin still offers the input-method interfaces only to its own input method |
| `secrets` | `org.freedesktop.secrets` on the box's bus | Every secret in the unlocked wallet |

Four rules limit what a grant can do:

- A name that is not in the table grants nothing, and `kdos-box profile` says so beside it.
- The security-context manager and the lock-screen overlay are never granted, so a box cannot mint
  a context of its own or draw over the lock screen.
- The profile is read once per client. A changed grant reaches the box's next client, and no
  running client's rights change under it.
- The profile directory, `~/.config/kdos/boxes`, is bound read-only into a pack box or a store box
  over the shared home, so such a box cannot grant itself what its profile withholds.

The path is `$HOME/.config`, not `$XDG_CONFIG_HOME`, in KWin's reader and in `kdos-appbox` alike.
The two resolving it differently is the one failure this design must not have.

## The kernel

This section covers the security choices made in the kernel itself: settings that close a way in,
the security modules that run, and how kernel modules are signed.

The kernel's configuration is `kdos.config` in the `linux` port. Six of its settings are there to
remove a way in, not to support hardware. Each is set explicitly, even where it matches the
kernel's own default, so the build fails if a later kernel stops honouring it (see
[The kernel configuration](../05-developer/how-kdos-is-built.md#the-kernel-configuration)):

| Setting | Value | What it removes |
|---|---|---|
| `CONFIG_X86_X32_ABI` | off | The x32 system-call ABI: a second entry path into every system call, which no program on KDOS uses |
| `CONFIG_UEVENT_HELPER` | off | A program the kernel forks as root for every device event, named by a writable `/sys/kernel/uevent_helper`; `udevd` reads events from netlink and needs none |
| `CONFIG_PM_AUTOSLEEP` | off | Suspend started by the kernel itself whenever no wakeup source is held; on KDOS suspend is always asked for from user space, by elogind writing `/sys/power/state` when Plasma, the lid or the power key asks |
| `CONFIG_LDISC_AUTOLOAD` | off | Any user loading a line-discipline module by setting it on a terminal they opened. A process with `CAP_SYS_MODULE` still loads one, so `pppd` and `hciattach`, which run as root, are unaffected |
| `CONFIG_PROC_MEM_FORCE_PTRACE` | on | Writing to another process's read-only memory through `/proc/<pid>/mem` merely by having the right to trace it; only a debugger actually attached with `ptrace` may |
| `CONFIG_BUG_ON_DATA_CORRUPTION` | on | Running on after a kernel list or reference-count check has found corrupted memory: the kernel stops the offending task with a `BUG` instead of logging a warning and continuing |

### Security modules

A Linux security module is a part of the kernel that can refuse an operation the ordinary
permission checks have allowed. Several can be compiled into one kernel, and a setting chooses
which of them run. This subsection says which ones run on KDOS and what each does.

The kernel's `CONFIG_LSM` is `landlock,lockdown,yama,integrity`, and no boot entry passes an
`lsm=` that would change it. To see the modules that are running, read `/sys/kernel/security/lsm`.
That file is on securityfs, the kernel's own filesystem for security state, which `/etc/fstab`
mounts at `/sys/kernel/security` (`nosuid,nodev,noexec`). On this kernel the file reads
`capability,landlock,lockdown,yama`, with no integrity module.

| Module | What it does here |
|---|---|
| Landlock | Lets an unprivileged program restrict its own file and network access. [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox) uses it to run a native program under a profile of readable and writable paths and allowed TCP ports; nothing is run that way unless you ask |
| Lockdown | Built in, in its default mode, `none`: it restricts nothing until root writes `integrity` or `confidentiality` to `/sys/kernel/security/lockdown` or a `lockdown=` boot option names one |
| Yama | Restricts `ptrace`. Nothing sets `kernel.yama.ptrace_scope`, so it keeps the kernel's default of 1: a process may trace only its own descendants, and `gdb -p` or `strace -p` on another process of your own fails unless you run it as root or start the program under the tracer |
| Integrity | Not in the running list. The integrity keyrings for signature checks are built (`CONFIG_INTEGRITY_SIGNATURE` and the platform and machine keyrings), and no IMA or EVM policy is enforced |

SELinux, AppArmor, Smack, TOMOYO, LoadPin, SafeSetID and IPE are compiled in but are not in the
list, so none of them runs.

`CONFIG_SECURITY_DMESG_RESTRICT` is on as well. It makes the kernel log readable only by root, or
by a process with `CAP_SYSLOG`. So `dmesg` as an ordinary user prints `Operation not permitted`,
and `sudo dmesg`, which runs it as root, is the way to read it. The copies `syslogd` writes,
`/var/log/kern.log` and `/var/log/messages`, are `root:wheel`, mode `0640`, for the same reason:
root and the `wheel` group can read them, and no other account can. `22_syslog.sh` sets that owner
and mode before it starts `syslogd`.

### Module signing

A kernel module is a piece of the kernel that is loaded while it runs, such as a driver. A
signature on a module lets the kernel check which key signed it. This subsection says what KDOS
signs, and what the signature does and does not stop.

Every module is signed when the kernel is built (`CONFIG_MODULE_SIG_ALL`, SHA-512, an ECDSA P-384
key), and the certificate of that key is built into the kernel. `CONFIG_MODULE_SIG_FORCE` is off.
The kernel therefore still loads a module that is unsigned or signed by another key. When it does,
it marks itself tainted, a flag it sets on itself to record the event, and writes
`module verification failed` in the kernel log. Signing tells you which modules were signed
with the key the running kernel trusts. It does not stop root from loading another.

The key is `build/keys/linux-module-signing.pem` on the machine that builds KDOS:

- The first kernel build that finds no key there writes one, with the subject in the port's
  `x509.genkey`. Every later build signs with it.
- Two builds of the same tree therefore carry the same certificate, and the modules of either load
  untainted under the other's kernel.
- `make clean` and `make cleanbuild` both keep `build/keys`, and git ignores all of `build/`, so
  the private key never enters the repository.
- Losing the key costs nothing worse than a new certificate in the next kernel.

A kernel can also be built where there is no `/kdos/build`, as `kdos update apply` builds one on
an installed machine. That build takes the kernel's own default: a fresh key generated for that
one build.

## Mount options

This section lists the restrictions KDOS puts on the filesystems it mounts, and the kernel
settings that protect shared directories and the network. A mount option is a setting given when a
filesystem is attached to the directory tree. Four of them appear below:

- `ro` makes the filesystem read-only.
- `nosuid` tells the kernel to ignore setuid bits on it.
- `nodev` tells the kernel to ignore device files on it.
- `noexec` stops programs on it from being run.

A tmpfs is a filesystem held in memory.

| Mounted | Options |
|---|---|
| Application packs | `ro,nosuid,nodev` |
| Data packs | `ro,nosuid,nodev,noexec`, and never composed into a box's root |
| Removable media (`udisksd`) | udisks2's defaults, which always include `nosuid,nodev` |
| `/tmp` | tmpfs, `mode=1777,nosuid,nodev` |
| `/run` | tmpfs, `mode=0755,nosuid,nodev` |
| `/sys/kernel/tracing`, `/sys/kernel/debug` | `nosuid,nodev,noexec` |
| `/sys/fs/bpf` | `nosuid,nodev,noexec,mode=0700` |

`nosuid` is the one that matters. Without it, a setuid-root binary on a USB stick from another
machine would give any local user root.

`/tmp` needs more than mount options. It is one directory shared by every user and written by
every root job: init scripts, timers and package hooks. `/etc/sysctl.conf` is the file of kernel
settings that `10_sysctl.sh` applies at boot. It sets `fs.protected_symlinks`,
`fs.protected_hardlinks` and `fs.protected_fifos` to 1 and `fs.protected_regular` to 2. The
kernel's own defaults are 0. At 0, a user can plant a link, a FIFO or a file at a name a root job
is about to write in a sticky world-writable directory, and so turn that write onto any file on
the machine. (A sticky directory is one where a file may be deleted or renamed only by the file's
owner, the directory's owner or root, as in `/tmp`.)

The same file hardens the network stack and the kernel's addresses:

| Setting | Value | Why |
|---|---|---|
| `net.ipv4.conf.{all,default}.accept_redirects`, `secure_redirects`; `net.ipv6.conf.{all,default}.accept_redirects` | 0 | An ICMP redirect rewrites a route on the word of whoever sends it, so on a shared network any host on the link could put itself in the path |
| `net.ipv4.conf.{all,default}.send_redirects` | 0 | The machine routes only for its hotspot and its containers, whose clients have no other route to correct |
| `net.ipv4.conf.{all,default}.rp_filter` | 2 | The loose reverse-path check drops a packet whose source no interface routes back to. The strict check, 1, would break the asymmetric routes a VPN, the hotspot, podman's bridge and a Babel mesh make |
| `kernel.kptr_restrict` | 1 | `/proc/kallsyms`, `/proc/modules` and the kernel log's pointers read as zeroes to an account without `CAP_SYSLOG`, so they do not undo address randomisation; root still sees them |

## Signing and trust

This section says how KDOS decides that a package, an update or an application is what it claims
to be. Read it before you add a software source of your own, or when a tool refuses something
with a signature error.

Two words carry the section. A *signature* is a small piece of data made from a file with a
secret key. Anyone who has the matching public key can check that the file is unchanged and that
the holder of the secret key signed it. A *keyring* is the set of public keys a machine trusts for
one purpose. On KDOS a keyring is a directory of `.pub` files.

KDOS uses three keyrings. They are kept apart by how the loader works, not by a convention:

| Directory | Attests | Used for | Shipped with |
|---|---|---|---|
| `/etc/kdos/keys` | Who built a release | The release index (`kdos-update.idx`), the binary-package host (binhost) index, package signature files, and the slot image manifest | `kdos-binhost.pub` and `kdos-release.pub`, the image's own build's, each when the build found `build/binhost-key/kdos-binhost.pub` or `build/keys/kdos-release.pub`; otherwise no key, and prebuilt installs and the image lane refuse with `no-key` |
| `/etc/kdos/keys/packs` | That whoever holds the matching secret key signed a pack or a pack index | Pack indexes and packs' own signatures, read by `kdos-packd` and `kdos-pack verify` | `kdos-packs.pub` (see below) |
| `/etc/kdos/keys/tree` | That a published ports tree came from whoever holds the release key the image was built with | `kdos-ports.tar.xz.sig`, read by `kdos update fetch` before the tree is unpacked | `kdos-release.pub`, when the build found `build/keys/kdos-release.pub`; otherwise no key |

A few terms in the table are explained elsewhere. The
[binhost](../06-reference/glossary.md#binhost) is a directory of prebuilt packages with a signed
index, a [slot image](../06-reference/glossary.md#slot-image) is the form a system update is
published in, and the ports tree is the collection of recipes the system is built from.

The keyring loader reads `*.pub` in one directory and does not descend into subdirectories, so the
three are separate policies. This matters because a pack-signing key placed in `/etc/kdos/keys`
would silently become a trusted publisher of host packages too.

The directory is the policy:

- To add trust, copy a `.pub` file in. To remove it, delete the file. There is no revocation list
  and no online check.
- A ring holds at most sixteen keys, read in name order. Each further `*.pub` file is left
  untrusted and never tried, and the loader names it on stderr, the error output
  (`<dir>: a keyring holds at most 16 keys; <name> is not trusted`).
- A secret key whose file mode grants any group or other permission is refused for signing,
  because a key others could read has to be assumed copied. `kpkg` and `kdos-pack` both say so
  (`<key> is readable by other users — refusing to sign with it`).
- A key id is a label, not a credential. Verification tries every key in the directory and
  nothing outside it. A tool therefore reports the key that actually verified, not the id the
  signature claimed.

**The host ring**, `/etc/kdos/keys`, ships with two keys, both the image's own build's:

- `kdos-binhost.pub`, which signs that build's binhost;
- `kdos-release.pub`, which signs its release index and slot image.

They ask you to trust no one beyond whoever built the image, which booting it already does, and
they vouch for nothing another builder made. A port built here needs neither key. Its integrity is
the `sha256` in its recipe, a checksum that is compared when the source is fetched (see
[How KDOS is built](../05-developer/how-kdos-is-built.md#fetching-the-only-step-that-uses-the-network)).
To trust another binhost as well:

```sh
kpkg keygen builder                    # on the machine that builds
sudo cp builder.pub /etc/kdos/keys/    # on every machine that should trust it
```

`kpkg keygen builder` writes an Ed25519 key pair as two files. `builder.key` is the secret half,
which stays on the build machine. `builder.pub` is the public half you copy. The copy needs `sudo`
because `/etc/kdos/keys` belongs to root.

**The pack ring**, `/etc/kdos/keys/packs`, ships with `kdos-packs.pub`, a fixed public key
committed under `fs/`. Nothing in the build holds or uses its secret half:

- the image step bakes no application packs and writes no pack index (see
  [Packs and boxes](packs-and-boxes.md#where-a-pack-comes-from));
- the opt-in KDOS base pack it can build is unsigned.

So the key verifies nothing the build makes. It only means that a pack or index signed with its
secret half, wherever that is, would be accepted. To trust packs you sign yourself, add your own
`.pub` with `kdos-pack keygen`, and delete `kdos-packs.pub` if you want only yours. The rest of
the signing design is in [Packaging](packaging.md#signing).

**The tree ring**, `/etc/kdos/keys/tree`, holds the one choice of trust an image makes for you.
The recipe tree is the trust root for everything built on the machine, since every source is
checked against a hash the tree names. So the image trusts the next tree from the same key as the
tree it carries. The pieces fit together like this:

- `ports/publish --release` signs each release's `kdos-ports.tar.xz` and its release index,
  `kdos-update.idx`, with `build/keys/kdos-release.key` (or the key `$KDOS_RELEASE_KEY` names).
- The build copies `build/keys/kdos-release.pub` into the ring. A build that finds no `.pub`
  there ships an empty ring, and that image refuses every fetched tree.
- `kdos update fetch` refuses a tree whose signature does not verify. It also refuses a tree
  whose `TREE` stamp is older than the installed one, so a replayed old tree cannot pin old
  versions.

Replace the key to follow a tree you publish yourself.

### Signed updates

This subsection says what is checked when a machine updates itself. An update arrives as one of
three things, one per row of the table below, and each is checked before anything is kept.

The slot image and the binhost are found only through the release's
[release index](packaging.md#the-release-index), `kdos-update.idx`:

- The index is verified against `/etc/kdos/keys` before a line of it is read.
- Every file is taken from where the index says, and kept only with the size and SHA-256 it
  gives.
- An index for another release is refused.
- The index is signed with the release key and the binhost key, so a machine trusting either
  reads it.

| Lane | What is signed | What is checked against it |
|---|---|---|
| Slot image | The manifest, `kdos-image.manifest`, with its signature beside it, verified against `/etc/kdos/keys` before a line of it is read | Every file the manifest lists, by size and SHA-256, after it is written into the slot; the bundles that carry the files, full or delta, are unsigned, and a file whose hash differs is thrown away and fetched again from the full image |
| Binhost | The index, `PACKAGES` with `PACKAGES.sig`, verified against `/etc/kdos/keys` | Every package, by the hash the index records; a binhost delta is rebuilt and then checked against the hash of the package it stands for |
| Source (`--source`) | The ports tree, verified against `/etc/kdos/keys/tree` | Every source tarball, by the `sha256` in its recipe |

So a tampered bundle or delta costs a download, never a file. Three more rules apply:

- A manifest names its version, and an image is offered only when it is newer than the running
  system (by its release time when both have one, by version otherwise). An older signed release
  therefore cannot be offered as an update.
- Every download is made with `curl --proto =https,file --proto-redir =https`: HTTPS or a local
  file, and no redirect to plain HTTP.
- `kdos image make` refuses a root that holds a file capability or an access-control list. A
  manifest cannot represent either, so the command stops and does not drop it silently.

The formats and the update path are in [Packaging](packaging.md#updating-a-machine).

The image's build copies its release key and binhost key into `/etc/kdos/keys`
(`70_image/105_ports.sh`). A machine installed from it therefore verifies its own release's
binhost index, packages and slot images, and nothing signed by anyone else. What happens without
the keys:

- Deleting both leaves the machine building from source alone, with the tree checked against the
  release key in `tree/`.
- A build that had neither key ships the ring empty. Its image takes no prebuilt package and no
  slot image until a `.pub` is copied in.

### Software a person installs

This subsection covers what you trust when you add a program to the running system.

`kdos update install` adds a port to the running root by one of two routes (see
[Packaging](packaging.md#installing-more-software)), and they carry different trust:

| Route | What runs as root | What it rests on |
|---|---|---|
| Prebuilt | `kpkg binhost`, unpacking a package | The signed binhost index: every package goes in under `KPKG_REQUIRE_SIG`, with the host keyring copied into the cache, by the hash the index records |
| Built here | The port's own `build.sh`, and every dependency's that the install builds, for as long as the build takes | The signed ports tree and the `sha256 =` lines of its recipes; the build is root on the running system, and a recipe can do anything root can |

So a source install is as trusted as the tree it builds from, and runs that tree's code as root.

Discover, the graphical software centre, keeps the two routes under two programs and the helper's
two verbs under two polkit actions. Three rules pick the action for a call:

- Each action names its program in `org.freedesktop.policykit.exec.path`.
- The helper's actions also name their verb in `org.freedesktop.policykit.exec.argv1`.
- pkexec takes the first action whose path, and first argument where the action names one, match.

So no grant reaches another's step:

| Program | Action | Answer |
|---|---|---|
| `/usr/libexec/kdos-discover/kdos-ports-helper install` | `io.kdos.ports.install` | An administrator's password, kept for a few minutes at the machine |
| `/usr/libexec/kdos-discover/kdos-ports-helper remove` | `io.kdos.ports.remove` | An administrator's password, kept for a few minutes at the machine |
| `/usr/libexec/kdos-discover/kdos-ports-builder` | `io.kdos.ports.build` | An administrator's password every time, everywhere: a password kept from a prebuilt install must not cover running a recipe as root |

What each program runs is fixed:

- Each install runs `kdos update install` with its own route flag (`--prebuilt` or `--source`, the
  builder also taking `--build-deps=prebuilt|source`) and the port, and nothing else.
- The removal runs `kdos update remove <port>`. That command refuses a port of the system (no line
  in the world set) and one an installed package needs.

Which route the terminal takes by default is `install =` in `/etc/kdos/update.conf`. System
Settings writes that key through `kdos-sysupdated` under `io.kdos.slots.install-route`.

### TLS trust anchors

TLS is the protocol that encrypts HTTPS and other network connections. A program that
connects to a server checks the server's certificate against a list of *certificate authorities*
(CAs) it trusts, and those trusted certificates are called roots or trust anchors. This
subsection says where that list lives on KDOS, how each TLS library finds it, and how to add a
certificate authority of your own.

The certificate authorities used for TLS are a separate trust root, kept apart from all three
keyrings.

| File | What it is |
|---|---|
| `/usr/share/ca-certificates/mozilla.pem` | The Mozilla CA bundle, installed by `ca-certificates` |
| `/etc/ca-certificates/trust-source/anchors/` | Your own local roots |
| `/etc/ssl/cert.pem` | Generated: the Mozilla bundle followed by every local root |
| `/etc/ssl/certs/ca-certificates.crt`, `/etc/ssl/ca-bundle.crt` | Symlinks to `/etc/ssl/cert.pem` |

A program configured against any of the last three reads the same set.

The bundle is built, not downloaded ready-made:

- The `ca-certificates` port pins `certdata.txt`, the list of roots that the NSS library
  publishes, at an NSS release tag. The port's version is that release, 3.135.
- It converts the list with curl's `mk-ca-bundle.pl` from a pinned curl release (8.24.0).
- It takes the roots NSS trusts to issue server certificates: 113 in this `certdata.txt`.
- The converter drops any root already expired when it runs, so a rebuild after a root expires
  ships one fewer.

Each TLS library finds the anchors in its own way:

| Library | How it finds the anchors |
|---|---|
| OpenSSL, and everything linked against it | Built `--openssldir=/etc/ssl`, so it reads `/etc/ssl/cert.pem` |
| GnuTLS, and everything linked against it | Through p11-kit's trust module, built `-D trust_paths=/usr/share/ca-certificates/mozilla.pem:/etc/ca-certificates/trust-source`. GnuTLS is built `--with-default-trust-store-pkcs11="pkcs11:"`, so p11-kit is its only source |
| NSS, for a program that loads its builtin-roots module | `/usr/lib/libnssckbi.so`, the module NSS loads as "Builtin Roots", is a symlink to p11-kit's trust module `/usr/lib/pkcs11/p11-kit-trust.so`, so such a program reads the same anchors as GnuTLS. NSS's own `certdata` roots module is not installed |
| Python code that calls `certifi.where()`, `requests` included | `python3-certifi`'s `certifi/cacert.pem` is a symlink to `/etc/ssl/cert.pem` |

There are two sides here: the OpenSSL side, which reads the generated file, and the p11-kit side
(GnuTLS and NSS), which reads the sources. They see a new local root at different times:

- GnuTLS, and NSS through `libnssckbi.so`, see it immediately. p11-kit trusts every certificate in
  a trust path that is a file, and, for a trust path that is a directory, what is in its
  `anchors/` subdirectory.
- OpenSSL sees it after `update-ca-certificates`. That command rewrites `/etc/ssl/cert.pem`
  (the Mozilla bundle, then the certificate blocks of every PEM file in the anchors directory) and
  renames it into place so no reader sees half a file. The `ca-certificates` port runs it on every
  install and upgrade, so local roots survive an upgrade.

To trust a local certificate authority, copy its certificate into the anchors directory and
regenerate the bundle. Both commands need `sudo` because they write under `/etc`:

```sh
sudo cp root.crt /etc/ca-certificates/trust-source/anchors/   # must be PEM
sudo update-ca-certificates
```

PEM is the text form of a certificate, with a `BEGIN CERTIFICATE` line, and DER is the binary
form. A DER file in the anchors directory has no PEM block. `update-ca-certificates` skips it with
a warning, and then only the p11-kit side trusts it.

Two kinds of program handle local roots themselves:

- `caddy trust` does the whole job by itself. It writes Caddy's local root into the anchors
  directory and runs `trust extract-compat`, which the `p11-kit` port replaces with a call to
  `update-ca-certificates`.
- Firefox, LibreWolf and Thunderbird compile their builtin roots into the browser itself and keep
  their own store. A local root reaches them only through their own certificate settings.

GnuTLS also reads a system-wide priority policy, the list of protocol versions and ciphers it
accepts, from `/etc/gnutls/config`. The path is compiled in from `--sysconfdir=/etc`, and a policy
anywhere else is ignored without a warning. The image ships none, so every consumer uses the
library's `NORMAL` priorities. A file written there restricts or widens them for every GnuTLS
program at once.

The two sides fail independently, and the failure looks like a problem at the other end of the
connection. Suppose the p11-kit trust path pointed at something the image does not have:

1. p11-kit would load nothing without a word, because an absent path is not an error to it.
2. `gnutls_certificate_set_x509_system_trust()` would return zero anchors.
3. Every GnuTLS program would reject every server, while `curl` and the rest of the OpenSSL side
   kept working.

`msmtp`, `openconnect`, `weechat` and chrony's NTS are the first to show it.

### How an application is verified

This subsection says what is checked when an application for a box is installed, and what is not.
Applications arrive in two ways, with different guarantees, and neither is hidden:

- The *store lane* builds a container image from the catalogue on this machine, over the network.
- The *import lane* installs a pack somebody else exported.

See *lane* in the [glossary](../06-reference/glossary.md), and
[Packs and boxes](packs-and-boxes.md#two-lanes-one-box).

| | Built by the store lane | Imported |
|---|---|---|
| Bytes come from | Debian's archive (or another registry), over the network | A `.ktar` set made by `kdos app export`, or a pack from `kdos-box freeze` |
| Signed by | Nothing in `/etc/kdos/keys` | A `kdos-box freeze` pack: its own signature block, when someone ran `kdos-pack sign`. A `.ktar` set: its index (`PACKAGES.sig`), when `kdos app export` had a key; its packs are not signed (see below) |
| Checked by | Nothing KDOS controls | `kdos-packd`, when it takes the pack in |
| Needs a network | Yes | No |

**The store lane.** A store-lane build fetches content nobody here signed. `kdos-box create` says
so before it pulls an OCI image, and it is true of every application built this way. What apt
itself verifies still holds: the archive's own GPG signature over a pinned snapshot. But nothing
this system controls attests to the result, and the result is not signed afterwards.

**The import lane.** An imported pack is checked by the daemon that installs it, `kdos-packd`,
and the tool that chose it is not relied on. A client that verified a pack and then asked for an
install would have verified nothing. `kdos-packd` works through these checks when it moves a
staged pack into its pack directory (`/var/lib/kdos/packs`):

1. If the staging directory (`/var/lib/kdos/packs/staging`) holds an index (`PACKAGES`) whose
   signature verifies against `/etc/kdos/keys/packs` and which lists the pack, the pack's SHA-256
   must match the index entry. A match is accepted and a mismatch is refused.
2. Otherwise the pack's own footer is checked. The payload must hash to the value the footer
   records, and then the pack's signature block, if it has one, must verify against the same ring.
   A bad hash, a bad signature, or a signature with no key on this machine to check it is refused.
3. A pack with no signature block and a correct payload hash is accepted and logged as unsigned,
   unless `KDOS_REQUIRE_SIG` is set in the daemon's environment.

How an index reaches the staging directory for step 1:

- `kdos-appbox import` (behind `kdos app import`) copies a set's `PACKAGES` and `PACKAGES.sig`
  into the staging directory as `<tag>.PACKAGES` and its `.sig`, `<tag>` being the import's own
  unpack directory's name, when the archive holds both.
- It names that index in each `install` it sends, and takes it away when the import ends. So the
  packs of a set whose index was signed with a trusted key are checked at step 1.
- The daemon reads no index a request does not name.
- `kdos-box import` copies only the `.kpack` file it installs.

Only root can write the pack directory afterwards, so an installed pack is not re-hashed on every
mount.

A pack mounted straight off an installation medium is a separate case. It has never been copied
into the pack directory, so it is checked when it is first mounted, against its own payload hash
and signature only. A bad hash, a bad signature or a signing key not in `/etc/kdos/keys/packs` is
refused, and an unsigned medium pack mounts.

**What an unsigned pack is worth.** An unsigned pack is protected against corruption, not against
tampering. Its payload hash is recorded in its own footer, which whoever alters the payload can
rewrite. An unsigned index does not help, because `kdos-packd` uses an index only when its
signature verifies. What a signature adds is who made the pack.

There are two ways to sign:

- **Sign the pack.** `kdos-box freeze` prints how to sign its output
  (`kdos-pack sign <pack> <key>`), and `kdos-pack keygen <name>` makes the key pair (`<name>.key`
  and `<name>.pub`), as [Packs and boxes](packs-and-boxes.md#building-a-pack) describes. A signed
  pack's block is checked at install by step 2.
- **Sign the set's index.** `kdos app export` signs the set's index (`PACKAGES.sig` beside
  `PACKAGES`) when `KDOS_PACK_KEY` names a readable secret key, and otherwise says that the index
  is unsigned. It does not sign the packs themselves. `kdos app import` stages the signed index
  with the packs, so a pack of a set whose index verifies against `/etc/kdos/keys/packs` is
  accepted at step 1 on that signature.

A pack of a set exported without a key, or signed with a key this machine does not trust, reaches
`kdos-packd` as an unsigned pack. It is accepted on its payload hash alone, and refused outright
when `KDOS_REQUIRE_SIG` is set.

**Refusing unsigned packs is opt-in.** With `KDOS_REQUIRE_SIG` set:

- `kdos-packd` refuses an unsigned pack at install (a medium pack is not covered);
- `kdos-pack verify` reports an unsigned one as a failure.

The variable does not cover an OCI image pulled from a registry.

Where the variable is read differs between the two programs. `kdos-pack` reads it from the
caller's environment. `kdos-packd` reads it from its own, and the shipped init script,
`/etc/init.d/59_packd.sh`, sets none. To turn it on for installs, export the variable in that
script before its `supervise` line and restart the daemon.

## What is not protected

This section lists what the mechanisms above do not do. A reader who assumes a protection that is
not there is worse off than one who knows it is missing.

- **There is no mandatory access control.** SELinux and AppArmor are compiled into the kernel but
  not started (see [Security modules](#security-modules)), and no policy ships. A process running
  as you can do anything you can do.
- **There is no verified boot and no signed kernel.** The boot chain is not measured or attested.
  Anyone with physical access can boot a modified kernel or initramfs and take control of the
  machine. The signed slot image protects what an update writes into the inactive slot, not what
  is on the disk afterwards.
- **Module signatures are not enforced.** Modules are signed, but `CONFIG_MODULE_SIG_FORCE` is off
  and lockdown runs in its `none` mode, so root loads any module, signed or not, and the kernel
  only marks itself tainted (see [Module signing](#module-signing)).
- **The live image's serial console is a root shell.** `/etc/inittab` runs
  `agetty --autologin root` on `ttyS0`, the first serial port. It does so through
  `/etc/init.d/serial-getty`, which skips a machine with no serial port. Anyone with a serial
  connection to a machine running the live medium is therefore root, with no password. The
  installer removes `--autologin root` from the installed copy, where `ttyS0` asks for a login.
- **Single-user mode asks for root's password.** Single-user mode is a boot that stops at a
  maintenance shell before the desktop starts. The installed menu's
  `KDOS <version> (single user)` entry and `telinit S` reach `sulogin`, which opens a root shell
  only for root's password. With root locked, as the installer leaves it by default, it opens no
  shell at all and the boot continues to the login screen. Anyone who can edit the kernel command
  line at the boot menu still gets a root shell with `rdinit=/bin/sh`, which runs the bash in the
  [initramfs](../06-reference/glossary.md#initramfs). That is the physical-access gap above.
- **The live image has known passwords and logs in by itself.** Both `root` and `kdos` have the
  password `kdos` (see [Getting started](../02-user-guide/getting-started.md)). SDDM, the login
  screen, logs the `kdos` account in at boot and again after a Log Out
  (`/etc/sddm.conf.d/kde_settings.conf`). Three things follow from that:
  - `sshd`, the SSH server, does not start until it is enabled. The image ships the marker
    `/etc/service.disabled/sshd`, which `rcS` obeys.
  - Opening port 22 is what enables it. `kdos-power firewall ssh on`, and the SSH row of the
    Firewall settings page, remove the marker and start `sshd`. Turning `ssh` off puts the marker
    back and stops it, so a closed port never hides a listening daemon.
  - Nothing advertises SSH while port 22 is closed. The `avahi` package ships no `ssh` or
    `sftp-ssh` service file, so mDNS, the protocol that announces services on the local network,
    never names a server the firewall drops.

  The installer offers the SSH server, off by default, and removes the marker on the installed
  system when it is chosen. It also asks for a new password for the account and, by default, locks
  root (it can set a root password instead). An installed system therefore does not carry the
  known passwords.
- **An automatic login is a login nobody typed.** An installed machine logs in by itself only when
  it has an encrypted root, one account and the answer asked for it. The disk passphrase is then
  what stands in front of the session. With the default "lock at start", the lock screen asks for
  the account's password as well. Either way the lock screen protects a session only once it has
  been locked, and the wallet is not opened by an automatic login.
- **Disk encryption protects data at rest only.** It is a passphrase typed into the initramfs, not
  a TPM-sealed key, and it does nothing once the machine is running.
- **A box is not a jail.** By default it shares your home directory, the USB sticks and second
  disks mounted under `/run/media` (those mounted after the box started included), your network,
  `/dev`, `/sys` and `/tmp`, and a development box your process table too. A malicious application
  in a box can:
  - read and destroy your files exactly as a native one could;
  - read, change or delete everything on a stick or second disk for as long as it is mounted;
  - write `~/.config/autostart` or `~/.bashrc`, and so decide what your next login runs outside
    every box;
  - use any device node your account can open.

  The private runtime directory and the filtered bus keep it away from the desktop's interfaces.
  They do not keep it away from your data. `home = private` is the key that does: it takes away
  your home and `/run/media` both from a pack box or a store box. A development box keeps
  `/run/media` whatever its home, because distrobox binds it in at every start.
- **A box from somebody else's image, or one handed X11, reaches past its tag.** A distrobox box
  shares the session's runtime directory, with `wayland-1` and the unfiltered bus in it. Any box
  handed the X11 display can talk to Xwayland, which is one host client to KWin. Such a box is
  `tagged`, not `confined`, and its badge is dashed.
- **A native application is not sandboxed at all.** An application built from a port, a browser
  or an office suite included, runs as you with no box around it. It is offered every Wayland
  global, screen capture and fake input among them. Chromium's renderer sandbox and QtWebEngine's
  confine their own web content. Nothing confines the application itself unless you start it under
  [`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox), which limits its files and its TCP
  traffic through Landlock. Landlock does not police a Unix socket reached by path, so the program
  still reaches KWin and the session bus.
- **The session bus trusts everything on it.** Every program running as you on the host shares one
  session bus, and several services on it answer any caller:
  - KWin's `ScreenShot2` takes a screenshot without asking.
  - KWin's scripting interface loads a script into the compositor, which then sees and moves every
    window.
  - kglobalaccel registers and fires global shortcuts.
  - Once the wallet is unlocked, the Secret Service hands any caller any secret in it.

  A box's proxy hides all of these. Nothing hides them from a native program.
- **A granted box is as privileged as its grant.** `grant = fake-input` hands that box every
  window to type into, `data-control` every clipboard and `screencast` every screen, and nothing
  warns at the moment it is used. The profile, and System Settings' Boxes page, are the only
  record. A box whose home is shared cannot change its own grant, because the profile directory is
  bound read-only into it, but a native program running as you can.
- **`wheel` is effectively root.** `sudo` grants it everything with its own password, and every
  root daemon's socket answers it on every configuration verb. There is therefore no separation
  between "can change the accent colour" and "can open a port". The polkit rules grant it only at
  the machine, and only the actions named in `50-kdos.rules`. Anywhere else it gets the defaults,
  which ask for an administrator's password, and an administrator's password is its own.
- **An OCI base pulled from a registry is unsigned content** from somebody else's server. It is an
  online operation, `KDOS_REQUIRE_SIG` does not cover it, and the tool says so before doing
  anything.
- **An unsigned pack is accepted** unless `KDOS_REQUIRE_SIG` is set, and its hash proves only that
  it was not corrupted. A signature that fails, or that no key on this machine can check, is
  refused. A pack that is signed but uncheckable is therefore treated more harshly than the same
  pack with no signature block at all.
- **Ports built from source are not signed**, and need not be: a port's integrity is the checksum
  in its recipe. That makes the recipe, and so this repository, the trust root for everything on
  the host. A port installed by building it here runs its recipe's `build.sh` as root on the
  running system (see [Software a person installs](#software-a-person-installs)), so a recipe in a
  tree you trust is code you run as root.
- **Updates are never installed automatically, and there is no security-advisory service.** What
  runs without being asked only checks and fetches:
  - A system timer (`/etc/kdos/timers.d/10-update-check.timer`) runs `kdos update check` once a
    day against what was last fetched.
  - `kdos-sysupdated` fetches the signed tree and release index, and through it the binhost index
    and image manifest, at most once an hour when Discover asks, and the binhost index once more when a stick was
    mounted or taken out.
  - Discover's unattended updates are off (`UseUnattendedUpdates=false`).

  Writing the update into the inactive slot is somebody's decision, in Discover or with
  `kdos update apply`, and an administrator's password.

  A fix reaches a machine only once a release carries it. A security fix found after a release is
  tagged ships as a point release of it (0.3.1 after 0.3). A point release is a new tag with its
  own packages and slot image that `kdos update` offers like any release, never a replaced file of
  one already published. Only the newest release gets fixes, and an older one updates to it in
  place. `kdos cve` tells you what is behind a known fix, and
  [`SECURITY.md`](../../../SECURITY.md) says how to report a vulnerability privately.
- **`kdos-oomd`'s choice between several large processes is tested only against recorded
  process tables.** `kdos-oomd` is the daemon that picks a process to kill when memory runs short.
  `kdos-oomd --fixture` exercises victim selection offline, and `testing/oomd-fire.sh` makes the
  daemon fire in a virtual machine against a single memory hog. Which of several real candidates
  it kills under real pressure has not been measured.

## See also

- [How KDOS differs](../01-philosophy/how-kdos-differs.md#the-security-model) — this model set against
  the ones other distributions use
- [Boot and init](boot-and-init.md) — the display manager, the consoles and the boot confirmation
- [The session](session.md) — the user's services, the portals and what a box receives
- [KWin](../04-programs/kwin.md#boxes-at-the-compositor) — how the compositor tags and badges a box
- [Packaging](packaging.md) — signing, the binhost index, slot images and how ports are verified
- [Packs and boxes](packs-and-boxes.md) — the pack format, verification, mounting and box profiles
- [kdos-appbox](../04-programs/kdos-appbox.md) — box profiles, the launch path and what a box receives
- [The daemons](../04-programs/daemons.md) — each root daemon's verbs, clients and refusals
- [Known gaps](../06-reference/known-gaps.md) — everything else that does not exist

<!-- book-nav -->
---

*Part III — Architecture, chapter 17.* Previous: [16. Packs and boxes](packs-and-boxes.md) · [Contents](../README.md) · Next: [18. The design language](design-language.md)
