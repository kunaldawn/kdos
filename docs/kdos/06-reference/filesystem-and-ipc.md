# Filesystem and IPC

Look here to find out what a file on a KDOS system is, which program wrote it, and how to talk to
KDOS's programs from a script. The page lists the paths KDOS owns, its sockets and D-Bus names, the
files one program writes for another, and the environment variables that change behaviour.

What the keys of a configuration file mean is in [Configuration](configuration.md). The source tree is
in [Repository layout](repository-layout.md), and the words are in the [Glossary](glossary.md).

## The target filesystem

The paths below are those of an installed or live system. In your home directory, `~/.config`,
`~/.local/share`, `~/.local/state` and `~/.cache` stand for `$XDG_CONFIG_HOME`, `$XDG_DATA_HOME`,
`$XDG_STATE_HOME` and `$XDG_CACHE_HOME` when those are set. Three paths ignore the variables and are
always under your home directory: `~/.config/kdos/boxes/`, `~/.config/kdos/a11y` and
`~/.local/share/kdos/packs/`.

`~/.local/share/kdos/boxes/` is found both ways. A private home goes under `$XDG_DATA_HOME` when it is
set, and a box's writable layer is always under your home directory.

### `/etc/kdos/` — machine configuration

| Path | Holds | Shipped |
|---|---|---|
| `menu.conf` | The *routes*: a name for each place in the system, and the command that opens it | yes |
| `packd.conf` | How many old versions of each pack to keep (`retain = 1`) | yes |
| `zram.conf` | Size and algorithm of the compressed swap | yes |
| `xkb.conf` | The graphical keyboard layout | yes, empty |
| `timers.d/` | The system's periodic jobs | `10-update-check.timer`, `20-fstrim.timer` |
| `user-services/` | The services that run as each user, `NN_name.sh` | `10_dbus`, `15_ssh-agent`, `20_pipewire`, `21_wireplumber`, `22_pipewire-pulse`, `25_mpd`, `30_timers`, `40_boxes` |
| `user-services/timers.d/` | Periodic jobs that run as each user | `40-box-gc.timer` |
| `keys/` | Trusted keys for host packages, the binhost, slot images and the release index | `kdos-binhost.pub`, `kdos-release.pub` |
| `keys/packs/` | Trusted keys for application packs | `kdos-packs.pub` |
| `keys/tree/` | Trusted keys for the ports tree | `kdos-release.pub` |
| `update.conf` | Where `kdos update` looks, and what a new slot keeps | no: create it |
| `accent` | The machine's accent, used before anyone logs in | yes |
| `season` | Present while the winter look is on the splash and login screen | no |
| `autologin-xdg/` | Makes an automatic login start locked. The installer writes it for one account on an encrypted disk | no |
| `chroot.env` | The compiler flags `kdos update apply --source` builds with | yes |

`25_mpd` starts nothing until the `mpd` package is installed and there is an `mpd.conf` in
`~/.config/mpd/`, `~/.mpd/` or `/etc/`, or a `~/.mpdconf`.

Beside it in `/etc` are:

- `kdos-release`, the version and slot of this root. An update replaces it.
- `locale.conf`, `keymap`, `hostname`, `machine-info` and `localtime`, which `kdos-settingsd` writes;
- `sddm.conf.d/`, `elogind/` and `turnstile/`, which configure the login;
- `kpkg.conf`, the package manager's settings;
- `udisks2/mount_options.conf`, the options a stick or disk is mounted with;
- `modules-load.d/`, the kernel modules loaded at boot. `kdos-ntsync.conf` there makes `/dev/ntsync`,
  which Wine uses.

KDOS's kernel settings are in `/usr/lib/sysctl.d/10-kdos.conf`. Put yours in `/etc/sysctl.d/`.

### `/var/lib/kdos/` — state written by the system

| Path | Holds | Written by |
|---|---|---|
| `packs/` | The installed packs, `<id>.kpack`. On an installed machine this is `/home/.kdos/packs`, which both slots share | `kdos-packd` |
| `packs/staging/` | Where a pack is put before it is installed. Any user may write here | you, and the store |
| `packs/mnt/` | Where packs are mounted | `kdos-packd` |
| `packs/pack-manifest` | Every graft made, so that removing one is exact | `kdos-packd` |
| `packs/pack-manifest.ungrafted` | Grafts the other slot still has to remove | `kdos-packd` |
| `world` | The packages you installed on purpose, one to a line. Every update installs them in the new slot too | `kdos update install`, Discover |
| `origin` | Whether each package arrived `prebuilt` or from `source`. An update fetches it the same way again | `kdos update` |
| `dropped` | Packages from `world` that the running release has no port for | `kdos update apply` |
| `update.json` | What the last update check found. Discover and the notices read it | the nightly check, `kdos update` |
| `update.state` | How the last fetch and the last apply ended | `kdos update` |
| `update.state.lock` | Held while an update runs, so that two cannot | `kdos update` |
| `update.state.sig` | The signature of the ports tree in place, so that it is not fetched again | `kdos update fetch` |
| `binhost/` | The signed package index, the release index, and the software catalogue | `kdos update fetch` |
| `image/` | The manifest of the slot image this root came from, and in `offer/` the newest one on offer | `kdos image unpack`, `kdos update fetch` |
| `data-shared` | The state of each directory the two slots share | `kdos-bootctl carry-data` |
| `data-held` | What was copied from the other slot | `kdos-bootctl carry-data` |
| `data-notes` | What you should know about that copy. It is shown at boot and by `kdos update check` | `kdos-bootctl carry-data` |
| `etc-kept` | The `/etc` files of yours that have a new default beside them as `.kdos-new` | `kdos-bootctl settle` |
| `services-carried` | Marks that the other slot's services were switched on here | `kdos update apply`, `kdos-bootctl` |
| `loaders-searched` | That other systems' boot loaders were looked for | `kdos-bootctl mark-good` |
| `groups-pending` | Native software chosen in the installer that is not installed yet. `kdos update install --pending` installs it | the installer |
| `apps-pending` | Boxed software chosen in the installer, offered at the first login | the installer |
| `partition-table-before.sfdisk` | The partition table from before KDOS was added beside another system | the installer |
| `march.ledger` | What `kdos march` measured | `kdos march` |
| `fs-manifest` | Every path that came from KDOS's own `fs/` tree | the build, `kdos-base-files` |

