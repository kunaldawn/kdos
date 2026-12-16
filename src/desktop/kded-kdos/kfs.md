## About
`kded-kdos` is a small background helper for the desktop session. It does four jobs that a
session needs done while nobody is looking at a KDOS window. It is a module of kded6
([kded](../../../docs/kdos/06-reference/glossary.md#kded)), the KDE daemon that hosts such helpers
in one process, and it is installed as `kf6/kded/kdos.so`.

**It keeps the accent in step with Plasma.** The
[accent](../../../docs/kdos/06-reference/glossary.md#accent) is the colour palette KDOS applies
from the desktop down to the console. An accent can be chosen inside Plasma: a KDOS global theme
on the Global Theme page, a KDOS colour scheme on the Colours page, or Quick Settings' light and
dark flip. A choice made there changes the colour scheme and nothing below the desktop, so the
module carries it the rest of the way:

- It watches kdeglobals `[General] ColorScheme` through a KConfigWatcher.
- When that key names a scheme KDOS ships (`KDOS<Title>` under `/usr/share/color-schemes`) that
  differs from the accent in `~/.config/kdos/accent`, it runs `kdos theme --from-plasma <accent>`.
- That command carries the choice to the terminal programs, the Qt 5 palette, the wallpaper, the
  lock screen, the greeter, the boot menu and the console. It skips applying the global theme, so
  the run it starts cannot start another.

A scheme that is not KDOS's, or one that lives only in the user's own `color-schemes` directory,
changes nothing. See [kdos theme](../../../docs/kdos/04-programs/kdos-command.md#kdos-theme).

**It offers the application sets on a stick.** A set is a `*.ktar` file, which `kdos app export`
writes. When a removable volume is mounted, the module lists the top of it once, off kded's
thread, looking for such files. It offers up to three in one notification whose buttons open each
in Discover (`plasma-discover --local-filename <file>`). There KDOS's backend imports the set
offline and verifies every pack. Nothing is imported by the module itself.

**It starts Samba for a login that can share folders.** Samba is the software that shares folders
with other computers over the network, and `smbd` is its server. Three facts lead to this job:

- A folder shared from Dolphin's Share tab is a file `net usershare add` writes into
  `/var/lib/samba/usershares`. `net` turns every name in the share's ACL (its list of who may
  use it), Dolphin's `Everyone` among them, into a SID, the security identifier Windows file
  sharing uses for an account, by asking the local `smbd`. With `smbd` down the share fails and
  nothing is written.
- [samba](#port-samba)'s service script starts `smbd` at boot once the `sambashare` group has a
  member.
- An account the Share tab has just added to the group is a member from its next login, which can
  come before the next boot.

So when a session of a member loads the module, it calls `StartFileSharing` on
[kdos-powerd](#port-kdos-powerd)'s `io.kdos.Power1`. That daemon asks polkit, the service that
decides whether a user may carry out a privileged action. The action is
`io.kdos.filesharing.start`, granted to the person at the machine. The daemon then runs the
service script's `start`. With `smbd` already running that starts nothing. A failure raises one
notification per reason in a session.

**It starts plasmashell again when it stops.** plasmashell is the program that draws Plasma's
panels and desktop. plasma_session starts it once and supervises nothing. plasmashell exits
normally when KWin crashes or is replaced, and KCrash restarts it only after a crash signal. The
module watches `org.kde.plasmashell` on the session bus. Once the name has been gone for three
seconds and ksmserver's `isShuttingDown()` answers false, it starts `plasmashell`, at most five
times in any minute. Past that it shows one `kdialog` warning window, "Desktop shell keeps
stopping", whose **Start Again** button starts plasmashell. A notification would wait for the
notification server, which is plasmashell itself, so the module sends `shellRespawnLimit` only
where `kdialog` is missing. See
[How plasmashell is kept running](../../../docs/kdos/04-programs/plasma-shell.md#how-plasmashell-is-kept-running).

A settings page or a script can ask what the last accent run did and start another. The module's
state is on the session bus, the D-Bus message bus of one login, at `org.kde.kded6`
`/modules/kdos`, interface `io.kdos.Kded1`:

- the methods `accent()`, `syncState()` (`idle`, `running` or `failed`), `lastError()` and
  `resync()`;
- the signals `accentSynced` and `accentSyncFailed`.

`resync()` runs `kdos theme --from-plasma` even when the accent file already names the scheme's
accent. The command writes that file before its other steps, so a run that failed half way leaves
it in step. A failure therefore stays `failed` until a run succeeds or the file is written again
by a `kdos theme` run by hand.

## Flags
- `-S "$PORT_SRC"` — Tells CMake where the sources are: the port's own directory. A port of KDOS's
  own has no tarball, and the build tree is made in the empty `$SRC`.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the plugin into Qt's own plugin directory,
  `/usr/lib/qt6/plugins`. That is where kded6 looks for `kf6/kded`.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The QtTest suite in `tests/` is run by
  `testing/plasmatest.sh` in the development container, not by the image build.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix and its library directory, which ECM (KDE's CMake modules) would otherwise
  put under `lib64`, and ask for an optimised build.

## Notes
**The module id.** The id is the bare word `kdos`, not a dotted `org.kdos.*` plugin id. kded
registers every module on the bus at `/modules/<id>`, and a dot is not allowed in an object path,
so a dotted id would load and never be reachable.

**What wakes the accent watcher.** A notified write is what wakes it: a write made with KConfig's
notify flag, which tells the programs watching the file that it changed. Plasma's colour and
global-theme pages, and `plasma-apply-colorscheme` and `plasma-apply-lookandfeel`, all write
kdeglobals that way. A scheme set by editing the file by hand is noticed at the next login, when
the module compares once on load.

**Running the theme command.** `kdos theme` is looked for on the session's `PATH` and then in
`/usr/local/bin`, where kdos-tools installs it, because kded6 inherits whatever `PATH` the session
started with. A run that has not finished after a minute is stopped. A run that fails, or a
command that cannot be started, raises one notification per accent and reason in a session, with
the last line the command printed.

One outcome is not a failure: a boot menu and login screen left alone because kdos-powerd refused
or did not answer. `kdos theme` says so and exits 0. That is what keeps a user outside `wheel`,
and the live medium, from a notification at every accent change.

**The stick offer.** Every file name in the offer comes off the stick. It is therefore escaped
before it reaches the notification's rich text, and it reaches Discover only as one element of an
argument vector. Only a name ending in `.ktar`, in lower case, is offered. That is the spelling
KDOS's Discover backend and the installer open, and an offer Discover cannot open would be an
empty page. A symlink, a hidden file, an empty file and anything below the top directory are never
offered, and the listing stops after 4096 entries. A volume already mounted when the session
starts is offered the next time it is mounted, not at every login.

**Who the module starts Samba for.** Membership is what the session's credentials can do. The
module checks whether the session can write into the usershare directory. That directory is
root's, group `sambashare`, mode 1770, so only a member can write into it. In any other session
the module makes no call and logs once why, and that session cannot share a folder either. The
call is made once per login and never again in it. A group joined during the session counts from
the next login, as it does for `net usershare` itself.

**Restarting plasmashell.** The three seconds the module waits before it starts plasmashell cover
`plasmashell --replace` and KCrash's own restart, both of which leave the name free for a moment.
A start inside that gap is still harmless, because plasmashell is a unique KDBusService and a
second copy exits. A logout is told apart by asking ksmserver, which answers true while it is
closing the session and is gone, or silent, once it has; either starts nothing. A plasmashell that
exits before it takes its name drops nothing the watcher sees, so every start is followed by one
look twenty seconds later.
