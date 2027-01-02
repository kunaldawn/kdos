# kinstall

`kinstall` is the KDOS installer. It copies the running live system onto a disk and makes that disk
start.

**If you only want to install KDOS**, read [Installation](../02-user-guide/installation.md) instead.
This chapter is the reference: every option, step and answer key, for people who script installs or
change the installer.

The installer has two front ends over one backend:

| Piece | Source | What it is |
|---|---|---|
| `kinstall-core` | `src/system/kinstall-core` | The backend: it reads the machine, checks the answers and runs the install |
| `kinstall` | `src/system/kdos-installer` | The terminal wizard and the command line, linked with the backend into `/usr/bin/kinstall` |
| `kdos-installer-gui` | `src/desktop/kdos-installer-gui` | The **Install KDOS** window. It runs `kinstall` and draws its progress |

Both front ends collect the same answers, and the backend checks them by the same rules.

Two words recur. A *slot* is one of the two root filesystems, A and B; an update is written into the
one that is not running. The *plan* is how the disk is used:

| Plan | What it does |
|---|---|
| `wipe` | Erases the disk and partitions it |
| `beside` | Adds partitions in the largest free space and keeps every existing one |
| `reuse` | Uses partitions that exist, and formats the root |
| `manual` | Lets you partition first, then goes on as `reuse` |
| `repair` | Repairs an installed KDOS and installs nothing |

Nothing is written to a disk before you confirm on the Summary page. The one exception is the
partition editor of the `manual` plan, which writes the table you save in it.

## Synopsis

```
kinstall [options]
```

With no options it starts the wizard, which needs root and a terminal:

```sh
sudo kinstall
```