### `/home/.kdos/` — shared by both slots

On a machine with two root slots, some directories belong to neither slot. They are in
`/home/.kdos/data/`, and each start puts them over their usual paths. The list is
`/usr/share/kdos/shared-data`: `/opt`, `/srv`, `/var/krb5kdc`, and under `/var/lib` the data of
containers, Flatpak, libvirt, PostgreSQL, Samba and other servers.

`/usr/local` is not shared. Each update copies the files there that no package owns into the new slot.
Where the new version has a file of the same name, yours is beside it as `<name>.kdos-kept`.

| Path | Holds |
|---|---|
| `packs/` | The pack store |
| `data/` | The shared directories, readable by root only |
| `data/.incoming` | A copy that is not finished yet |
| `data/.kept/<time>/` | Files that were in the way of a shared directory. Nothing deletes them: you do |

See [A/B slots and rollback](../../kfs/16-wiki/ab-slots-and-rollback.md).

### `/usr/share/kdos/` — shipped data

| Path | Holds |
|---|---|
| `appstore/catalogue` | Every application the store can build |
| `appstore/bases` | The distributions a new development box can be made from |
| `alien-apps` | Which command runs each boxed application |
| `webapps.tsv` | The sites Web Apps suggests |
| `windows-programs.tsv` | Which Windows installer is which program, and what does its job here |
| `firmware-map` | Which port ships each firmware file. `kdos firmware sync` reads it |
| `secdb.txt`, `bundled.txt` | The security advisories, and the libraries built into ports. `kdos cve` reads both |
| `reasons/` | What `kdos why` and `kdos explain` print |
| `credits.tsv` | The credits on the About KDOS window |
| `SOURCES` | The written source offer: the repository, the commit and where each source is archived |
| `shared-data` | The directories both slots share |
| `etc-pristine/`, `etc-default/` | The `/etc` files as releases shipped them, by which an update tells a file you edited from a default |
| `accounts-pristine/` | The accounts each release had, so that an update does not bring back one you deleted |
| `xdg/` | KDOS's defaults for Plasma and the KDE programs; see [Configuration](configuration.md#plasmas-files-kdos-ships) |
| `xdg-vm/`, `xdg-live/`, `data-live/` | The defaults that differ in a virtual machine and on the live medium |
| `greeter/<accent>/` | The login screen's files in each accent, and `lock.png`, the lock screen's picture |
| `keycard-groups.conf` | How the key card groups its shortcuts |
| `discover/` | Discover's featured applications, and `debian-exclude`, the packages it does not offer |
| `update/` | The text Discover shows for the system update |
| `installer/` | The graphical installer's data |
| `boot/`, `splash.psf`, `logo.txt`, `kdos.png` | Artwork for the boot menu, the splash and the login banner |
| `memtest86plus/` | The memory tester on the medium |
| `syncthing-offline.xml` | A first Syncthing configuration that stays on your own network |

### The desktop's shared data

KDOS's Plasma components are outside `/usr/share/kdos`. The paths below are under `/usr/share`.

| Path | Holds | Port |
|---|---|---|
| `plasma/look-and-feel/org.kdos.<accent>.desktop/` | The eight global themes | `kdos-plasma-look` |
| `plasma/layout-templates/org.kdos.desk.{kdos,dock,tiling}/` | The three desks | `kdos-plasma-look` |
| `plasma/desktoptheme/kdos/` | The Plasma style | `kdos-plasma-look` |
| `color-schemes/KDOS*.colors`, `konsole/`, `qt5ct/colors/` | The colours for KDE, Konsole and Qt 5 | `kdos-plasma-look` |
| `org.kde.syntax-highlighting/themes/KDOS-*.theme` | The editor colours | `kdos-theme` |
| `wallpapers/KDOS-*/` | The wallpapers | `kdos-wallpapers` |
| `wallpapers/org.kdos.winter.<accent>/`, `plasma/wallpapers/org.kdos.snowfall/` | The winter pictures and the snowfall | `kdos-addons` |
| `icons/KDOS/`, `icons/KDOS-Light/` | The icon themes | `kdos-icons` |
| `sounds/kdos/`, `sounds/kdos-winter/` | The sound themes | `kdos-sounds` |
| `sddm/themes/kdos/` | The login screen | `kdos-sddm-theme` |
| `kwin/builtin-effects/kdos_crt.json` | The Phosphor mode effect | `kwin` |
| `kwin/effects/kdos_{unfold,login,quit,keys}/` | The window motion and the key card | `kdos-kwin-motion`, `kwin-effect-kdos-keys` |
| `kwin/scripts/kdos_{runraise,window_memory}/` | Run-or-raise and window memory | `kwin-script-kdos-runraise`, `kwin-script-kdos-window-memory` |
| `kglobalaccel/org.kdos.*.desktop` | KDOS's global shortcuts | `kdos-tools`, `kwin-script-kdos-runraise` |
| `krunner/dbusplugins/kdos.desktop`, `kdos-library.desktop` | KDOS's results in KRunner | `kdos-runner` |
| `khelpcenter/plugins/kdos.desktop`, `kfs.desktop` | The books in the Help Center, when that is installed | `kdos-doc`, `kdos-kfs` |
| `plasma/plasma-welcome/extra-pages/` | KDOS's pages in Welcome Center | `kdos-welcome` |
| `plasma-systemmonitor/kdos-overview.page`, `kdos.page`, `ksysguard/sensorfaces/org.kdos.meters/` | KDOS's pages in System Monitor | `ksystemstats-kdos` |
| `knotifications6/kdos.notifyrc` | *KDOS Tools*, the name KDOS's notifications are set up under | `kdos-tools` |
| `swcatalog/xml/kdos-ports.xml` | The installed ports, as Discover lists them | written after every install |
| `swcatalog/xml/kdos-debian-exclude.xml` | Hides the packages `debian-exclude` names | the build |
| `fwupd/remotes.d/kdos-snapshot.conf` | The offline firmware list | `fwupd-snapshot` |
| `doc/kdos/`, `doc/kfs/` | The two books as HTML. `sudo kdos update install kdos-kfs` adds the second | `kdos-doc`, `kdos-kfs` |
| `doc/HTML/en/kdos` | A link, by which `help:/kdos/` opens the book | `kdos-doc` |

