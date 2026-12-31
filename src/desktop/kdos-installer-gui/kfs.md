## About

kdos-installer-gui is the graphical installer, Install KDOS: the program you run from the live
medium to put KDOS on a disk. It is a
[Kirigami](../../../docs/kdos/06-reference/glossary.md#kirigami) window that walks through the
pages Welcome (the time zone), Keyboard, Disk, Encryption, Account, Look, Applications and
Summary, then installs and says how it ended.

It is a front end and nothing more. [kinstall](#port-kdos-installer), the installer that also has
a terminal wizard, does the work:

- The machine is described to it by kinstall's dumps
  (`kinstall --dump probe|look|apps|plan|resolve --json`). What the chosen applications bring,
  the packages, why each comes and their sizes, is `--dump resolve`: the release's own solver,
  never one of this program's.
- The install is `pkexec /usr/bin/kinstall --config - --unattended --events json`. `pkexec` is
  polkit's command for running a program as root once the system allows it. The answers, the
  passwords among them, are written to kinstall's standard input, and the progress is read back
  as one JSON event per line.
- The Summary page is kinstall's own plan for the same answers, so what it shows is what runs,
  and answers kinstall would refuse are refused there.

Two pages open another program and look again when it closes:

- The Disk page's "Partition Manager…" opens Partition Manager and probes the disks again when it
  closes.
- Where the plan finds no network and the medium names a package server, the Applications page's
  "Connect to a Network…" opens System Settings' network page,
  `kcmshell6 kcm_networkmanagement` from [kcmutils](#port-kcmutils) and
  [plasma-nm](#port-plasma-nm). It asks for the plan again when that page closes, so the native
  groups become a download once a network is joined.

One window runs per session: the program is unique on the session bus as
`io.kdos.kdos-installer-gui` through KDBusAddons, and a second launch raises the first window.

It wears KDOS's terminal look, the text tools' shape in Qt: boot-log step marks (`[ OK ]`), each
page's heading as a prompt, facts as a system-information readout and the KDOS banner on
Welcome, in the fixed-width font and the session's colour roles; see
[The text tools](../../../docs/kdos/03-architecture/design-language.md#the-text-tools).

The port is KDOS's own code with no upstream source. It is C++ and QML built with CMake against
Kirigami, KI18n, KConfig, KColorScheme, KItemModels, KDBusAddons and KIO. Every program it starts
is an argument vector given to QProcess, never a shell: the program name and each argument are
separate strings.

## Flags

- `-D BUILD_TESTING=OFF` — Builds no tests into the package. `testing/plasmatest.sh` configures
  the same sources with tests on: `installertest` reads the answer file the pages produce back as
  kinstall's `key = value` lines, replays event streams kinstall wrote (`tests/fixtures`) through
  the parser in pieces that cut lines, checks that a stream pkexec ended before any event reads as
  permission refused, checks the console's line kinds and that a failure ends it under the lines
  before it, feeds it 100,000 lines to check that the view holds the newest 20,000 while Save Log
  writes all of them, drives the Install page's console by its keys (following, Follow, Maximise)
  at the default and the narrowest width, checks the step mark and its spoken word for every step
  state and for one it does not know, reads the release's name from fixture `os-release` files,
  checks that Welcome drops its banner in a window under the installer's minimum width of 40
  grid units and keeps the machine's readout, parses a fixture `evdev.lst` against a fixture symbols directory, writes the live
  session's `kxkbrc` for German (no dead keys) into a temporary configuration directory,
  checks that a `KConfigWatcher` on `kxkbrc` hears the change notice for its `[Layout]` keys,
  reads a fixture `zone1970.tab`, tells the live medium from two fixture mounts tables, checks
  that choosing a disk with no partitions turns to the erase plan, shows the beside plan's free
  space, its refusal and the way to shrink a Windows partition, walks the Repair page from a locked
  disk to the answers it writes and back to the install's own, checks the words naming a
  disk and what an erase destroys (an LVM physical volume partition by its group, never
  `LVM2_member`), and builds the Applications tree from a fixture apps dump: its tri-state ticks,
  its filter, the programs the live system already holds, the locks, sizes and "+N packages" a
  fixture resolve dump gives, whether it names the picked ports or a group picked whole, a
  dump with the same rows changing no row, and the picks it writes into the answers as
  `groups`, `ports` and `apps`. A stand-in kinstall, with a stand-in pkexec that refuses beside
  it, answers the backend's dumps: it shows a run of resolution requests asks once, 300 ms after
  the last, with the answers on standard input; that a request while one runs waits and drops the
  stale answer; that a failed resolution leaves every size unknown; and, through the
  Applications page itself, that a resolution from the recipes reads "unknown" wherever a size
  would be, that a pick the solver refused is named apart with its reason, and that the tree is one Tab stop walked with the arrow keys, Space ticking and a
  locked row staying ticked.
- `-D KDOS_KINSTALL=/usr/bin/kinstall` — Names the binary the installer runs, which is also the
  one the pkexec policy `io.kdos.installer.run` names by its `exec.path`. pkexec matches the path
  exactly, so the path is compiled in and never looked up on `$PATH`; the two must name the same
  file.

## Notes

**Where the files go.** The port installs its desktop entry and the live medium's polkit rule
under `/usr/share/kdos/installer`, where nothing reads them, and the policy under
`/usr/share/polkit-1/actions`. On the live medium the boot step
`/etc/init.d/63_live-installer.sh` puts them to use:

- It copies the entry into `/usr/share/applications` and onto the live account's desktop.
- It copies the rule into `/etc/polkit-1/rules.d`. The rule grants the install and kpmcore's
  helper to the local active session with no password.

kinstall leaves all of them out of the copy. An installed machine therefore offers no "Install
KDOS" entry, and running the program there asks for an administrator's password. The welcome
tour's live page opens the same entry: the live medium's `plasma-welcomerc` names
`LiveInstaller=kdos-installer`.

**Why kinstall is not a dependency.** `kinstall` is not in `depends` because it is on every tree
before this port builds: `10_bootstrap/130_kinstall.sh` cross-compiles it into every tree from the
first bootable one, and the [kdos-installer](#port-kdos-installer) port that `41_system` builds
from the same sources adopts that file.

**The hardware list.** The Welcome page's "What works on this computer" is `kdos hardware --json`,
run once as the session's user when the wizard starts. It is the one report that does not come
from `kinstall`, because it decides nothing about the install: a failure leaves the list out and is
never the wizard's error, which would hold Next back.

**Which dumps run as root.** On the live medium (a root that is an overlay) the first probe, Look
Again, the Summary's plan and the Repair page's `--dump repair` run `pkexec /usr/bin/kinstall
--config - --dump probe|plan|repair --json` under `io.kdos.installer.run`. A repair's systems are
found by mounting each root, which only root may. Only a root probe activates the LVM groups the live boot leaves
inactive, and only a root plan sees an inactive volume group named kdos on another disk, which
the install refuses. The Disk page's swap check runs the plan as the user, and Next waits for it.

The payload is the system the install copies, and a probe measures it by walking the tree. The
user's payload walk cannot enter what only root may, and measures less than root's. So the last
root probe's `payload_kb` and `appbox_kb` are given (`--payload-kb`, `--appbox-kb`) to every plan
and to every probe as the user, and the Disk page and the Summary advise the same swap size. A
root probe is given none and measures again, so Look Again takes in a tree that has grown.

A probe asked for while the first root probe runs waits for it and does not replace it, so its
payload is kept. Until one is kept, the Disk page's swap check runs as root too. A root dump
superseded by a newer one is detached, not killed: the user cannot signal it, and destroying its
QProcess would block the window until it ended.

**Opening the log.** Open the Log hands the log to KIO's OpenUrlJob as `text/plain`, so it opens in
the text editor and never in whatever claims the file's extension.

**The keyboard layout on the live medium.** On the live medium the Keyboard page's choice is
applied to the live session as well (`Backend::applyLiveLayout`). Without this, the passwords
typed on the Encryption and Account pages would be typed on the live medium's US keys and differ
from what the installed greeter, the login screen, receives. It takes two steps:

- `~/.config/kxkbrc`'s `[Layout]` lists the layout with `us` second, written through KConfig.
- KConfig's change notice for it is sent (`ConfigChanged` on `/kxkbrc`, interface
  `org.kde.kconfig.notify`, naming `LayoutList`, `VariantList` and `Use` in `[Layout]`).

KWin loads the layout list again only from that notice, through its `KConfigWatcher`. A file
written without the notice changes nothing, and KConfig sends none itself for a file opened by
its absolute path. fcitx5 is left alone: with its XKB override off
(`/etc/xdg/fcitx5/conf/wayland.conf`) it decodes keys with the keymap KWin hands it.

**The resolution runs as the user.** `kinstall --dump resolve` reads the ports tree and the
package index and writes nothing of the target, so it needs no root, and a pkexec request on every
tick of the Applications page would be one process launch too many. It is given the root probe's
payload like a plan, so its free space after the install is the Summary's.

**Spaces and line breaks in a password.** A password or passphrase that starts or ends with a
space is refused on its page, because kinstall's answer-file parser trims the ends of every
value. A line break cannot be typed into a field and is flattened if one arrives anyway, so a
value can never become a second key.