| Option | Does |
|---|---|
| `--config FILE` | Read answers from `FILE`, or from standard input with `-` |
| `--save FILE` | Write the current answers to `FILE` and exit |
| `--unattended` | Install from the answers, with no questions |
| `--events json` | With `--unattended`: draw nothing, and print one JSON event per line. See [The event stream](#the-event-stream) |
| `--dry-run` | Log every install command and run none |
| `--dump NAME` | Print what the installer knows or would do, and exit. `NAME` is `probe`, `plan`, `apps`, `resolve`, `look`, `keymap` or `repair`. See [the dumps](#checking-before-installing-the-dumps) |
| `--json` | Print `--dump` as JSON |
| `--payload-kb N` | With `--dump`: take `N` KiB as the size of the system instead of measuring it |
| `--appbox-kb N` | With `--payload-kb`: of which `N` KiB is the boxed-application store |
| `--theme NAME` | The accent: `phosphor`, `amber`, `ice`, `bone` (the default), `norton`, `borland`, `perfect` or `paper` |
| `--no-mouse` | Keyboard only |
| `--ascii` | Draw boxes with `-`, `\|` and `+` |
| `--version` | Print the version and exit |
| `--help`, `-h` | Print the usage and exit |

With `--config` alone the wizard starts with the file's answers filled in.

Options are read from left to right, so `--theme` after `--config` overrides the file. `--save` and
`--dump` act after the whole line is read.

Only `--dump`, `--save`, `--help` and `--version` work without root, and `--dump repair` needs it too.
`--dry-run` needs root.

Answers on standard input may be at most 32 KiB; a longer text is refused. A file has no limit.

**The exit status:**

| Exit status | Means |
|---|---|
| 0 | The install worked, the wizard was quit, or a dump, a saved file, the help or the version was printed |
| 1 | An unattended install failed, an option or its argument was wrong, or a file could not be read or written |
| 2 | An unknown `--dump` name; or, under `--events`, answers refused before anything was written |

**The log** is `/var/log/kinstall.log`. Each run adds to it. Root and the `wheel` group can read it
(mode `0640`), and it holds no password. `kinstall` sets its own `PATH`, so a program is found the same
way whoever started it. A program it cannot run is logged as `cannot run <program>: <error>`.

**The environment.** These are for tests:

| Variable | Names |
|---|---|
| `KDOS_CATALOGUE` | The catalogue file of the boxed applications |
| `KDOS_GROUPS` | The file read in place of `/ports/groups` |
| `KDOS_ZONEINFO` | The directory read in place of `/usr/share/zoneinfo` |
| `KDOS_LIVE_ROOT` | The directory read in place of `/` for account names and the screen reader's setting |
| `KDOS_UPDATE_CACHE` | The directory of the package index, in place of `/run/kinstall/binhost` |
| `KINSTALL_COPY_TRACE` | A file that gets every progress line of the copy |

## Keys

These are the keys of the terminal wizard.

| Key | Does |
|---|---|
| Tab, Shift-Tab | Move between controls |
| Arrows | Move inside a list or a field |
| Enter, Space | Activate, tick, choose |
| Alt+B, Alt+N | Previous and next page. Alt+Left and Alt+Right do the same where the terminal passes them on; a Linux console takes them to switch consoles |
| Esc | Back a page, or close the key help |
| PgUp, PgDn | Scroll a page taller than the screen, or the log |
| F1 | Show or hide the key help |
| L | The full log, on the Install and Done pages |
| Ctrl+U | Clear a field |
| Ctrl+W, Ctrl+Backspace | Delete the word before the caret. Ctrl+Left and Ctrl+Right move by word |
| Ctrl+Q, Ctrl+C | Quit, after a question. During an install it warns that the target is left half written |

The terminal needs at least 62 columns and 18 rows. On a smaller one only a notice is drawn, and Ctrl+Q
quits from it at once unless an install is running. The sidebar appears from 78 columns.

The mouse works in a terminal and on a bare console, where the wizard reads `/dev/input` itself. The
foot of the sidebar names the accent, the mouse source (`evdev`, `sgr` or `off`) and the colour mode
(`24-bit`, `256`, `vt palette` or `ansi`).

## The pages

[Installation](../02-user-guide/installation.md#the-pages) explains what to answer. This section has
what each page of the wizard checks. **Next** runs the page's checks, and a refusal stays in the bottom
bar for eight seconds.

| # | Identifier | Asks for | Refuses |
|---|---|---|---|
| 1 | `welcome` | Nothing | To go on without root, or with no disk at all |
| 2 | `keyboard` | The console keymap | |
| 3 | `time` | The time zone | |
| 4 | `disk` | Which disk | The boot medium, a copy of it, a read-only disk, a disk that is too small |
| 5 | `layout` | The plan, filesystem, swap, slots, encryption | Everything in [the target check](#fallbacks-and-how-an-unattended-run-ends) |
| 6 | `accounts` | Hostname, account or OEM install, login, root | A bad or reserved name, a missing password, a machine with no administrator |
| 7 | `system` | Accent, desk, boxed-application store, services | |
| 8 | `apps` | Native and boxed groups | |
| 9 | `summary` | The confirmation | To start while a Welcome check fails |
| 10 | `install` | Nothing | |
| 11 | `done` | The restart | |

**Repair** on Welcome opens a twelfth page; see
[Repairing an installed system](#repairing-an-installed-system).

**Welcome's checks.** Each of these is needed after the disk has been erased, so **BEGIN INSTALL** stays
disabled while one fails. The Prepare step asks for the tools and the payload again, for an install that
shows no Welcome page.

- the installer runs as root;
- there is a disk that is not read-only;
- `rsync`, `mkfs.ext4` and `mkfs.vfat` are present;
- `BOOTX64.EFI` and `limine-bios.sys` are in `/usr/share/limine`.

**How large the disk must be.** It must hold the system that is copied, 768 MiB for the boot partitions
and metadata, and 2 GiB that stays free on the root. The system counts every name of a hard-linked
file, so this figure is larger than the install size on Welcome. Chosen native groups are not counted.
The live session's boxed applications are counted when they are copied.

**A copy of the medium** is refused because nothing tells two copies of one build apart at boot. It is
recognised by the id in the image's volume descriptor.

**A disk that installs and does not start.** The page does not check the disk's controller. An install
onto a Fibre Channel, FCoE or iSCSI disk, or onto one of four old SCSI cards, never finds its root. See
[Known gaps](../06-reference/known-gaps.md#a-disk-behind-a-network-storage-adapter-or-a-firmware-loading-scsi-card-installs-and-never-boots).

**Swap beside one root.** On the `wipe` and `beside` plans without two slots, the disk must also hold
the swap, and 32 MiB more on LVM or with encryption. The refusal names the largest swap that fits,
rounded down to 256 MiB.

**On the `reuse` plan** the wizard shows no swap or encryption control, and the answers from the erase
plan still hold. Encryption ticked there encrypts the reused root. The Summary names both.

**The Summary** asks once more before it writes, naming the disk, or the partitions it formats, and what
is on them. The question opens on **Back**.

**Done.** **Reboot now** runs `reboot`, and falls back to the system call when the medium is already out
and no program can start.

## The install steps

The install is thirteen steps, in this order. A step that does not apply is marked skipped.

A *warning* means the installed system will lack something, and the install goes on. Warnings are listed on the
Install and Done pages, and in the log with a `warning:` prefix. A *failure* stops the install; **Retry step**
runs the failed step again.

| # | Step | Does | Skipped when |
|---|---|---|---|
| 1 | Prepare | Checks the answers, the target and the tools, then frees the disk | — |
| 2 | Partition | Writes the partition table | `reuse` |
| 3 | Format | Opens LUKS, builds the volume group, makes the filesystems | — |
| 4 | Mount | Mounts the target at `/mnt/kinstall` | — |
| 5 | Copy system | Copies the live system with `rsync` | — |
| 6 | Packs | Installs the native groups and ports, or records them, and records the boxed applications | Nothing was chosen |
| 7 | Firmware | Installs the firmware this machine's devices need | — |
| 8 | Configure | Swap file, `fstab`, hostname, time, keyboard, login, services | — |
| 9 | Accounts | The account, passwords, groups and the new home | — |
| 10 | Theme | The accent and the desk, and the screen reader when it is on | — |
| 11 | Slot B | Copies slot A into the second root | There is one root |
| 12 | Bootloader | Limine, the kernels and the boot menu | — |
| 13 | Finish | Flushes and unmounts | — |

**Prepare** writes nothing until its checks have passed. It fails when a tool is missing: `mount`,
`umount`, `mkfs.vfat`, `rsync`, the filesystem's `mkfs`, `cryptsetup` for encryption, `lvm` for LVM, and
`limine` on a machine started in legacy BIOS mode. It then:

1. turns off every swap except the compressed swap in memory (`/dev/zram*`);
2. unmounts everything under `/mnt/kinstall` and everything on the disk;
3. on the `wipe` plan, takes down volume groups and encrypted containers on the disk. A software RAID
   array that holds the disk is named in the log and left.

**Partition**, on the `wipe` plan, removes old signatures and writes this GPT:

| Partition | Size | Holds |
|---|---|---|
| 1 | 512 MiB | The ESP |
| 2 | 1 MiB | The BIOS boot partition |
| 3 | `swap_mb` | The swap, only when it is a partition beside one root |
| Last | The rest | The root, or the LVM physical volume |

The `beside` plan adds the same partitions except the BIOS boot one; see
[Beside another system](#beside-another-system).

**Format** makes the filesystems. Their labels are `KDOS` for the root, `KDOS_B` for slot B, `KDOS_HOME`
for the home, `KDOS_SWAP` for the swap and `KDOS_EFI` for the ESP.

**Mount** puts the root at `/mnt/kinstall` and the ESP at `/mnt/kinstall/boot/efi`. With two slots it also
mounts the home volume, and binds its `.kdos/packs` onto `/var/lib/kdos/packs`, as `fstab` does at every
boot.

**Copy system** runs:

```sh
rsync -aHAX -x --numeric-ids --info=progress2 --no-inc-recursive \
      <rules> / /mnt/kinstall/
```

The rules leave out:

- the contents of `/dev`, `/proc`, `/sys`, `/tmp`, `/run`, `/mnt` and `/media`, and `/lost+found`;
- the files under `/var/log` and `/var/cache`, but not the directories;
- root's `.bash_history`, `.cache` and `.local/share/atuin`;
- the live account's home, except `bat`'s cache and, when it is kept, the boxed-application store;
- the **Install KDOS** entry and `/etc/polkit-1/rules.d/49-kdos-installer-live.rules`;
- `/var/lib/dbus/machine-id` and `/etc/ssh/ssh_host_*`, which each machine makes for itself;
- the backup copies `/etc/passwd-`, `/etc/group-`, `/etc/shadow-` and `/etc/gshadow-`.

The store is kept only when `alien_apps` is on, the account is named `kdos` and the install is not OEM.
Podman refuses a store that has moved to another home.

The time left is the installer's own estimate. It appears once it has settled and never rises, so it can
stand still when the copy slows. It strays on some machines; see
[Known gaps](../06-reference/known-gaps.md#the-installers-copy-time-left-strays-on-an-ab-install-and-its-overall-bar-weighs-slot-b-by-the-live-system).

The install runs at `oom_score_adj` -900, so `kdos-oomd` passes over it when memory is short.

**Configure** makes the swap file first, and `fstab` names it only when it is whole. It adds these lines
above the shipped ones, which hold the `/tmp` mount graphical applications depend on:

```
UUID=<root>  /          <fs>  <options>            0 <pass>
UUID=<esp>   /boot/efi  vfat  defaults,umask=0077  0 2
UUID=<home>  /home      <fs>  <options>            0 <pass>   # two slots
/home/.kdos/packs  /var/lib/kdos/packs  none  bind  0 0       # two slots
UUID=<swap>  none       swap  defaults             0 0        # a swap partition or volume
/swapfile    none       swap  defaults             0 0        # a swap file
```

It also replaces the hostname in `/etc/hostname` and the `127.0.1.1` line of `/etc/hosts`, copies the
live `/etc/resolv.conf`, and writes the time zone, the Wi-Fi country, the keyboard, the login and the
services.

**Accounts** renames the live account in `/etc/passwd`, `/etc/group`, `/etc/shadow`, `/etc/subuid` and
`/etc/subgid`, and hashes the passwords with SHA-512. Root's entry is always rewritten, locked or with
your password, so the live image's password never reaches the machine. The new home is filled from
`/etc/skel`. An administrator is an account in `wheel`, and nothing else grants the right.

**Theme** writes the files the first login takes its look from:

| File | Holds |
|---|---|
| `/etc/xdg/kdeglobals` | The global theme, `org.kdos.<accent>.desktop` |
| `/etc/xdg/kdosrc` | The desk |
| `/etc/xdg/kwinrc` | `krohnkiteEnabled=true`, on the tiling desk only |
| `/etc/kdos/accent`, `/etc/vtrgb` | The accent of the boot splash and of the text consoles |
| The `sddm` account's home | The login screen's look, from `/usr/share/kdos/greeter/<accent>/` |

It then runs `kdos theme --account <accent>` for `/etc/skel` and for the new home. A failure there is a
warning, and the first login puts it right.

**Slot B** mounts the second root at `/mnt/kinstall-b`, copies slot A into it as it now stands, and
changes the root line of its `fstab`.

**Finish** unmounts the target. On the `wipe` and `beside` plans it also deactivates the volume group and
closes the encrypted container, so that another install from the same session does not meet them.

## Answer files

An answer file holds the installer's answers as `key = value` lines. A line that starts with `#` is a
comment.

```sh
kinstall --save answers.conf                        # the defaults, to edit
kinstall --config answers.conf --dump plan          # what they would do
sudo kinstall --config answers.conf --dry-run --unattended   # rehearse it
sudo kinstall --config answers.conf --unattended    # install
```

**Passwords in an answer file are plain text.** `--save` never writes `password`, `root_password` or
`luks_passphrase`, so you add them yourself. A file that makes an account and has no `password` installs
nothing.

Spaces around a key and a value are trimmed, so a password in a file cannot start or end with a space.

There are two kinds of switch. **Six keys take only `1` or `0`**: `format_esp`, `luks`, `lvm`,
`root_locked`, `alien_apps` and `reboot`. For those, `yes` reads as `0`. The others, marked "yes or no",
are on for `yes`, `true` or `1`.

| Key | Values | Default | Notes |
|---|---|---|---|
| `keymap` | A console keymap name | `us` | Written to `/etc/keymap` |
| `xkb_layout`, `xkb_variant` | An XKB layout and variant, such as `de` or `us,ru` | none | The graphical keyboard. Empty: the layout nearest `keymap` |
| `timezone` | A `TZ` value | `:/etc/localtime` | Keep the default, which follows `/etc/localtime` |
| `timezone_label` | A zone name, such as `Europe/Berlin` | `UTC` | Also sets the formats and the Wi-Fi country |
| `disk` | A whole disk, such as `/dev/nvme0n1` | none | Required, except for a repair |
| `plan` | `wipe`, `beside`, `reuse`, `manual` or `repair` | `wipe` | **Empty or missing, it is `wipe`, which erases the disk.** Any other value is refused. Unattended, `manual` is `reuse` |
| `repair` | Any of `boot`, `check` and `password` | none | What `plan = repair` does |
| `esp` | A partition | none | The EFI system partition, for `reuse` |
| `root` | A partition or a logical volume | none | The root, for `reuse`. For `repair`, either root of the system, when there is more than one system |
| `format_esp` | `1` or `0` | `1` | `0` keeps the ESP on `reuse`. Leave it at `1` on `wipe`, where the install would fail without it |
| `fstype` | `ext4`, `btrfs`, `xfs` or `f2fs` | `ext4` | |
| `swap` | `file`, `partition` or `none` | `file` | On `reuse`, `partition` makes no swap. With two slots, either makes a swap volume |
| `swap_mb` | MiB | `4096` | |
| `luks` | `1` or `0` | `0` | Encrypts the root the plan names. On `reuse` that destroys what is on it |
| `luks_passphrase` | At most 127 bytes | none | |
| `luks_console_ack` | yes or no | no | You can type the passphrase at the boot prompt; see [The keyboard](#the-keyboard) |
| `lvm` | `1` or `0` | `1` | Two slots on LVM, on `wipe` and `beside` |
| `hostname` | At most 63 bytes | `kdos` | |
| `oem` | yes or no | no | See [An OEM install](#an-oem-install) |
| `username` | At most 32 bytes | `kdos` | |
| `fullname` | At most 63 bytes | `KDOS User` | No `:` |
| `password` | At most 127 bytes | none | |
| `admin` | yes or no | yes | Keeps the account in `wheel` |
| `root_locked` | `1` or `0` | `1` | `0` needs `root_password` |
| `root_password` | At most 127 bytes | none | Used only with `root_locked = 0` |
| `autologin` | yes or no | no | Refused without `luks = 1`, and with `oem` |
| `autologin_lock` | yes or no | yes | With `autologin`: start behind the lock screen |
| `screen_reader` | yes or no | The live session's | Orca speaks from the login screen on |
| `theme` | An accent name | `bone` | An unknown name is refused |
| `desk` | `kdos`, `dock` or `tiling` | `kdos` | An unknown name is refused |
| `alien_apps` | `1` or `0` | `1` | Copies the live session's boxed applications, for an account named `kdos` |
| `groups` | Native group ids, or `none` | `none` | See [Native groups](#native-groups) |
| `ports` | Native port names, or `none` | `none` | Single ports beside the groups, at most 1,024 |
| `apps` | Boxed group and application ids, or `none` | `none` | See [The applications step](#the-applications-step) |
| `services` | Service names | `networkmanager bluetooth alsa cups` | A service you do not name is turned off, so an empty value turns all five off |
| `reboot` | `1` or `0` | `1` | Restart when an unattended install has worked |

Lists are separated by spaces.

The services are `networkmanager`, `bluetooth`, `alsa`, `cups` and `sshd`. One that is off gets an empty
file `/etc/service.disabled/<name>`. `cups` also covers `cups-browsed` and `ipp-usb`. Turning `sshd` on
does not open port 22; see [firewall](daemons.md#firewall). The system's other services cannot be turned off
here.

### The login

The installed machine shows the login screen. `autologin` is accepted only on an encrypted root, where
the disk passphrase has already asked who is there. It is written to
`/etc/sddm.conf.d/kde_settings.conf`, which System Settings' Login Screen page edits too.

`autologin_lock` is a separate file, `/etc/kdos/autologin-xdg/kscreenlockerrc`, read by an automatic
login alone. Turning automatic login off later therefore leaves no session starting locked.

The serial console `ttyS0` asks for a login. The live medium logs root in there with no password, and the
installer removes that from the target's `/etc/inittab`.

### The keyboard

One choice sets both the console keymap and the graphical layout.

With only `keymap`, the login screen and the session take the layout nearest it. With only `xkb_layout`,
the console gets the keymap that types the most of its characters on the same keys: German gives
`de-latin1-nodeadkeys`. A layout with no match gives `us`.

The layout is written to `/etc/kdos/xkb.conf` and `/etc/xdg/kxkbrc`. `kdos-settingsd` rewrites both when
the system's layout changes.

**The disk passphrase is typed on the console keymap.** With `luks = 1` and an XKB layout, the install is
refused when the keymap types a character of the passphrase on another key, or when that cannot be
judged, as on a layout that is not Latin. This command lists the characters that differ:

```sh
kinstall --config answers.conf --dump keymap
```

Choose another passphrase, or set `luks_console_ack = yes` once you know it can be typed there. There is
no recovery key.

### An OEM install

`oem = yes` installs a machine for somebody else. No account is made, the live account is removed, and
root stays locked unless you give a root password.

`/etc/plasma-setup-done` is left absent. While it is, the boot step `/etc/init.d/62_plasma-setup.sh`
starts Plasma's first-start wizard, which makes the first account, an administrator, and then writes the
file.

### The screen reader

When Orca is on in the live session, the installed machine speaks from its login screen on.
`screen_reader` in an answer file overrides that, and `--dump plan` says which it is.

The installer writes `[ScreenReader] Enabled=true` into `~/.config/kaccessrc` of the `sddm` account and of
the new account, or into `/etc/skel` on an OEM install. To change it later, see
[Installing with speech](../02-user-guide/accessibility.md#installing-with-speech).

### Fallbacks, and how an unattended run ends

Every install passes two checks before anything is written. The wizard, the window, `--dump plan` and the
Prepare step all use them, so no front end accepts what another refuses.

**The answers check** refuses:

- no disk, or a plan, accent or desk that does not exist;
- a value over its limit. It is never shortened;
- a malformed hostname, user name, full name, time zone or XKB layout;
- a user name [the system holds](#names-the-system-holds);
- a missing password, passphrase or root password;
- a passphrase the boot prompt cannot be trusted to type;
- a `reuse` plan with no `esp` or `root`, or a swap size of zero;
- a locked root with no administrator;
- automatic login without encryption, or on an OEM install.

**The target check** holds the answers against the machine and refuses:

- a disk that is not there, is the boot medium or a copy of it, is read-only or is too small;
- encryption with a swap partition beside one root, where memory would be written unencrypted;
- encryption without `cryptsetup`, or LVM without `lvm`;
- a swap that does not fit beside one root;
- a volume group named `kdos` on another disk, or on any disk for `beside`;
- on `beside`, what [Beside another system](#beside-another-system) lists;
- on `reuse`:
  - an ESP and a root that are the same partition;
  - a partition that something holds open, that is mapped to another device, or that is the BIOS boot
    partition;
  - an ESP kept without a FAT filesystem;
  - a root that is an ESP, an LVM physical volume, or too small for the system, its swap file and 2 GiB;
  - on a machine started in legacy BIOS mode, a GPT disk with no BIOS boot partition.

**Some mistakes do not stop an install**, so check the file with `--dump plan` first:

- an unknown key is ignored, and its setting keeps the default;
- an unknown `fstype` becomes `ext4`, and an unknown `swap` becomes `none`;
- an unknown name in `groups`, `ports` or `apps` is dropped;
- a list over its limit, 8 KiB for `ports` and 1 KiB for `groups` and `apps`, loses the names past it.

Each ignored key and dropped name is printed on standard error and written to the log.

**How a run ends.** An unattended run always ends by itself, five seconds after the last step. An install
that worked restarts the machine, or exits 0 with `reboot = 0`. A failed one exits 1 whatever `reboot`
says, prints the reason, and leaves the live session up. A `--dry-run` and an `--events json` run never
restart.

### Names the system holds

A user name is refused when it is already an account or group of the live system, when `/ports/accounts`
gives it a number (so that a program installed later finds its name free), or when it is a fixed name
such as `root`, `nobody` or `sddm`. `kinstall --dump look` prints the list.

## Checking before installing: the dumps

```sh
kinstall --dump probe [--json]
kinstall --config answers.conf --dump plan [--json]
```

A dump prints to standard output and installs nothing. **None prints a password.**

| Dump | Prints |
|---|---|
| `probe` | The machine: firmware, memory, every disk and partition, why a disk is refused, and the sizes an install needs. Use it for a bug report |
| `plan` | What the answers would do: the first refusal, the steps and the ones skipped, the partitions, the `mkfs` command, the root's `fstab` line, the swap, the services and the applications |
| `apps` | The native and boxed groups, which are ticked and why, with sizes |
| `resolve` | Every package the chosen native groups and ports would install, what needs it, its size, and the space left |
| `look` | The accents, the desks and the reserved user names |
| `keymap` | The console keymap of the boot prompt, and the characters it types on other keys |
| `repair` | The KDOS systems on the disks, and the encrypted partitions still locked. Root only |

**Run `probe` and `plan` as root for the full answer.** As an ordinary user they read what they may from
udev's database, and they miss LVM volume groups that are not active. `plan` then says so in
`not checked`. As root they activate every volume group first.

`resolve` reads the release's package index from `/run/kinstall/binhost`. As root, `resolve` and `probe`
fetch it when it is missing and there is a network. With no index, the list comes from the recipes and
every size is unknown.

**The JSON of `probe`** has these sizes at the top:

| Key | Holds |
|---|---|
| `install_bytes` | What the copy takes, every hard link counted |
| `copy_system_bytes`, `copy_store_bytes` | What the copy writes. Null with `--payload-kb` |
| `need_bytes` | What a disk must hold |
| `ab_need_bytes` | What two slots need |
| `root_need_bytes` | What a reused root must hold |
| `memory_kb`, `memory_low_kb` | The memory, and the line under which a front end warns |

Each disk has `fits` and `problem`, `ab_fits` for two slots, and `free` for the space the `beside` plan
would use. It also has `boot_copy`, `windows` and `bitlocker`, and for a whole-disk signature `fstype`,
`label`, `vg` and `iso_image`. A partition with `remap` answers for another device, such as Ventoy's boot
partition, and is never offered.

**The JSON of `plan`** carries `refused`, `not_checked`, `swap_problem`, `root_free_bytes`,
`root_low_bytes`, `screen_reader`, `keymap`, `apps`, `groups` and `ports`. Three values say how the native
programs arrive:

| Key | True when |
|---|---|
| `binhost` | A package server is named |
| `network` | The machine has a default route on a live link |
| `medium` | The packages are on the boot medium or a mounted stick or disk |

**The JSON of `apps`** lists each boxed group with its `members`, and the native groups in `native`, each
member with `name`, `desc`, `bytes` and `present` (already in the live system). A size that is not known is
null, never 0.

**The JSON of `resolve`** has:

- `source`: `index` or `recipes`;
- `packages`: each with `name`, `version`, `picked`, `needed_by`, `download` and `installed`;
- `download`, `installed` and `free_after`: the totals. `free_after` is below 0 when the packages do not
  fit;
- `refused`: the ports the package server cannot provide, with the reason;
- `boxed`: the boxed applications, which install nothing now.

## Trying it without installing

```sh
sudo kinstall --dry-run
```

A dry run goes through the wizard and every step, logs each command, and runs none. It still needs root,
and it still adds to `/var/log/kinstall.log`. **Open cfdisk** is disabled, because `cfdisk` would write a
real table. A fact that only a real install produces, such as the new root's UUID, is logged as not read.

## The filesystem table

Each filesystem choice sets the `mkfs` command, the `fstab` line and the way the swap file is made:

| Filesystem | `mkfs` | Mount options | `fstab` pass | Swap file made with |
|---|---|---|---|---|
| `ext4` | `mkfs.ext4 -F -L` | `defaults,noatime` | 1 | `fallocate` |
| `btrfs` | `mkfs.btrfs -f -L` | `defaults,noatime,compress=zstd:3` | 0 | `btrfs filesystem mkswapfile` |
| `xfs` | `mkfs.xfs -f -L` | `defaults,noatime` | 0 | `dd` |
| `f2fs` | `mkfs.f2fs -f -l` | `defaults,noatime` | 0 | `dd` |

- **Only ext4 is checked at boot.** The others have no checker worth running then. The home volume of an
  ext4 install has pass 2.
- **A swap file made the wrong way fails at the next boot, with no message.** btrfs needs a file that is
  not copy-on-write and not compressed, and xfs and f2fs may refuse one made with `fallocate`. Where
  `fallocate` or `btrfs` is missing, `dd` is used.
- **f2fs is a kernel module**, so the initramfs must carry it. The list is in
  `script/phases/70_image/090_initramfs.sh`. A root the initramfs cannot mount installs and does not boot.

A filesystem whose `mkfs` is missing is listed as `no mkfs on this image`, and Prepare refuses it.

## Beside another system

`plan = beside` puts KDOS in the largest free space and keeps every partition on the disk. How to make
that space is in [Installation](../02-user-guide/installation.md#beside-another-system).

It is refused, before anything is written, when:

- the machine started in legacy BIOS mode;
- the disk has an MBR table, or a *hybrid* one that is GPT and MBR at once;
- either copy of the GPT is damaged, or two entries overlap;
- fewer than three entries of the table are free;
- the free space is too small for the install;
- a volume group named `kdos` exists on any disk.

KDOS gets a 512 MiB ESP of its own, `KDOS EFI`, and then `KDOS swap` if you asked for a partition beside
one root, and `KDOS`. It never shares Windows' ESP, which is too small for two slots' kernels.

The Partition step reads the table again and stops if it has changed. It saves a copy to
`/run/kinstall/partition-table.sfdisk`, appends its entries, and then checks that every older entry is
byte for byte the same before it formats anything.

Leaving the installer after a failure removes the added partitions, and so does a failed unattended run.
After an install that worked, the saved table is at `/var/lib/kdos/partition-table-before.sfdisk` on the
new system.

## Repairing an installed system

A repair puts an installed KDOS right without installing it again. Choose **Repair** on the Welcome page,
or use an answer file:

```
plan = repair
repair = boot check password
username = ann
password = the new one
```

The installer looks for KDOS roots on every disk, mounting them read-only. The two slots of one machine
are one system. An encrypted system is opened with `luks_passphrase`. Name the system with `root =` when
more than one is found.

A repair has six steps of its own:

| # | Step | Does |
|---|---|---|
| 1 | Prepare | Checks the answers, unmounts the system, and drops the saved session of a hibernated one |
| 2 | Check | With `check`: runs `e2fsck -f -p`, `xfs_repair`, `fsck.f2fs -a` or `btrfs check` (which only reads) on the roots and the home, and `fsck.vfat -a` on the ESP |
| 3 | Mount | Mounts the roots and the ESP |
| 4 | Bootloader | With `boot`: see below |
| 5 | Password | With `password`: sets the account's password in both slots |
| 6 | Finish | Flushes and unmounts |

**A hibernated system loses its saved session**, and anything not saved to a file with it. Waking it after
a repair would damage its filesystems. Start and shut down a machine that still can, before you repair it.

Damage that a checker would have to choose about stops the repair, and the message names the command to
run. In a slot that holds no system it is only a warning.

An account made after the other slot was last filled is not in that slot, which is a warning. KWallet
still opens with the old password.

**What `boot` rebuilds:**

- Limine's loaders, the firmware's boot entry, and the disk's BIOS boot code. The boot code is left alone
  when it belongs to another system: on a UEFI machine whose disk holds Windows, and on any machine
  where KDOS was installed with the `beside` plan;
- `EFI/kdos/bootstate`, only when it is missing, torn or names a filesystem that is not there. The slot
  confirmed last becomes the active one. A slot B with no filesystem is left out, with a warning;
- `limine.conf`, only when no KDOS entry in it starts. A working menu keeps your edits;
- each slot's kernel and initramfs, from that slot's own `/boot`. The repair fails when the active slot's
  cannot be written; the other slot's is a warning.

The ESP is the one the system's `/etc/fstab` names, or else the disk's only one. An empty ESP is
formatted. One that looks damaged and is not empty may hold another system's loader, so the repair stops
and names the commands. Another system's files are left alone, except that `EFI/BOOT/BOOTX64.EFI` becomes
Limine's.

## A root on LVM

The `wipe` and `beside` plans put the root on LVM by default, which is what gives the machine two slots.
The `reuse` plan can use a logical volume that already exists.

The volume group is named `kdos` and has one physical volume. The ESP and the BIOS boot partition stay
plain partitions. With encryption the group is inside the LUKS container, so one passphrase opens all of
it. At boot the initramfs activates every group before it looks for the root; see
[Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups).

### The A/B layout

| Volume | Size | Mounted at |
|---|---|---|
| `root_a` | One slot | `/` when slot A runs |
| `root_b` | One slot | `/` when slot B runs |
| `swap` | `swap_mb`, for a file or a partition alike | — |
| `home` | The rest | `/home`, by both slots |

A slot is the larger of one and a half times the system, and 30% of the room left by the swap. It is at
least 11 GiB and rounded up to a whole GiB. That is room for the next release with one large native group
installed, such as `office`. Every native program installed later goes into the slot too.

The layout is used when two slots, the swap and a home of at least 4 GiB fit, the home also holding any
boxed applications that are copied. That needs a disk of about 26.5 GiB with no swap and 30.5 GiB with the
default 4 GiB swap. On a smaller disk `root_a` takes the whole group, with no `home` volume and the swap as
a file.

Both slots share the home volume, and with it the pack store, `/home/.kdos/packs`. An update replaces a
slot whole, so packs kept inside one would be lost at the switch.

### Volume-group name clashes

Two groups cannot both be called `kdos`. A group of that name on another disk is refused before anything
is erased, because `vgcreate` would otherwise fail afterwards. Rename it with `vgrename`, or untick **Two
system slots**.

Only root sees a group that is not active. A plan made as an ordinary user says `not checked`.

### Listing volumes for the reuse plan

The root list holds the disk's partitions and then every logical volume on the machine, named `vg/lv`,
whichever disk it is on. Thin and cached volumes are offered; their internal volumes are not. A volume of a
group that is not active does not appear until root activates it, which the installer does when it starts.

## An encrypted root

With encryption the Format step runs this on the root partition and opens it as `/dev/mapper/kdosroot`:

```sh
cryptsetup luksFormat --type luks2 --batch-mode --key-file=-
```

The passphrase goes in on standard input, never as an argument, which every process could read. No cipher
is named, so the container has `cryptsetup`'s defaults; see
[How the disk is encrypted](../02-user-guide/installation.md#how-the-disk-is-encrypted).

The boot entries carry two UUIDs, and they are different things:

- `cryptdevice=UUID=<container>:kdosroot` names the container;
- `root=UUID=<filesystem>` names the filesystem inside it, which exists only once the container is open.

The container is also recorded for each slot in the boot state, as `crypt_a` and `crypt_b`.

The passphrase is asked for at every boot, and there is no recovery key. The prompt uses the console keymap
in `EFI/kdos/keymap` on the ESP, because `/etc/keymap` is still locked then.

## The applications step

The medium carries the base system. Applications beyond it come in two ways:

- **Native groups** are ports the release's package server holds prebuilt. They are installed during the
  install.
- **Boxed groups** are applications that run in containers. They are recorded, and built after the first
  login.

`groups` and `apps` are separate keys because ids such as `office` name one of each. The groups and what
they hold are in [Groups](../02-user-guide/applications.md#groups).

### Native groups

The groups are read from `/ports/groups`. A port that is already in the live system is copied with it, so it is
neither downloaded nor recorded. None is ticked, except the language group that the keyboard or
the time zone points at:

| Group | Layout | Time zone |
|---|---|---|
| `lang-zh` | `cn`, `tw` | `Asia/Shanghai`, `Asia/Urumqi`, `Asia/Hong_Kong`, `Asia/Macau`, `Asia/Taipei` |
| `lang-ja` | `jp`, or the keymap `jp106` | `Asia/Tokyo` |
| `lang-ko` | `kr` | `Asia/Seoul`, `Asia/Pyongyang` |
| `lang-in` | `in` | `Asia/Kolkata` |

An answer file with a `groups` line gets only what it names.

The Packs step takes the package index of the medium's own release, then installs each group and each
single port into the target:

```sh
kdos update fetch --binhost-only
kdos update install --prebuilt --keep <MiB> --root /mnt/kinstall <name>
```

The package server, or *binhost*, is the first of these that is found: `binhost =` in
`/etc/kdos/update.conf`, `$KDOS_UPDATE_BINHOST`, the
[offline media](../03-architecture/packaging.md#the-offline-media), and the release named in `/ports/TREE`.

`--keep` is the space left free on the target: 128 MiB, and the swap file's size when there will be one. A
group that does not fit is refused before any of it is downloaded. The packages join the new system's world
set, so it updates them like anything else installed on purpose.

**A group that cannot be installed does not stop the install.** It is written to
`/var/lib/kdos/groups-pending` on the target, with a warning. That happens when there is no network, the
medium names no package server, the index cannot be fetched, the group does not fit, or its command fails
or is silent for 30 minutes. Install what was recorded with:

```sh
sudo kdos update install --pending
```

The warnings give the command as `su -c '<command>'` when the account is not an administrator.

### The firmware step

The base carries the firmware of common graphics, Wi-Fi and sound devices. This step installs what else the
machine's own devices ask for, from the same package index:

```sh
kdos firmware sync --root /mnt/kinstall
```

It never fails the install. When it cannot finish, a warning says to run `sudo kdos firmware sync` after the
first boot.

### How the applications arrive

The boxed catalogue is `/usr/share/kdos/appstore/catalogue`, or `/mnt/iso/appstore/catalogue` on the medium
where the live root has none. None of its groups is ticked, because each application is a large download.

In an answer file, `apps` takes group ids and single application ids, such as `office app.scribus`. The
selection is written to `/var/lib/kdos/apps-pending`, and the first login offers to build it. From a
terminal:

```sh
kdos app install --pending
```

The installer builds none itself, because `kdos-appbox` would write into the live session's store, which
ends with the medium. To bring applications from another machine, run `kdos-appbox import` on the installed
one; see [export and import](kdos-appbox.md#export-and-import).

## What the bootloader step writes

Everything the bootloader reads is on the [ESP](../06-reference/glossary.md#esp), because Limine reads only
FAT and ISO 9660.

| Path on the ESP | What it is |
|---|---|
| `EFI/BOOT/BOOTX64.EFI`, `EFI/BOOT/BOOTIA32.EFI` | Limine for 64-bit and 32-bit UEFI |
| `limine-bios.sys` | Limine's BIOS second stage |
| `limine.conf` | The boot menu |
| `EFI/kdos/a/vmlinuz`, `EFI/kdos/a/initramfs.cpio.gz` | Slot A's kernel and initramfs. Slot B's are in `EFI/kdos/b/` |
| `EFI/kdos/a/release` | The version slot A holds, from `/etc/kdos-release`. Slot B has one too |
| `EFI/kdos/bootstate` | Which slots exist and which is active |
| `EFI/kdos/keymap` | The console keymap for the passphrase prompt |
| `EFI/kdos/font.bin`, `EFI/kdos/wallpaper.png` | The menu's typeface and picture |
| `EFI/kdos/memtest.efi` | memtest86+ |

A failed copy of a loader that is needed, or of a kernel, stops the step. A failed copy of the 32-bit
loader, the typeface, the picture or memtest86+ is a warning.

**The menu** waits ten seconds and starts the first entry. Its colours are the accent's. Each KDOS entry's
command line begins with:

```
kdos_slot=a bootstate=UUID=<ESP> [cryptdevice=UUID=<container>:kdosroot] root=UUID=<root>
```

| Entry | The command line goes on |
|---|---|
| `KDOS <version>` | `rw console=tty0 quiet loglevel=3 vt.global_cursor_default=0` |
| `KDOS <version> (verbose)` | `rw console=tty0 loglevel=7` |
| `KDOS <version> (single user)` | `rw console=tty0 loglevel=7 single` |
| `KDOS <version> (slot B)` | As the first, with slot B's kernel and root |
| `Memory Test (memtest86+)` | UEFI only |

The single-user entry needs a root password. With root locked it gives no shell, and the boot goes on to
the normal system.

**The boot state** is:

```ini
slot_a   = <slot A's root filesystem UUID>
slot_b   = <slot B's root filesystem UUID, or empty with one root>
crypt_a  = <LUKS container UUID, or empty>
crypt_b  = <the same container with two slots, or empty>
active   = a
try      =
attempts = 0
```

After the install `kdos-bootctl` maintains this file and the KDOS entries of the menu; see
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection). Entries for other systems are
added by `kdos-bootctl loaders`, which the installer runs once.

**Room for a second slot.** On a machine with one root the installer warns when the ESP has no room for a
second kernel, as on a reused 100 MiB ESP.

### Both firmwares

The installer writes what UEFI and legacy BIOS each need, whichever this machine used, so that the disk
starts on both. The `beside` plan is the exception: it leaves the disk's BIOS boot code to the system that
was there first, so KDOS starts on UEFI only. `limine bios-install` puts the BIOS second stage here:

| The disk | Second stage goes |
|---|---|
| Erase plan | The 1 MiB BIOS boot partition |
| Reused GPT disk with a BIOS boot partition | That partition |
| Reused MBR disk | The gap after the boot sector |
| Reused GPT disk without one, or the `beside` plan | Nowhere: KDOS starts on UEFI only |

On a machine started in legacy BIOS mode, a failure here stops the install, because that machine has no
other way to start the disk. On a UEFI machine it is a warning, and Limine's own `error:` lines are in the
log. Without `BOOTIA32.EFI`, a warning says the disk will not start on 32-bit UEFI.

### The NVRAM boot entry

On UEFI the installer adds a firmware boot entry named `KDOS` with `efibootmgr`. It names the loader that
this firmware can run, and the partition the ESP is really on.

Old entries named exactly `KDOS` are deleted first, when they point at the ESP being written or at a
partition that is not there. An entry for a KDOS on another disk is kept.

When the entry cannot be made, the disk still starts through the removable-media path, `EFI/BOOT/`.

## The event stream

```sh
kinstall --config answers.conf --unattended --events json
```

This installs with no screen and prints one JSON object per line, for another program to follow. The first
line is the plan and the last is the result:

```text
{"t":"plan","steps":[<step>, …]}           the plan, one <step> per step
{"t":"S","step":4,"title":"Copy system"}   a step begins
{"t":"K","step":1}                         a step is skipped
{"t":"P","step":4,"frac":0.42}             its progress, -1 unknown
{"t":"N","step":4,"text":"1.2G copied …"}  its one-line note
{"t":"L","text":"$ mkfs.ext4 …"}           a log line
{"t":"W","text":"…"}                       a warning; installing goes on
{"t":"F","step":9,"text":"…"}              the failure, with its reason
{"t":"D"}                                  every step finished
{"t":"exit","status":0}                    the last line, always
```

A `<step>` is:

```text
{"index":0,"title":"Prepare","detail":"…","state":"pending","weight":3}
```

`weight` is the time the step is expected to take, in tenths of a second, for a bar over the whole install.
Take a missing weight as 1.

- The process exits with the status in the last line: 0 for a finished install, 1 for a failed one, and 2 for
  answers refused before anything was written. The reason is in an `F` line, whose step is -1 for status 2.
- Each line is whole, flushed and valid UTF-8, and nothing else reaches standard output.
- The copy's progress comes at most every 100 ms.
- **Closing the pipe does not stop the install.** It goes on to its end, and the log has the rest.
- It never restarts the machine.

## The graphical installer

**Install KDOS** is a window over `kinstall`. It learns about the machine from the dumps and installs by
running `kinstall` as root, so the two cannot disagree.

### Running the graphical installer

Open **Install KDOS** from the Start menu, or type its name in the live session's terminal:

```sh
kdos-installer-gui
```

It takes no options. Nothing is written to a disk before you press **Install…** or **Repair**.
It then runs `kinstall` as root through `pkexec`, with no password on the live medium.

- One installer runs in a session. Started again, it raises the open window and exits.
- Alt+Left and Alt+Right go back and on. **Quit** closes the window before the install starts; once
  `kinstall` is writing, the window stays open until it ends.
- The log is `/var/log/kinstall.log`.
- The exit status is 0 when the window closes, whatever the install did, and 1 when the window could
  not be drawn.

To install from a terminal or from a file of answers, use `kinstall`: see [Synopsis](#synopsis).

### What its pages show and check

The pages are Welcome, Keyboard, Disk, Encryption, Account, Look, Applications, Summary, Install and Done.
[Installation](../02-user-guide/installation.md#installing-from-the-desktop) goes through them. These points
differ from the terminal wizard:

- **Keyboard** asks for the graphical layout and applies it to the live session at once. The console keymap
  follows from it.
- **Disk** offers `wipe`, `beside` and `reuse`, and **Partition Manager…** in place of `cfdisk`. It reads the
  disks again each time you open the page.
- **Encryption** judges the passphrase against the boot prompt's keymap as you type, and holds **Next** until
  you change it or tick *I can type this passphrase at the boot prompt*.
- **Applications** lists single programs as well as groups, and shows every package they bring. A program
  another one needs is ticked and locked. What the package server does not hold is listed under *Not installed
  now*, and is recorded for later. The sizes come from the package index that the first look at the
  disks fetched, so after joining a network press **Look Again** on the Disk page.
- **Summary** shows `kinstall`'s own plan, and its refusal if there is one.
- **Install** shows the steps beside a console of every command. The console shows the newest 20,000 lines,
  and **Save Log…** saves all of them.
- There is no page for the services. They keep their defaults.
- A password or passphrase that starts or ends with a space is refused, because an answer's ends are trimmed.

The screen reader hears each page, step, warning and failure. It reads the console only when you move through
it.

**When it asks for permission.** The window runs two commands as root through `pkexec`, under the polkit
action `io.kdos.installer.run`:

```sh
pkexec /usr/bin/kinstall --config - --dump probe|plan|repair --json
pkexec /usr/bin/kinstall --config - --unattended --events json
```

Where permission for a dump is refused, the window runs it as the session's user.

The answers, with the passwords, go in on standard input and never into a file. On the live medium
`/etc/init.d/63_live-installer.sh` installs the **Install KDOS** entry and a polkit rule that grants this
action with no password. Neither is copied to the installed system, where the program asks for an
administrator's password.

**When it fails.** "Permission to install was not given." means the request was refused or cancelled, and
nothing was written. Any other failure shows `kinstall`'s reason and leads back to the Summary, or to the
Repair page for a repair.

## How it is built

`kinstall` links `kinstall-core`, `libkbase`, `libktui` and `libkcolor`, compiled from source into the
binary, and the C library. It links nothing else, so that it can be cross-compiled in the bootstrap phase and
exist on every tree from the first bootable image on. **A new dependency means moving its build to a later
phase.**

It is built twice, and both builds compile the same files: every `.c` of `src/system/kdos-installer` and
`src/system/kinstall-core`, and `catalogue.c` of `kdos-appbox`, reached through links in the port's directory.

1. `script/phases/10_bootstrap/130_kinstall.sh` builds it first, and no package owns that copy. The step is
   skipped while `build/mark/bootstrap/kinstall` exists, so an edit does not reach it until you remove the
   marker or name the step with `--steps 10_bootstrap:130_kinstall.sh`.
2. `41_system` builds the `kdos-installer` package, which takes over `/usr/bin/kinstall`. This is the copy the
   image carries. An edit to any of those sources rebuilds it.

`kdos-installer-gui` is a port of its own, built with CMake in the desktop phase.

`kinstall-core` is compiled without `libktui` on its include path, so drawing code in the backend fails the
build.

| File in `kinstall-core` | Owns |
|---|---|
| `probe.c` | Reading the disks, filesystems, volume groups, catalogue and groups |
| `conf.c` | The defaults, the answer file, both checks, the services, the filesystem table and the slot size |
| `install.c` | The install steps |
| `gpt.c` | Reading the partition table for the `beside` plan |
| `repair.c` | The repair |
| `desktop.c` | The files for SDDM, the look and the keyboard |
| `medium.c` | Finding the offline media |
| `dump.c`, `resolve.c`, `events.c` | The dumps, the package list, and `--events json` |
| `kinstall-core.h` | The shared types, sizes and limits |

The wizard's pages are in `kdos-installer/pages.c`, and its command line and event loop in `main.c`.

**The install runs in a child process.** It reports to its parent over a pipe, one line per event, each
starting with the letter the event stream uses. The screen therefore keeps drawing during a long copy. No
command goes through a shell.

**No file is copied to the ESP with its owner preserved.** FAT has no owners, so each file would fail with an
error that looks like a bootloader fault.

To check a change, run `testing/selftest.sh`. It rehearses answer files, the two checks, the slot sizes and
recorded copies, and `testing/fixtures/kinstall/` holds its disk images and traces. A real install onto a
virtual disk is `testing/install-to-disk.sh`; see
[The other harnesses](../05-developer/testing.md#the-other-harnesses).

## See also

- [Installation](../02-user-guide/installation.md): using the installer, page by page
- [Boot and init](../03-architecture/boot-and-init.md): what boots the system it writes
- [The daemons](daemons.md): `kdos-settingsd`, which keeps the clock and keyboard files afterwards
- [The security model](../03-architecture/security-model.md): who is asked for a password, and when
- [Packs and boxes](../03-architecture/packs-and-boxes.md#the-catalogue): the catalogue of boxed applications
- [Testing](../05-developer/testing.md): the installer's tests

<!-- book-nav -->
---

*Part IV — Programs, chapter 27.* Previous: [26. The daemons](daemons.md) · [Contents](../README.md) · Next: [28. The kdos command](kdos-command.md)