`/usr/lib/ld-linux-x86-64.so.2` is not a glibc loader. It is a small program that tells you why a
program built for another Linux does not run here, and where to run it.

### `/usr/local/bin/` — session commands and application shims

`/usr/local/bin/` holds `kdos`, `kdos-appbox` with its names `kdos-box` and `xdg-open`, and the session
scripts. The [command index](command-index.md#where-the-commands-live) lists them. Your own
applications get their shims in `~/.local/bin` instead.

`/usr/local/sbin/` holds the two programs `/etc/inittab` starts before anyone logs in: `kdos-getty` and
`kdos-dm`, which runs SDDM.

`/usr/local/lib/kdos/` holds scripts the session shares: `session-common.sh`, `timers.sh`,
`user-timers` and `elogind-run`.

### `/var/lib/kpkg/` — the host package database

`kpkg` records what is installed here. Each directory is a default in `/etc/kpkg.conf`, whose lines
have the form `NAME="${NAME:-default}"`.

| Path | Holds |
|---|---|
| `/var/lib/kpkg/db/<name>` | An installed package and its list of files |
| `/var/lib/kpkg/db/.recipe/<name>` | The recipe hash it was built from |
| `/var/lib/kpkg/db/.pkgsha/<name>` | The SHA-256 of its package file |
| `/var/lib/kpkg/db/.files/<name>` | The SHA-256 and mode of each file, which [`kpkg check`](../03-architecture/packaging.md#checking-an-installed-root) compares |
| `/var/lib/kpkg/db/.facets/<name>` | The development and documentation files left out of it; see [Facets](../03-architecture/packaging.md#facets) |
| `/var/lib/kpkg/db/.needs/<name>` | What it needs to run; see [Run-time needs](../03-architecture/packaging.md#run-time-needs) |
| `/var/lib/kpkg/db/.lock` | Held while a package is added or removed |
| `/var/cache/kpkg/sources/` | Downloaded sources (`SOURCE_DIR`) |
| `/var/cache/kpkg/packages/` | Built packages (`PACKAGE_DIR`) |
| `/var/cache/kpkg/work/` | Build directories (`WORK_DIR`) |

`PORT_REPO`, in the same file, names the directories `kpkg` looks for recipes in, separated by spaces.
The default is the ports tree that every image carries at `/ports`:

| Path | Holds |
|---|---|
| `/ports/core/` | Every upstream port |
| `/ports/src/` | KDOS's own code |
| `/ports/fs/` | The files KDOS ships from `fs/` |
| `/ports/shelves`, `/ports/sources.idx` | The list of shelves, and where each source file is archived |
| `/ports/groups` | The native software groups |
| `/ports/buildonly`, `/ports/buildheaders` | The ports needed only to build others |
| `/ports/accounts` | Every account a port makes |
| `/ports/RELEASE` | The release notes |
| `/ports/TREE` | The commit, its time, and the release |
| `/ports/docs/`, `/ports/script/book/` | The two books and the program that renders them |

`kdos update fetch` replaces the whole of `/ports` with a newer signed tree, so do not keep your own
recipes there.

No image carries the source files. A build on your machine downloads each one, unless the medium was
made with `KDOS_ISO_SOURCES=1`. See
[Keeping it current](../02-user-guide/administration.md#keeping-it-current).

### The boot medium

A live session mounts the medium at `/mnt/iso`. The installer mounts the new system at `/mnt/kinstall`,
and its ESP at `/mnt/kinstall/boot/efi`.

| Path | Is |
|---|---|
| `/mnt/iso/system.sfs` | The root filesystem |
| `/mnt/iso/packs/` | Packs on the medium. Only a build with `KDOS_PACK_KDOS=1` has any |
| `/mnt/iso/appstore/catalogue` | Where the installer looks for a catalogue when the system has none |
| `/mnt/iso/sources/` | The source tree that built the image, only with `KDOS_ISO_SOURCES=1` |
| `/mnt/iso/sources/binhost/` | The prebuilt packages, on the full offline ISO; see [The offline media](../03-architecture/packaging.md#the-offline-media) |
| `/mnt/iso/LICENCES.txt` | On the full offline ISO: where the sources are, and which packages may not be sold |
| `<mount>/kdos-apps-<version>-NN-of-MM.tar`, `<mount>/kdos-apps/` | Application volumes, on any stick or disk |

### `/run/` — system runtime

`/run` is in memory and is empty at every boot. The paths are relative to it.

| Path | Is |
|---|---|
| `kdos-powerd.sock`, `kdos-energyd.sock`, `kdos-oomd.sock`, `kdos-packd.sock` | The root daemons' [sockets](#sockets) |
| `kdos-svc.<name>.log` | What a service printed: 64 KiB, and one `.old`. It goes to syslog too |
| `kdos-svc.<name>.pid` | The process that supervises the service. Stopping that stops the service |
| `kdos-svc.<name>.state` | Whether the service is up, and how often it failed. `service status` reads it |
| `kdos-svc.<name>.stopping` | Exists while the service is being stopped |
| `kdos-init.<name>.log` | What a service's start script printed at boot |
| `kdos-getty.<tty>.log` | `kdos-getty`'s messages |
| `kdos-fsck.log` | What the filesystem check said, when it said something |
| `user/<uid>/` | Each user's [runtime directory](#xdg_runtime_dir--per-user) |
| `kdos/kdos-dm.starts` | When SDDM exited, by which `kdos-dm` gives up and shows a text login |
| `kdos/bless/` | The marks that confirm a trial boot; see [Boot files](#boot-files) |
| `kdos/bootstate.json`, `kdos/bootstate.txt`, `kdos/boot-entries.json` | The state of the slots and the boot entries, for programs that are not root |
| `kdos/boot-waits` | Exists during boot: the D-Bus names boot still waits for |
| `kdos/data-slot` | The other slot, mounted read-only while its data is copied |
| `kdos/carry-data.log` | What that copy printed |
| `kdos/sysupdate/` | The text of the offered update, for Discover |
| `kdos/slot-<a\|b>/` | A slot mounted by `kdos update apply --mount` |
| `kinstall/` | The installer's package index, and its copy of the partition table |
| `smb4k/<user>/` | Windows shares Smb4K mounted |
| `systemd/reboot-to-boot-loader-entry` | The system chosen under *Restart into* on the logout screen. Only the path is systemd's |
| `utmps/` | The login records; see [Login records](../03-architecture/boot-and-init.md#login-records) |

### Other system state

| Path | Holds |
|---|---|
| `/var/lib/sddm/` | The login screen's own settings and background |
| `/var/log/sddm.log`, `sddm.log.old` | SDDM's log |
| `/var/log/kdos-build/<port>.log` | The log of a build started from Discover that failed or was cancelled |
| `/var/log/kdos-update-check.log` | Everything the last check of a new slot found |
| `/var/lib/elogind/linger/` | The users whose services run with nobody logged in (`loginctl enable-linger`) |
| `/var/lib/flatpak/` | Flatpaks installed for everyone |
| `/var/spool/cron/` | Each user's crontab |

### Boot files

`kdos-bootctl` owns the files in `/boot/efi/EFI/kdos`. Do not edit them: change the boot state with
`kdos-bootctl` instead.

| Path | Is |
|---|---|
| `/boot/initramfs.cpio.gz` | The image's initramfs |
| `/boot/initramfs.modules` | The kernel modules in it |
| `/boot/initramfs-kdos.cpio.gz` | The same with a newer kernel's modules, made when `linux` is upgraded. It is used in place of the first |
| `/boot/efi/EFI/kdos/<slot>/` | The `vmlinuz` and `initramfs.cpio.gz` of slot `a` or `b` |
| `/boot/efi/EFI/kdos/vmlinuz`, `initramfs.cpio.gz` | A pair used for a slot with no directory. KDOS never writes one |
| `/boot/efi/EFI/kdos/bootstate` | Each slot's disk, which one is active, and whether a trial is pending. `unfilled = <slot>` names a slot an update did not finish writing, which is not started until an update writes it again |
| `/boot/efi/EFI/kdos/hibernate` | Where a hibernated session is. It is deleted as the session wakes |
| `/boot/efi/EFI/kdos/trial/` | The loader for a trial boot, while one is pending |

On UEFI, `kdos-bootctl try` also writes a firmware entry, `KDOS update trial`, and asks for it once.
`kdos-bootctl mark-good` removes it.

A trial boot is confirmed once two files are in `/run/kdos/bless/`. `userspace` is written when every
service has started, and `graphical` when a Plasma session has run for a minute. Where SDDM logs nobody
in automatically, the login screen staying up for a minute counts too. A machine with no display
manager needs `userspace` alone. See
[A/B slot selection](../03-architecture/boot-and-init.md#ab-slot-selection).

### Per user

| Path | Holds |
|---|---|
| `~/.config/kdos/` | Your KDOS settings; their keys are in [Configuration](configuration.md) |
| `~/.config/kdosrc` | The desk in force |
| `~/.config/kdos/accent` | Your accent, one word |
| `~/.config/kdos/phosphor` | Phosphor mode's options, and the settings `kdos phosphor off` puts back |
| `~/.config/kdos/season` | The same for the winter look |
| `~/.config/kdos/boxes/<name>.conf` | A box's profile |
| `~/.config/kdos/sandbox/<profile>.conf` | A `kdos sandbox` profile |
| `~/.config/kdos/favorites` | The boxes started at login, and your two-letter codes for KRunner |
| `~/.config/kdos/timers.d/` | Your periodic jobs. The first account has `10-backup.timer` and `20-updatedb.timer` |
| `~/.config/kdos/backup.conf`, `backup.pass` | What `kdos backup run` copies, and the repository's password |
| `~/.config/kdos/a11y` | When present, every boxed application gets the accessibility bus |
| `~/.config/kdos/checklist` | The checklist items you dismissed |
| `~/.config/kdos/desk-undo/` | The panels `kdos desk undo` puts back |
| `~/.config/kdos/library-place` | That the library was added to Dolphin's Places once |
| `~/.config/kdos/user-services.disabled` | The services `service --user disable` turned off |
| `~/.config/plasma-workspace/env/` | Your scripts that set variables for every Plasma program |
| `~/.config/kwinrulesrc` | Window rules. KDOS writes only the groups `kdos-box-<box>`, for box colours |
| `~/.Xdefaults` | Colours for X programs. `kdos theme` writes only its own marked block |
| `~/.local/bin/` | The shims of applications you installed |
| `~/.local/share/applications/` | Their launchers |
| `~/.local/share/mime/packages/kdos-<box>-*.xml` | File types a boxed application brought. `~/.local/share/kdos/launcher-mime` lists them, so that they go with the box |
| `~/.local/share/kdos/alien-apps` | Their commands, which win over the system's table |
| `~/.local/share/kdos/boxes/<name>/` | A box's writable layer, its `snapshots/<tag>/`, and its home when the profile says `home = private` |
| `~/.local/share/kdos/packs/` | Data packs, as boxes see them |
| `~/.local/share/kdos/webapps/<id>/` | A web app, with a Firefox profile of its own |
| `~/.local/share/kdos/desk-backup/` | A dated copy of the panels from each `kdos desk`. Nothing deletes them |
| `~/.local/share/flatpak/`, `~/.var/app/<id>/` | Flatpaks installed for you, and the data of each Flatpak |
| `~/.local/share/user-places.xbel` | Dolphin's Places, which `kdos places add` adds to |
| `~/.local/share/sddm/wayland-session.log` | What your last Plasma session printed |
| `~/.local/share/whisper.cpp/models/` | Speech models, which `kdos speech get` downloads |
| `~/.local/share/Trash/` | The trash |
| `~/.local/state/kdos/session-boxes` | The boxed applications that ran at your last logout, started again at login |
| `~/.local/state/kdos/window-memory` | Where each program's window last closed |
| `~/.local/state/kdos/accent-synced` | The version of KDOS that last wrote the accent's files in your home. Another one writes them again at login |
| `~/.local/state/kdos/notice` | Which notices you have had. Delete it to see the current ones again |
| `~/.local/state/kdos/kglobalshortcutsrc.seeded` | That KDOS's shortcuts were added once, so one you removed stays removed |
| `~/.local/state/kdos/fwask` | The services the firewall has asked you about |
| `~/.cache/kdos/plocate.db` | Your file index, rebuilt every night |
| `~/.cache/kdos/runner-books`, `library-owners` | Indexes of the books and the library. They are rebuilt when needed |
| `~/.cache/kdos/checklist-firmware` | What `kdos checklist check` found about firmware |
| `~/Mail/` | The Maildir `mbsync` and notmuch use |

A speech model is looked for first at `$KDOS_WHISPER_MODEL`, then in your models directory, and then in
`whisper.cpp/models/` under each system data directory.

Only the account made with the image has `~/Mail`. In any other, run `mkdir ~/Mail` before the first
`mbsync`, which stops with an error when it is missing.

### `$XDG_RUNTIME_DIR` — per user

This is `/run/user/<uid>`, in memory and closed to other users. It is made at your first login and
removed after your last. A box does not see it: it gets a directory of its own, `kdos/box/<box>`, with
only what it may reach.

| Path | Is |
|---|---|
| `bus` | The session bus, which Plasma, every box and every user service share |
| `wayland-1` | KWin's Wayland socket: the first free number from 1 |
| `pipewire-0`, `pulse/native` | The sound server's sockets |
| `ssh-agent.socket` | Your `ssh-agent`, named by `SSH_AUTH_SOCK` |
| `podman/podman.sock` | The podman API, while it runs. `kdos-podman-api` starts it |
| `ksvc/` | The pid, state and log files of your user services |
| `kdos/user-timers.pid` | The process that runs your periodic jobs |
| `kdos/stay-awake.pid` | The process that keeps the machine awake, while that switch is on |
| `kdos/box/<box>/` | What a box sees as its own runtime directory: its tagged Wayland socket, its filtered bus and the sound sockets |
| `kdos/boxes/<box>.state` | How the box was held at its last launch: `confined` or `tagged` |
| `kdos/boxes/<box>.apps` | The box's running applications |
| `kdos/boxes/<box>/root` | The root of a box made from packs |
| `kdos/boxes/<box>/upper`, `work` | That box's writable layer when your home cannot hold one, as in a live session. It is lost at logout |
| `kdos-appbox.trace` | How long each step of the last launches took |
| `kdos-appbox.warmup.lock`, `kdos-appbox.create.lock`, `kdos-appbox.label.<label>` | Locks, and a cache of image labels |
| `kdos-sfx.route` | The player sound effects use |

## Protocol conventions

Four of KDOS's root daemons listen on a Unix socket, and all four follow the same rules. You can try
any of them with `socat`:

```sh
printf 'ping\n' | socat - UNIX-CONNECT:/run/kdos-oomd.sock
```

- **One request for each connection.** You send one line of words, get a reply, and the socket closes.
  The first word is the *verb*.
- **The reply** is `ok`, with data after it when there is some, or `err <reason>`. You get
  `err not permitted` when you may not ask, and `err unknown command` for a verb the daemon does not
  know.
- **Anyone may connect, and the daemon decides by your user ID**, which it reads from the kernel
  (`SO_PEERCRED`). Root and members of `wheel` are always allowed. Nothing in the message can change
  who you are.
- **No verb takes a path.** You name a thing by an identifier from one of the daemon's lists. The one
  exception is `install` on `kdos-packd`, which takes a file name in its staging directory.
- **`ping` answers `ok`** on every socket, so you can tell that the daemon runs.

`kdos-powerd --explain USER` prints which verbs that user may use.

## Sockets

What each daemon does, and why, is in [The daemons](../04-programs/daemons.md).

### `/run/kdos-powerd.sock`

This socket opens and closes the firewall's services and changes the look before login. The command for
it is `kdos-power`.

| Verb | Who | Does |
|---|---|---|
| `firewall list` | anybody | Lists the services and whether each is open |
| `firewall knocks` | anybody | Says how many packets each closed service turned away |
| `firewall <service> on`, `firewall <service> off` | root and `wheel`; others by polkit's `io.kdos.firewall.set`, by default no | Opens or closes one. It rewrites `/etc/nftables.d/50-kdos-services.nft` |
| `accent <name>` | root and `wheel`; others by `io.kdos.accent.set`, by default the person at the machine | Recolours the boot menu, the console and the login screen in one of the eight [accents](glossary.md#accent). `kdos theme` changes the desktop |
| `splash <motion>` | as `accent` | Sets the splash to `phosphor`, `snow` or `modern`. `snow` also puts the winter picture on the login screen |

The firewall takes service names and never port numbers. `firewall ssh on` also starts `sshd`, and
`off` stops it, so a closed port never hides a running server.

`kdos-power suspend`, `poweroff` and `reboot` do not use this socket. They run `loginctl`, and elogind
decides.

### `/run/kdos-energyd.sock`

This socket tells how much energy each application used. Root and members of `wheel` may ask, and the
command is `kdos-energy`.

| Verb | Answers |
|---|---|
| `report` | Each application's share, the idle floor and the number of samples |
| `report-json` | The same as JSON |

The daemon never gives out the raw counter, because fast readings of it can reveal what another program
is doing. It does not start on a machine whose counter it cannot read.

### `/run/kdos-oomd.sock`

This socket asks the out-of-memory killer what it has done. Root, members of `wheel` and the person at
the machine may ask.

| Verb | Answers |
|---|---|
| `status` | The memory pressure it acts on, how many programs it has ended, and the last one |
| `protected` | The programs it never ends |

No verb names a process, so nobody can use it to end one.

### `/run/kdos-packd.sock`

This socket manages packs. Root and members of `wheel` may use it. The commands for it are `kdos app`
and `kdos-appbox`, and a script rarely needs the socket itself.

| Verb | Does |
|---|---|
| `list` | Lists every pack: ID, version, kind, state (`mounted`, `installed` or `available`), size and origin (`store` or `medium`) |
| `info <id>` | Prints one pack's metadata |
| `status` | Prints the directories, the number of old versions kept, and each composed box |
| `install <file> [<index>]` | Installs a pack from `/var/lib/kdos/packs/staging`, checked against a signed index when you name one |
| `remove <id>` | Removes a pack |
| `rollback <id>` | Goes back to its version before |
| `mount <id>`, `unmount <id>` | Mounts or unmounts one |
| `compose <box> <id>…` | Builds a box's root from up to 32 packs |
| `decompose <box>` | Takes that root down |
| `graft <id>`, `ungraft <id>` | Links a data pack's files into place, or removes those links |

`install` refuses a symbolic link, an absolute path and a name with `..` in it. It removes the staged
pack when it succeeds, and leaves the index for you to remove. Signatures are checked at install and
at every mount, against `/etc/kdos/keys/packs/`.

### UDP `127.0.0.1:5380`

`kdos-mdnsd` answers DNS questions for `.local` names here, and refuses every other name. Only programs
on this machine can reach it. NetworkManager's `dnsmasq` sends such names to it. See
[kdos-mdnsd](../04-programs/daemons.md#kdos-mdnsd).

## D-Bus names

KDOS's own names begin with `io.kdos`. Some of its daemons also serve names systemd defines, so that KDE's
programs work unchanged. Every method that changes something asks polkit first; the actions are in
[The security model](../03-architecture/security-model.md).

### On the system bus

| Name | Served by | For |
|---|---|---|
| `io.kdos.Power1` | `kdos-powerd` | The firewall, the accent before login, and Samba's file sharing |
| `io.kdos.Dns1` | `kdos-settingsd` | Encrypted DNS: `SetProvider` and `ListProviders` |
| `io.kdos.Slots1` | `kdos-sysupdated` | The two system versions |
| `org.freedesktop.sysupdate1` | `kdos-sysupdated` | System updates, as Discover asks for them |
| `org.freedesktop.hostname1` | `kdos-settingsd` | The machine's name |
| `org.freedesktop.timedate1` | `kdos-settingsd` | The clock, the time zone and setting the time automatically |
| `org.freedesktop.locale1` | `kdos-settingsd` | The language and the keyboard layouts |
| `org.freedesktop.login1` | `elogind` | Sessions, power and the lid |
| `org.freedesktop.Accounts` | `accountsservice` | The user accounts |

The object path is the name with slashes, such as `/io/kdos/Power1`. `busctl` lists what a name
offers:

```sh
busctl --system introspect io.kdos.Power1 /io/kdos/Power1
```

- **`io.kdos.Power1`** has the methods `ListFirewallServices`, `ListFirewallKnocks`, `SetFirewallService`,
  `SetAccent`, `SetSplash` and `StartFileSharing`, the properties `Accent` and `Accents`, and the signal
  `FirewallServicesChanged`. polkit's `io.kdos.firewall.set`, `io.kdos.accent.set` and
  `io.kdos.filesharing.start` decide who may change something.
- **`io.kdos.Dns1`** has the properties `Provider` and `Unavailable`. `io.kdos.dns.set` decides who may
  change the provider.
- **`io.kdos.Slots1`** has the methods `ListSlots`, `Try`, `CancelTry`, `SetChannel`, `SetInstallRoute` and
  `Bless`, and the signal `SlotsChanged`. Its properties are `Configured`, `Live`, `RunningSlot`,
  `ActiveSlot`, `TrySlot`, `TryAttempts`, `TryBootNext`, `Channel`, `State`, `InstallRoute` and
  `BuildDeps`. `SetChannel` takes an empty string, an absolute directory, or an `https://` or `file:///`
  address, and refuses an `http://` one. `SetInstallRoute` takes the words `prebuilt` and `source`.
  polkit asks for an administrator's password for the four that change something: `io.kdos.slots.try`
  covers `Try` and `CancelTry`, `io.kdos.slots.channel` and `io.kdos.slots.install-route` the other two.
  `io.kdos.slots.bless` lets only the person at the machine call `Bless`.
- **`org.freedesktop.sysupdate1`** has one target, `host`. `Acquire` downloads and builds the update, and
  `Install` makes the other slot the one to try next.

### On the session bus

| Name | Object | Served by | For |
|---|---|---|---|
| `io.kdos.Runner` | `/runner`, `/library` | `kdos-runner` | KDOS's results in KRunner, and the library's |
| `io.kdos.Notice` | `/io/kdos/Notice` | `kdos-notice` | `io.kdos.Notice1.Rescan` looks for notices now |
| `org.kde.kded6` | `/modules/kdos` | `kded-kdos` | Keeping the accent and the global theme the same |
| `org.kde.KWin` | `/io/kdos/Crt1` | KWin's `kdos_crt` effect | Phosphor mode |
| `org.mpris.MediaPlayer2.mpd` | `/org/mpris/MediaPlayer2` | `kdos-mpctl mpris` | mpd in Plasma's media controls |

## Files used as an interface

Most of the files one KDOS program writes for another are in the tables above. These are the ones a
script or an administrator meets:

- **`/etc/os-release`** says which KDOS this is. The build adds `BUILD_ID` and `KDOS_BUILD_DATE`.
- **`/etc/kdos-release`** says which version this root slot holds, in `VERSION`. `kdos version`, the
  splash and the login screen read it.
- **`<file>.kdos-new`** in `/etc` is the new default of a file you changed. An update kept your copy.
  Compare the two, take what you want, and delete the `.kdos-new` file. In a directory whose name ends
  in `.d` it is named `.<file>.kdos-new`, so that no program reads it as configuration.
- **`/var/lib/kdos/etc-kept`** lists those files, and `kdos update notes` prints them.
- **`/var/lib/kdos/update.json`** is what the last update check found.
- **`/run/kdos/bootstate.json`** is the state of the two slots, and needs no root to read.

Where a release keeps the files an update downloads is in
[Publishing a release](../03-architecture/packaging.md#publishing-a-release).

## Environment variables

Set a variable for one command by writing it in front:

```sh
KDOS_NO_SFX=1 kdos-shot
```

The tables list the variables a person may want to set. Those that KDOS's programs set only for each
other are left out.

### Behaviour

| Variable | Effect |
|---|---|
| `KDOS_A11Y` | `1` gives one boxed launch the accessibility bus, and `0` withholds it |
| `KDOS_ALSA_DEFAULT=<pcm>` | What ALSA's `default` opens: `kdos_pipewire`, the default, or `kdos_card`, the sound card itself |
| `KDOS_ASCII=1` | Draw terminal programs with ASCII only |
| `KDOS_BANNER_DELAY=<seconds>` | The delay between the login banner's lines; default `0.012` |
| `KDOS_BANNER_LOGO=<file>` | Another picture for the login banner |
| `KDOS_NO_ANIM=1` | Show the login banner at once |
| `KDOS_NO_SFX=1` | No sound effects |
| `KDOS_BOX` | Set in every box, to its name |
| `KDOS_BOX_SETUP_WAIT=<seconds>` | How long to wait for a new development box to set itself up, 1 to 3600 |
| `KDOS_REQUIRE_SIG=1` | Refuse to install a pack with no signature. One already on the boot medium still mounts |
| `KDOS_PACK_KEY=<file>` | The private key exported packs' index is signed with. Without it the index is not signed |
| `KDOS_UPDATE_TREE=<url or dir>` | Where `kdos update fetch` gets the ports tree. It wins over `tree =` in `update.conf` |
| `KDOS_UPDATE_BINHOST=<url or dir>` | Where packages come from, when `update.conf` has no `binhost =` |
| `KDOS_UPDATE_IMAGE=<url or dir>` | Where slot images come from, when `update.conf` has no `image =` |
| `KDOS_TREE_KEYS=<dir>` | The keys a ports tree is checked with, instead of `/etc/kdos/keys/tree` |
| `KDOS_UPDATE_CACHE=<dir>` | Where packages are downloaded to, instead of `/var/lib/kdos/binhost` |
| `KDOS_UPDATE_STATE=<file>` | Where the outcome is recorded, instead of `/var/lib/kdos/update.state` |
| `KDOS_UPDATE_LOG=<file>` | The log file a failed build's message names |
| `KPKG_FETCH=1` | Let a `kpkg` build download the sources it lacks |
| `KPKG_CLEAN_FAILED=1` | Remove the build directory of a build that fails |
| `KDOS_SOURCES=<dir>` | The tree `kdos rebuild` builds. Without it, the first found of `/mnt/iso/sources`, `/kdos` and the current directory |
| `KDOS_WHISPER_MODEL=<file>` | The speech model to use |
| `KDOS_MARCH_RUNS=<n>` | Samples for each `kdos march` measurement: default 5, from 3 to 31 |
| `KDOS_MARCH_LEVEL=<level>` | The processor level `kdos march` tries, instead of the best this one has |
| `KDOS_RUNNER_DEADLINE_MS=<ms>` | How long KRunner waits for the offline library; default 250 |

### Debugging

| Variable | Effect |
|---|---|
| `KDOS_BB_DEBUG=1` | `kdos-bb` reports on its sound |
| `KDOS_PACKD_VERBOSE=1` | `kdos-packd --fixture` prints every step |
| `KINSTALL_COPY_TRACE=<file>` | The installer writes what it copies, with times |
| `KINSTALL_TABLE_BACKUP=<file>` | Where the installer saves the partition table |

### Testing seams

Tests use these to point a program at recorded files in place of the live machine. They grant nothing:
a daemon decides by your user ID, wherever its socket is.

- **Checklist, About, library, AppStream:** `KDOS_CHECKLIST_ROOT`, `KDOS_ABOUT_ROOT`,
  `KDOS_LIBRARY_ROOT` and `KDOS_SWCATALOG`.
- **Installer and hardware:** `KDOS_ZONEINFO`, `KDOS_INITRD`, `KDOS_FIRMWARE_SYSROOT` and
  `KDOS_FIRMWARE_KVER`.
- **`kdos-energyd` and `kdos-oomd`:** `KDOS_ENERGY_PROC`, `KDOS_ENERGY_POWERCAP`, `KDOS_ALIEN_APPS` and
  `KDOS_BOX_PROFILES`.
- **Packs:** `KDOS_PACK_STORE`, `KDOS_PACK_MEDIUM`, `KDOS_PACK_MANIFEST`, `KDOS_PACK_SHARE`,
  `KDOS_PACK_HOME`, `KDOS_PACK_RETAIN`, `KDOS_KEYS` and `KDOS_BASES`.
- **`kdos-powerd` and `kdos-settingsd`:** `KDOS_POWERD_ETC`, `KDOS_POWERD_GREETER`,
  `KDOS_POWERD_SDDM_HOME`, `KDOS_SETTINGSD_ETC`, `KDOS_SETTINGSD_SHARE`, `KDOS_SETTINGSD_SYS` and
  `KDOS_SETTINGSD_ESP` name directories. `KDOS_POWERD_NFT`, `KDOS_POWERD_BOOTCTL` and
  `KDOS_POWERD_SAMBA` name stand-ins for programs.
- **`kdos-bootctl`:** `KDOS_BOOTSTATE`, `KDOS_CMDLINE`, `KDOS_EFIVARS`, `KDOS_ESP_DISK`,
  `KDOS_LIMINE_CONF`, `KDOS_VTRGB`, `KDOS_MOUNTS`, `KDOS_DATA_WAIT` and `KDOS_DATA_FREE`. With
  `KDOS_BOOTSTATE` set, no firmware variable is written unless `KDOS_EFIVARS` is set too.
- **Sockets:** `KDOS_POWERD_SOCKET`, `KDOS_ENERGYD_SOCKET`, `KDOS_OOMD_SOCKET` and
  `KDOS_PACKD_SOCKET`.

`kdos-energyd`, `kdos-oomd` and `kdos-packd` each take `--fixture` with a recorded directory. They print
what they would measure, end or mount, and change nothing.

`kdos-sysupdated --session --root DIR` serves its names on the session bus over a recorded tree, so you
can test it and Discover without root.

### Build

`make build` reads these on the build machine. What they steer is in
[The build system](../05-developer/build-system.md).

| Variable | Effect |
|---|---|
| `KDOS_MAKE_BINHOST=1` | Keep every package, and write a signed binhost to `build/binhost/`. A `release/*` branch or a release tag refuses to build without it |
| `KDOS_NO_BINHOST='<reason>'` | Let one such build run without it |
| `KDOS_IMAGE=` | `base`, the default, puts the packages of `ports/base` on the ISO. `full` puts every package there |
| `KDOS_ISO_COMP=` | How `system.sfs` is compressed: `xz`, `xz-bcj` or `zstd:<1-22>`; default `zstd:19`. `zstd:3` is faster and larger |
| `KDOS_ISO_BLOCK=` | Its block size, `4K` to `1M`; default `1M` |
| `KDOS_ISO_MAX=BYTES` | The largest base ISO a build accepts; default `2139095040`, which fits one GitHub file |
| `KDOS_ISO_GATE=0` | Accept a larger one |
| `KDOS_ISO_SOURCES=1` | Put the source tree, with every source file, on the medium |
| `KDOS_ISO_SOURCES_MAX=BYTES` | The largest such image; default `0`, no limit |
| `KDOS_ISO_OFFLINE=1` | Also write the full offline ISO and the application volumes. `iso` or `volumes` writes one of them. It cannot be used with `KDOS_ISO_SOURCES=1` |
| `KDOS_SDK_IMAGE=1` | Also write the SDK container image to `build/sdk/` |
| `KDOS_PACK_KDOS=1` | Also put this system on the medium as a base pack named `kdos` |
| `KDOS_JOBS=N` | How many jobs to compile with. The default is the number of threads, and at most one for each 2 GiB of memory |
| `KDOS_CPU_SHARES=N` | The build container's share of a busy processor; default `256` |
| `KDOS_CCACHE=0` | Do not use the compiler cache in `build/ccache` |
| `KDOS_PKG_STORE=1` | Take unchanged packages from `build/pkgstore`; `check` builds them anyway and compares. See [The package store](../03-architecture/packaging.md#the-package-store) |
| `KDOS_PKG_STORE_MAX=SIZE` | The size that store is cut down to; default `60G` |
| `KDOS_REPLAY=1` | Run a step again that says it is already done |
| `KDOS_GIT_TAG` | The release tag to build as, when `HEAD` has several, or `none`; see [The release tag](../05-developer/build-system.md#the-release-tag) |
| `KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE`, `KDOS_GIT_TIME` | The commit, recorded in the image and in snapshots. `make build` sets them |
| `KDOS_ENGINE` | `docker` or `podman`; by default, the one that is found |
| `KDOS_BUILDER=alpine` | Build in the Alpine image instead of the KDOS SDK |
| `KDOS_RES=WxH` | The screen of `make run`; default `1920x1080` |

A phase's `phase.env` sets `KDOS_PHASE_TITLE`, `KDOS_PHASE_DESC`, `KDOS_SNAPSHOT_PATHS` and
`KDOS_SNAPSHOT_EXCLUDE`. A pattern in the last is matched against the whole path, and its `*` matches
`/` too.

**A new variable takes two edits.** The chroot starts with an empty environment, so a variable a chroot
step reads must be named in `script/chroot/exec.sh` as well as in the `Makefile`. Named in the
`Makefile` alone, it reaches every host step and no chroot step. See
[Entering the chroot](../05-developer/how-kdos-is-built.md#entering-the-chroot).

`exec.sh` passes some of them on under other names: `KDOS_MAKE_BINHOST` as `KPKG_KEEP_CACHE`,
`KDOS_PKG_STORE` as `KPKG_STORE` and `KPKG_STORE_CHECK`, and the tag of a clean checkout as
`KDOS_GIT_RELEASE`. Do not set those, or `KPKG_STORE_SALT`, yourself.

### Sources

`make fetch`, `ports/publish` and the pre-push hook read these. How sources are found is in
[Writing ports](../05-developer/writing-ports.md#publishing-sources).

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SRCCACHE` | `ports/.srccache` | The source cache. Point two checkouts at one to download each file once |
| `FETCH_JOBS` | `8` under `make`, else `1` | How many ports to fetch at once |
| `KDOS_FETCH_HOST=1` | unset | Make missing vendor bundles with this machine's tools, not in a container |
| `KDOS_SOURCES_REPO` | `kunaldawn/kdos` | The repository that holds the source archive |
| `KDOS_SOURCES_BASE` | that repository's releases | The address or directory archived sources are read from. Set it empty to use upstream only. While it is empty or a directory, the pre-push hook refuses every push, unless `KDOS_SKIP_PUBLISH_CHECK=1` |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | The archive's index |
| `SOURCE_DATE_EPOCH` | `1735689600` | The time written into vendor bundles |
| `KDOS_ALLOW_UNVERIFIED=1` | unset | Let `kpkg` build from a file whose recipe has no `sha256`. A `make build` step does not see it |
| `KDOS_SOURCES_TOKEN` | from `~/.config/kdos/sources-token`, mode 600 | The GitHub token to upload with |
| `KDOS_REPO` | `kunaldawn/kdos` | The repository a release is published in |
| `KDOS_RELEASE_KEY` | `build/keys/kdos-release.key` | The key a release is signed with |
| `KDOS_RELEASE_PKGDB` | `build/fs/var/lib/kpkg/db` | The package database a release is checked against |
| `KDOS_RELEASE_CANDIDATE` | `<build>/rc` | The files `make release-check` tries an update with |
| `KDOS_PUBLISH_DELAY` | `8` | Seconds between uploads |
| `KDOS_PUBLISH_JOBS` | `16` | How many archive checks or deletions to run at once |
| `KDOS_RELEASE_CAP` | `1000` | The most files in one GitHub release |
| `KDOS_VOLUME_FILL` | `650` | The files `--plan` puts in a new volume |
| `KDOS_PART_SIZE` | `1992294400` | Files larger than this are uploaded in parts |
| `KDOS_ASSET_MAX` | `2147483648` | The size from which the live ISO is uploaded in parts |
| `KDOS_LFS_STORE` | the clone's `lfs/objects` | Where `ports/publish --history` reads Git LFS files |

These replace an address, for testing against a server of your own: `KDOS_GITHUB_API`,
`KDOS_GITHUB_UPLOADS`, `KDOS_GITHUB_WEB`, `KDOS_GET_GITHUB` and `KDOS_SDK_BASE`.

Each of these set to `1` skips one check of the pre-push hook:

- `KDOS_SKIP_PUBLISH_CHECK`: that every source is archived and every SDK file published;
- `KDOS_SKIP_LAYOUT_CHECK`: the layout of the ports tree;
- `KDOS_SKIP_PATCH_CHECK`: that every new patch has a `Subject:` line;
- `KDOS_SKIP_BOOK_CHECK`: both books and `README.md`.

## See also

- [Configuration](configuration.md): every setting, with its default
- [The daemons](../04-programs/daemons.md): the program behind each socket and bus name
- [The security model](../03-architecture/security-model.md): who may do what
- [Packs and boxes](../03-architecture/packs-and-boxes.md): the pack store and boxes
- [Repository layout](repository-layout.md): the source tree

<!-- book-nav -->
---

*Part VI — Reference, chapter 41.* Previous: [40. Configuration](configuration.md) · [Contents](../README.md) · Next: [42. Repository layout](repository-layout.md)
