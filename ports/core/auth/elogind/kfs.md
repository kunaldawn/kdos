## About

elogind keeps track of who is logged in to the machine and which login may use the screen and the
input devices. It is logind, the login manager of systemd, taken out of systemd and run as a
daemon (a background program) of its own.

It answers to the name `org.freedesktop.login1` on the system bus, the machine-wide D-Bus channel
that programs use to send each other requests. Through that name it does these jobs:

- It records every login as a session on a seat. A seat is one set of screen and input devices.
- It tells which session is the active one.
- It hands the session's compositor, the program that draws the desktop, its display and input
  devices (the `TakeControl` call).
- It announces a suspend or a power-off, and lets programs delay or block one with an inhibitor.

Besides the daemon, this port installs three things: `pam_elogind.so`, the PAM module through
which a login registers its session (PAM is the library that login programs run their sign-in
steps through); the client library `libelogind`; and the command `loginctl`.

On KDOS it is the one logind. These parts of the system use it:

- SDDM, the login screen, records each session through it and switches users through it.
- KWin opens the display and the input devices through the session it records. KWin has no other
  session backend that works here.
- PowerDevil suspends the machine and owns the lid through it.
- The lock screen locks when it announces a sleep.
- [polkit](#port-polkit), the service that decides who may do a privileged action, asks it whether
  a caller sits in the active local session. That is what the `allow_active` column of an action's
  policy means.

Why KDOS carries this one piece of systemd's source tree, and what it costs, is in
[No systemd init, units or service manager](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).

The daemon is `/usr/lib/elogind/elogind`. The boot script `/etc/init.d/40_elogind.sh` starts it
under [`ksvc`](../../../../docs/kdos/06-reference/glossary.md#ksvc), after D-Bus and before polkit
and NetworkManager.

## Flags

- `--libexecdir=/usr/lib/elogind` — Puts the daemon, `elogind-cgroups-agent`,
  `elogind-uaccess-command` and the `system-sleep` and `system-shutdown` hook directories into
  `/usr/lib/elogind`, beside the private `libelogind-shared` library. elogind uses the value as
  the directory itself, not as a parent to add `elogind` to. With `/usr/lib` the daemon would be
  the file `/usr/lib/elogind` and collide with that directory. TLP's sleep hook is installed into
  `/usr/lib/elogind/system-sleep` for the same reason.
- `-Dmode=release` — Sets the build mode. The option has no default value, so meson takes the
  first choice, `developer`. That choice adds `-fno-omit-frame-pointer` and turns on
  developer-only behaviour. `release` adds `-ftrivial-auto-var-init=zero` instead.
- `-Dcgroup-controller=elogind` — Sets the name elogind gives the cgroup hierarchy it tracks
  sessions in. A cgroup is the kernel's way of grouping processes so they can be tracked and
  limited together. Left empty, configure runs a script that reads the build machine's
  `/proc/self/cgroup` and takes whatever init that machine runs, so the value would depend on the
  builder.
- `-Ddefault-hierarchy=unified` — Selects pure cgroup2, the only hierarchy `/etc/fstab` mounts.
  `DelegateSessionCgroups=yes` in the shipped drop-in needs it. The recipe states upstream's
  default value.
- `-Ddefault-kill-user-processes=false` — Compiles in `KillUserProcesses=no`, so a logout does
  not kill the user's remaining processes. The drop-in sets the same key; the compiled default
  decides when the drop-in is absent.
- `-Dhalt-path=/sbin/halt`, `-Dpoweroff-path=/sbin/poweroff`, `-Dreboot-path=/sbin/reboot` —
  Names sysvinit's programs. Shut Down and Restart from Plasma then go through runlevel 0 or 6 and
  `rcK`, like any other shutdown. Left empty, each path is whatever the build machine has first
  in `/usr/sbin` or `/sbin`.
- `-Dkexec-path=/usr/sbin/kexec`, `-Dnologin-path=/usr/sbin/nologin` — Stated for the same
  reason: a fixed path instead of one probed on the builder. No port installs `kexec`, so login1's
  kexec reboot is not available.
- `-Dpamlibdir=/usr/lib/security` — Installs `pam_elogind.so` where [pam](#port-pam) keeps its
  modules. The recipe states the value the option would derive.
- `-Dpam=enabled` — Builds `pam_elogind.so`, and makes a missing `libpam` a configure error.
  Every login stack includes the module through `/etc/pam.d/system-login`.
- `-Dpolkit=enabled` — Makes elogind ask polkit before a caller may suspend, power off, reboot,
  take over a seat or set a user's linger, and installs `org.freedesktop.login1.policy`. Without
  it elogind allows those calls only to root, and PowerDevil cannot suspend. The option needs no
  polkit library at build time. Configure looks up `polkit-gobject-1` only to decide whether to
  install the pre-0.106 `.pkla` files, and the checks go to polkit over D-Bus. So elogind does
  not depend on polkit, and [polkit](#port-polkit), built `-Dsession_tracking=elogind`, depends
  on elogind with no cycle.
- `-Dacl=enabled` — Links [acl](#port-acl). An ACL (access control list) is an extra permission
  entry on a file. `elogind-uaccess-command`, which the `uaccess` udev rule runs, grants the
  active session's user an ACL on the seat's device nodes (sound, video, DRM, input) and takes it
  back on a session switch.
- `-Dutmp=false` — Writes no utmp or wtmp records. utmp and wtmp are the files that list current
  and past logins. SDDM and util-linux's `login` write them through [utmps](#port-utmps).
  elogind would write through the `utmpx` functions of
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, and those
  are stubs that do nothing.
- `-Daudit=disabled`, `-Dselinux=disabled`, `-Dsmack=false`, `-Dxenctrl=disabled` — Builds in no
  Linux audit records, no SELinux or SMACK labels and no Xen kexec. None of the libraries is a
  port.
- `-Ddbus=disabled` — Leaves libdbus unlinked. elogind talks D-Bus through its own sd-bus;
  libdbus is used only by its test programs. The policy file goes to
  `/usr/share/dbus-1/system.d` either way.
- `-Dtranslations=false` — Installs no message catalogues, the files that hold a program's
  translated text; English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Dman=enabled`, `-Dhtml=disabled` — Builds the manual pages (`loginctl(1)`, `logind.conf(5)`,
  `pam_elogind(8)`, the `sd-login` and `sd-bus` API pages) and no HTML copy of them. The pages
  are built from DocBook with `xsltproc`, through [libxslt](#port-libxslt),
  [docbook-xsl](#port-docbook-xsl) and [docbook-xml](#port-docbook-xml).
- `-Dtests=false` — Builds no test programs.

## Patches

Eight of the patches are Alpine's set for elogind 255.24 on musl. Each is carried as Alpine has
it, with a `Subject:` line first.

`0001` to `0009` make the systemd-derived code compile and behave against musl. They cover the
missing `<gshadow.h>`, `sh` instead of `bash` in two generator scripts, the XSI `strerror_r` in
sd-bus and the journal, `getdents`, a `struct stat` field the journal code cannot compile against
musl, and two include fixes. `0010` is a backport from systemd that collects a session when its
leader process dies.

The numbers `0005` and `0007` are absent. 255.27 includes `<sys/prctl.h>` and defines a musl
`STRERROR` itself, and both of Alpine's versions fail against it.

`no-runtime-dir.patch` is Chimera Linux's. It is what lets [turnstile](#port-turnstile) own the
runtime directory (see Notes).

`lxml-resolve-entities.patch` passes `resolve_entities=True` to the parser in
`tools/xml_helper.py`. Without it [python3-lxml](#port-python3-lxml) leaves `custom-entities.ent`
unloaded, and the `elogind.directives` and `elogind.index` pages stop the build with
`Entity 'entities' not defined`. Those two pages are built unconditionally whatever configure
finds, so lxml is a build dependency, not an optional one.

`udevadm-path.patch` writes `/usr/sbin/udevadm` into `71-seat.rules`. The template takes the
directory from `bindir`, which on KDOS holds no `udevadm` (see [eudev](#port-eudev)). udev logs
the failed run only at debug level.

## Notes

**Held to 255.** `series = 255` in the recipe keeps the version checker on elogind 255. Alpine's
musl set covers 255 only, and 257 does not build on musl with it, for two reasons. Its userdb code
in `src/shared/userdb.c` declares a `struct sgrp` that `0001` does not remove. And
`netlink-types-rtnl.c` includes `<linux/if_tunnel.h>` without `<netinet/ip.h>`. 257 also adds an
NSS module that needs glibc's `<nss.h>` (`-Dnss-elogind=false -Duserdb=false` leave it out).

**`/run/user/<uid>` belongs to turnstile.** This is the user's runtime directory, where a user's
running programs keep their sockets. Unpatched, elogind does two jobs with it:

- It mounts a tmpfs (a filesystem held in memory) there at a user's first login, and unmounts and
  deletes it with everything in it at the last logout.
- `pam_elogind` exports `XDG_RUNTIME_DIR`, the variable that tells programs where the directory
  is.

KDOS boxes and the user's services keep their sockets in that directory. One of them is the
session bus at `/run/user/<uid>/bus`, which every box binds. A user who lingers keeps them running
after logging out. A second owner that removed the directory under them would break every box.

`no-runtime-dir.patch` takes both jobs out of elogind. turnstile, built with `manage_rundir`,
creates, exports and removes the directory. With the patch and without turnstile in the PAM stack,
a login has no `XDG_RUNTIME_DIR` at all, and KWin refuses to start. That includes the KWin the
greeter runs on.

**Lingering is one directory for both.** A user who lingers keeps their services running with no
login open. `loginctl enable-linger` writes `/var/lib/elogind/linger/<user>`. turnstile is built
to read the same directory, so the linger elogind reports and the one turnstile acts on cannot
disagree.

**No D-Bus activation.** The build installs
`/usr/share/dbus-1/system-services/org.freedesktop.login1.service`. An activation file such as
this one tells the bus which program to start when a caller asks for a name that nobody holds
yet. Here it would let the bus start a second, unsupervised elogind for any caller that asked for
`org.freedesktop.login1` before the supervised one held it. The recipe deletes the file, as the
polkit recipe deletes polkit's. The init script waits until elogind owns the name before the
scripts after it run.

**Configuration.** A drop-in is a small file that sets some keys over the main configuration
file. Two drop-ins, read after upstream's `10-elogind.conf`, come from the tree's `fs/` overlay,
not from this package, so their comments carry the reasons beside the keys. A third is written
at boot.

- `/etc/elogind/logind.conf.d/50-kdos.conf`.
  - `KillUserProcesses=no` and `RemoveIPC=no` keep a user's boxes, their processes and their
    POSIX shared memory alive across a logout.
  - `DelegateSessionCgroups=yes` gives each session the `session` and `delegated` cgroups under
    `/sys/fs/cgroup/<session>`, owned by the user. Rootless podman needs them to enforce a box's
    memory and CPU limits.
  - The `Handle*` keys apply only where no session holds the matching inhibitor. In a Plasma
    session PowerDevil holds it. At the greeter and at a console login, a closed lid suspends
    unless the machine is docked, and the power key powers off.
  - `InhibitDelayMaxSec=5` bounds how long the lock screen and KWin may delay a suspend.
- `/etc/elogind/sleep.conf.d/50-kdos.conf`. Hibernation, suspend-then-hibernate and hybrid sleep
  are refused, so `CanHibernate` and the related calls answer `no` and Plasma hides those actions.
  On a machine that can wake a hibernated session, `kdos-bootctl hibernate refresh` allows the
  first in `/run/elogind/sleep.conf.d/55-kdos-hibernate.conf`; elogind reads the drop-ins again at
  every `Can…` call, so the answer follows the boot state. These keys are read from
  `sleep.conf`, not `logind.conf`; a `[Sleep]` section in a `logind.conf` drop-in is ignored.
- `/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf`. `40_elogind.sh` writes it before elogind
  starts, and only on a machine with a virtio-gpu display (a virtual machine). It sets
  `AllowSuspend=no`, so `CanSuspend` answers `no` and Plasma, SDDM and PowerDevil offer no Sleep.
  That driver cannot restore the device after a resume, and the display stays dark.

The package's own `logind.conf`, `sleep.conf` and their `10-elogind.conf` drop-ins set nothing and
sort before 50. The recipe writes neither KDOS file. Packages are installed after `fs/` is
synced, so a copy of either file in the package would be installed over the `fs/` one.

**Seats come from the udev rules.** udev is the service that reacts when the kernel finds a
device, and its rules say what to do with each one. The package installs `70-power-switch.rules`,
`70-uaccess.rules`, `71-seat.rules` and `73-seat-late.rules` into `/usr/lib/udev/rules.d`.
`71-seat.rules` tags every DRM card `master-of-seat` and every input device `seat`. Without it
seat0 has no graphics device and the greeter's KWin cannot take the seat. `-Dacl=enabled` is what
writes the `elogind-uaccess-command` line into `73-seat-late.rules`.

**No `libsystemd` alias.** Some distributions link `libsystemd.pc` and `/usr/include/systemd` to
elogind's. KDOS does not. A port that probes for libsystemd therefore finds none, and its
systemd-only code stays off. A port that wants logind names `libelogind`.

**Why coreutils is a dependency.** `meson setup` runs `realpath --relative-to`.
[coreutils](#port-coreutils)' `realpath` has that option, and toybox's and busybox's do not, so
coreutils is in `depends`.
