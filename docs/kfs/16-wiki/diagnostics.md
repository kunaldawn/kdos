# Diagnostics

Use this page when something is wrong with a KDOS machine and you want to find out what, or when
you want to see what the machine is running. KDOS ships its own diagnostic commands beside the
usual process and log tools:

- `kdos doctor` checks for the faults KDOS is known to have;
- `kdos why` and `kdos explain` say what owns a file and why it is the way it is;
- `kdos restarts` lists programs still running old code after an upgrade;
- `kdos cve` compares the installed packages with a database of known vulnerabilities;
- `kdos hey` and `kdos appid` ask KWin about the open windows
  ([KWin](../../kdos/06-reference/glossary.md#kwin) is the program that draws the desktop and
  places its windows);
- `kpkg check` compares the installed files with what the packages installed;
- KWin's own report and System Monitor show the desktop and the processes.

Two other pages cover what this one leaves out. [Logs](logs.md) says where each kind of log is
written and how to read it. [The kdos command](../../kdos/04-programs/kdos-command.md) describes
each command in full.

## Installation

The diagnostic tools come from the ports below. A [port](../17-appendices/glossary.md#port) is
one piece of software as this repository builds it.

| Port | Provides |
|:--|:--|
| [kdos-tools](#port-kdos-tools) | [`kdos`]{.idx term="kdos (command)"}, whose diagnostic subcommands are `status`, `version`, `doctor`, `why`, `explain`, `oracle`, `restarts`, `cve`, `appid` and `hey`; the reasons corpus under [`/usr/share/kdos/reasons`]{.idx}; the vulnerability database [`/usr/share/kdos/secdb.txt`]{.idx} and the list of bundled libraries [`/usr/share/kdos/bundled.txt`]{.idx} |
| [plasma-systemmonitor](#port-plasma-systemmonitor), [ksystemstats](#port-ksystemstats), [ksystemstats-kdos](#port-ksystemstats-kdos) | System Monitor, its sensor daemon, and the KDOS sensors |
| [kwin](#port-kwin) | `supportInformation`, and the window list `kdos hey` and `kdos appid` ask for |
| [btop](#port-btop), [htop](#port-htop), [bottom](#port-bottom), [procs](#port-procs), [iotop](#port-iotop), [nvtop](#port-nvtop) | Terminal process, I/O and GPU monitors |
| [lsof](#port-lsof), [strace](#port-strace) | Open files, and system calls, of a running process |
| [util-linux](#port-util-linux) | `dmesg`, [`lsblk`]{.idx}, `findmnt` |
| [fastfetch](#port-fastfetch) | A one-screen summary of the machine, which the login banner also uses |

`kpkg check` is part of `kpkg` itself, which is not a port. The bootstrap step that builds `kpkg`
is described in [kpkg](../03-bootstrap/120-kpkg.md), and the command in [kpkg](kpkg.md).

Every port above is on the installation image except btop, bottom, procs, iotop, nvtop and
strace. To add one of those, run `sudo kdos update install <port>` (see
[Installing software](updating.md#installing-software)). The `development` group installs strace
with the debuggers.

No service runs for any of these ports. `kdos` is installed as `/usr/local/bin/kdos`, a link to
`/usr/sbin/ksvc`. [`ksvc`](../../kdos/06-reference/glossary.md#ksvc) is one program that also
answers as `service` and several other `kdos-*` commands.

## Configuration

This section says where the `kdos` commands find their data, and where to read what KWin and
System Monitor report.

### /usr/share/kdos/reasons

`kdos why`, `kdos explain` and `kdos oracle` read a collection of short documents called the
*reasons*. Each one states one rule of the system and what breaks if it changes. The
[kdos-tools](#port-kdos-tools) port installs it, with the vulnerability database, from
`src/system/kdos-tools/build.sh`:

<!-- kfs:include src/system/kdos-tools/build.sh lines=53-57 pin=9fb84a77f3e2 -->

Each document begins with a header. One from `src/system/kdos-tools/reasons/`:

<!-- kfs:include src/system/kdos-tools/reasons/session-bus-fixed-path.txt lines=1-4 pin=3fb898f63a39 -->

`path:` and `port:` are what `kdos why` matches. To make the commands read their data from
somewhere else, set one of three environment variables:

| Variable | Replaces |
|:--|:--|
| `KDOS_REASONS` | `/usr/share/kdos/reasons` |
| `KDOS_SECDB` | `/usr/share/kdos/secdb.txt` |
| `KDOS_BUNDLED` | `/usr/share/kdos/bundled.txt` |

### KWin's own state

`qdbus6 org.kde.KWin /KWin supportInformation` asks KWin to describe itself. It prints the
compositor's version, renderer, options, loaded effects and outputs. (A compositor is the program
that draws every window on the screen; an output is a screen.) KWin answers this on the session
bus, the message channel that the programs of one login session use to talk to each other.
[Debugging](../../kdos/04-programs/kwin.md#debugging) lists the rest of what KWin answers on the
session bus.

### System Monitor's KDOS sensors

A sensor is one measurement that System Monitor can show. The `kdos` sensors (boxes, energy by
application, the slots) come from the `ksystemstats-kdos` plugin. They are listed in
[System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor).

## Usage

Each task below is a short procedure. Several of them mention a command's *exit status*: the
number a command hands back to the shell when it finishes, which a script can test.

### A first look at a machine

Start here when you do not yet know what is wrong.

1. Say what the machine is and what it runs:

   ```bash
   kdos version
   kdos status
   ```

2. Check it for KDOS's known faults:

   ```bash
   kdos doctor
   ```

   The lines are grouped under `Kernel`, `Hardware`, `Boxes`, `Boot`, `Session`, `Services`,
   `Containers` and `Desktop`. Each line is one of:

   - `[ ok ]`: the check passed;
   - `[warn]`: something is wrong, followed by the fix where there is one;
   - `[skip]`: the check could not answer here, with the reason.

   The exit status is 1 when anything warned. A skip does not count. On the live medium (the
   system started from the installation image) the Boxes section has a skip that an installed
   machine does not:
   `[skip] $HOME is on overlayfs (a live session): a box's writes end with the session, and an installed system keeps them`.

3. Run it as root as well. Root is the administrator account, `sudo` runs one command as root,
   and some checks can only be made by root. The Security section, which says whether the `kdos`
   password is still the shipped one, appears only when `/etc/shadow` is readable. The Containers
   section warns under root, because [boxes]{.idx term="box"} are meant to run as the desktop
   account, so ignore those warnings in a root run. (A
   [box](../17-appendices/glossary.md#box) is a container that an application runs in.)

   ```bash
   sudo kdos doctor
   ```

Run `kdos doctor` in a terminal inside the desktop, so that the Session and Desktop sections have
a session to look at. From `tty2` (a text console outside the desktop) or over SSH they report a
missing session.

### Doctor's answer in a script

A script can read `kdos doctor`'s result in two ways: from its output, or from its exit status.

```bash
kdos doctor --json | grep '"warn"'
kdos doctor >/dev/null || echo "kdos doctor found something"
```

The first line prints only the checks that warned. The second throws the report away and prints a
message when the exit status says something warned.

`--json` prints one record per check line, such as
`{"section": "Boxes", "level": "warn", "message": "..."}`, with the same exit status.

### What owns a file, and why it is that way

Use `kdos why` when you find a file or a setting and want to know which package put it there and
what rule it serves.

1. Ask about a path:

   ```bash
   kdos why /etc/fonts/conf.d/56-noto-preferred.conf
   ```

   It prints the package, its version and its recipe (the files that describe how the package is
   built). Then it prints every reason that names the path or a directory above it.

   The answer `none — provided by fs/ or 10_bootstrap, or not installed` means one of three
   things:

   - the file came from the base filesystem tree;
   - the file is `kpkg` or `kinstall`, which the first build phase, `10_bootstrap`, compiles
     outside any package;
   - no package installed it at all.

2. Ask about a port by name:

   ```bash
   kdos why dbus
   ```

3. Search the reasons for a word:

   ```bash
   kdos explain              # every title
   kdos explain portal       # every reason that mentions it
   ```

   Each title is followed, on the next line, by the reason's file name in brackets, such as
   `(session-bus-fixed-path)`. When you give a word, each reason's text follows its title.

   A word no reason contains prints `nothing recorded about '<word>'`. A path or port that
   `kdos why` finds in no reason gets `no recorded reason`.

### After an upgrade

An upgrade replaces files on the disk, but a program that was already running keeps the old copy
in memory until it is restarted. This command finds those programs:

```bash
kdos restarts
```

It lists each running process that still uses a library or program an upgrade replaced, with the
packages concerned. Restart each one, or log out and back in for the desktop's own programs. A
process still running a program that was removed, not replaced, is listed with
`removed, no newer version`. For that one, closing it is all there is to do.

Exit status 0, with `Nothing is running deleted code.`, means nothing is running old code. Exit
status 1 means something is.

`kdos restarts` learns what a process has loaded from its memory map, and it skips a process whose
memory map you cannot read. Run `sudo kdos restarts` to cover the system services and every other
account's processes.

### Checking the installed files

`kpkg check` compares the files on the disk with what each package installed. Use it when you
suspect a file is missing or was altered. The first command checks one package and the second
checks all of them:

```bash
kpkg check pipewire
sudo kpkg check --all
```

Each finding is a line such as `pipewire: changed <path>`, and the last line counts them:
`1 package checked: 0 missing, 0 changed, 0 mode, 0 config`. Here "mode" means a file's
permissions. The exit status is 1 when anything is missing, changed or has the wrong mode, and 2
for a package that is not installed.

Two kinds of line are not faults:

- `config` lines are files under `/etc` that someone edited;
- `unowned` lines, printed by `--all`, are files under `/usr` or `/opt` that no package claims,
  such as `unowned ./usr/share/xdg-desktop-portal/kdos-portals.conf` for a file of the base
  filesystem.

`--all` reads every installed file, which takes about ten minutes on the live medium. The format is in
[Checking an installed root](../../kdos/03-architecture/packaging.md#checking-an-installed-root).

### Known vulnerabilities

`kdos cve` tells you which installed packages are older than a version that fixed a published
security flaw. The first command checks every package, the second checks one, and the third runs
the same check through `kdos doctor`:

```bash
kdos cve
kdos cve openssl
kdos doctor --cve
```

The comparison is offline, against the database shipped with the image (Alpine's security
database). The report's first line gives the database's date and age, as in
`Alpine secdb of 2026-12-10 (<n> days old)`. A warning under the summary flags a database more
than 180 days old.

A package the database does not carry is reported as unknown, never as clean. The summary line
counts each kind: `<n> checked, <n> not in the database, <n> behind a recorded fix`.
`kdos doctor --cve` prints the same report as `kdos cve`. The exit status is 1 when any package is
behind a recorded fix.

### A desktop that hiccups

When the desktop stutters now and then, measure it while it happens:

1. Turn on KWin's **Show FPS** effect. It draws the frame rate and each frame's paint time on the
   screen. KWin marks this effect internal, so System Settings → **Desktop Effects** does not
   list it. Load it from a terminal inside the desktop instead:

   ```bash
   qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect showfps
   ```

2. Use the machine until the hiccup happens again, and read which frames were late.
3. Keep `top` or System Monitor open at the same time. It shows what was busy.
4. Take the effect away when you have finished:

   ```bash
   qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect showfps
   ```

A static screen produces no frames, so start something that moves before waiting for a hiccup.

### Windows and launchers

Use these commands to see which windows and screens KWin knows about, and to find a window that
the Task Manager cannot match to its launcher.

```bash
kdos hey list
kdos hey outputs
kdos appid
```

Each of these asks KWin:

| Command | Prints or does |
|---|---|
| `kdos hey list` | Each window's application id, box and title |
| `kdos hey boxes` | The boxes that have a window open |
| `kdos hey outputs` | Each screen's name, size, scale and position |
| `kdos hey run <action> <id>` | Closes, activates, minimises, maximises or otherwise acts on one window |
| `kdos appid` | Every open window: its application id, `OK` or `MISMATCH`, and its title, separated by tabs |

An application id is the name a window gives the compositor to say which application it belongs
to. A desktop entry is the `.desktop` file that describes an application to menus and launchers.
A `MISMATCH` from `kdos appid` is a window whose application id names no installed desktop entry.
The Task Manager shows such a window as a second, unnamed icon beside the launcher it came from.

When there is no session to ask, `kdos hey` exits 1 and `kdos appid` exits 2.

### Processes and resources

Use a process monitor to see which program is using the processor, the memory or the disk.

1. Open **System Monitor** from the application menu, or run `plasma-systemmonitor`. On `tty2` or over
   SSH, run `btop`.
2. The **Processes** page lists everything. The **KDOS** page shows each box's processor, memory
   and disk use, energy by application and the two system slots. (A
   [slot](../../kdos/06-reference/glossary.md#root-slot) here is one of the two installed copies
   of the system.) Its sensors are described in
   [System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor).

`btop`, `htop` and the others above work in any terminal. `sudo iotop` shows which process holds
the disk.

## Tips

- Most `kdos` subcommands share one exit-status convention: 0 nothing found, 1 something found or
  failed, 2 used wrongly, 127 the program it hands over to is missing. A subcommand that differs
  says so in its section of [The kdos command](../../kdos/04-programs/kdos-command.md).
- `kdos oracle` prints one reason and its citation. It stays the same all day and changes after a
  reboot.
- `kdos doctor` checks the setuid bit on the helpers that need one, and names the repair. The
  setuid bit is a file permission that makes a program run with the rights of the file's owner
  instead of the rights of the person who started it. A lost bit fails silently everywhere else:
  the lock screen refuses every password (`unix_chkpwd`), or no box starts (`newuidmap`).
- `kdos status --bar` prints one line of running boxes and exported applications, for a script or
  a status bar.
- A skip from `kdos doctor` says the check could not answer. It does not say that the check
  passed.

## Troubleshooting

**`kdos doctor` warns `WAYLAND_DISPLAY=… but … does not exist`.**
`WAYLAND_DISPLAY` is the environment variable that tells a program which compositor to connect
to. The shell inherited the variable from a session that has ended. The KWin it names is gone;
see [Desktop troubleshooting](desktop-troubleshooting.md).

**`kdos hey` exits 1, or `kdos appid` exits 2, saying `there is no Plasma session to ask`.**
The command found no KWin to connect to. It connects to the socket that `WAYLAND_DISPLAY` names,
or, when that variable is not set, to the first socket from `wayland-0` to `wayland-32` in
`$XDG_RUNTIME_DIR` that answers. Run it in Konsole, or from a login shell of the same user while
the desktop is running: `/etc/profile.d/10-wayland.sh` sets `XDG_RUNTIME_DIR` there.

**`kdos explain` prints `no reasons installed` and exits 1, and `kdos why` finds no reason for
anything.**
No reasons are installed at `/usr/share/kdos/reasons`, or `KDOS_REASONS` points at an empty
directory. `kpkg check kdos-tools` shows whether the files are missing.

**`kdos cve` exits 2.**
`/usr/share/kdos/secdb.txt` is missing, or `KDOS_SECDB` names a file that is not there. The message
is `kdos: no security database at <path>`.

**System Monitor cannot end or renice a process another account owns.**
To renice a process is to change its scheduling priority. For another account's process, System
Monitor's helper asks polkit, the service that decides whether a program may do something
privileged. Polkit wants an administrator's password, which the session's agent asks for in a
dialog. An account that cannot give one cannot act on another account's process. An administrator
can also use `sudo kill` or `sudo renice` from a terminal. See
[System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor).

**`lsblk` shows no filesystem type, label or UUID.**
Those columns are filled for root only. Run `sudo lsblk -f`.

## Known gaps

- `kdos hey` and `kdos appid` have been tested only against a stand-in for KWin that serves a
  window list, not on a running Plasma desktop; see [Status](../../kdos/06-reference/status.md).
- [kdos doctor cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [lsblk shows a filesystem's type, label and UUID to root only](../../kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only)
- [btop's GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root)

## See also

- [Diagnosis](../../kdos/04-programs/kdos-command.md#diagnosis) and
  [kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor): every diagnostic subcommand
- [Vulnerability tracking](../../kdos/03-architecture/packaging.md#vulnerability-tracking): how `kdos cve` compares versions
- [System Monitor](../../kdos/04-programs/plasma-shell.md#system-monitor): the KDOS sensors and
  page
- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops): which file explains each boot stage
- [Logs](logs.md), [Services](services.md), [kpkg](kpkg.md), [Out of memory](out-of-memory.md),
  [Desktop troubleshooting](desktop-troubleshooting.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 446.* Previous: [445. Portals and screen sharing](portals-and-screen-sharing.md) · [Contents](../README.md) · Next: [447. Desktop troubleshooting](desktop-troubleshooting.md)
