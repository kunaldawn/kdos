## About

`kdos-welcome` is the KDOS tour inside Plasma's Welcome Center, the window that opens at a first
login.

The port is QML pages only (QML is Qt's language for describing a user interface). They go in the
folder Welcome Center reads a distribution's pages from,
`/usr/share/plasma/plasma-welcome/extra-pages`. A CMake project installs them; it installs files
and builds nothing. It also installs `intro-customization.desktop`, which puts the KDOS mark, one
sentence and the "Plasma by KDE" credit on the first page.

The pages, in the order the tour shows them:

| Page | What it offers |
|---|---|
| Accessibility | Switches for the screen reader, reduced motion, sticky, slow, bounce and mouse keys and dwell click; the Fonts page for text size; the two high-contrast accents; the zoom chords |
| Holiday Look | In December only: the switch for `kdos season`, with falling snow (on GPU rendering only) and the snow at the boot and the login screen as options |
| Look | The accents, light and dark, Phosphor mode, Night Light, reduced motion |
| Desk | The three desks, with undo |
| Your System | The system slots and the previous version, when there is one |
| Keys | The few chords that do most of the work, from the bindings in force |
| Privacy and Network | What is fetched and when, the captive-portal check, the firewall, the wallet |
| Help and Library | Searching the offline library, the KDOS book on this machine and KDOS from Scratch, the terminal's help, and the library applications installed |
| Getting Started | A checklist for a new machine, which stays in the system tray until done, and buttons for Move from Windows and Web Apps |
| Make It Yours | Installs groups of programs prebuilt; under them, Discover, its ports, packs and boxes, and what a box may touch |

Plasma's own Enjoy It! page follows Make It Yours and ends the tour, so an installed machine's tour
holds nine KDOS pages, ten in December. Three more pages are not part of every tour:

- on the live medium, This Computer, straight after Accessibility: each device and whether it
  works, from `kdos hardware`;
- on the live medium, a page after Your System that keeps the session's changes on the stick;
- What's New, opened after an update, or after going back by hand from a newer version this
  account used.

The port also installs `io.kdos.releasenotes.desktop`, the Release Notes entry in the application
menu. Kickoff and KRunner find it under "release notes", "what's new" and "changelog". It opens
What's New on its own, with Finish as its one button.

While the tour is open, the entry instead raises the tour's window with What's New over it, where
Back returns to the tour. This works for two reasons. Welcome Center is a unique D-Bus application:
a second start hands its arguments to the running one and exits (D-Bus is the message channel
desktop programs use to reach each other). And [plasma-welcome](#port-plasma-welcome)'s
`release-notes-pages.patch` has the running window show the pages a second start names.

## Flags

- `-D BUILD_TESTING=OFF` — Builds no tests. The tests are written in QML: `tests/tst_groups.qml.in`
  checks the Make It Yours page's rules in `extra-pages/kdos/groups.js`, `tests/tst_devices.qml.in`
  the This Computer page's in `extra-pages/kdos/devices.js`, and `qmltestrunner` runs both. `testing/plasmatest.sh` builds it in the development container, where Qt's test runner is.

## Notes

**Layout.** The parts the pages share are in `extra-pages/kdos/`: the command runner, the accent
list, the swatches, the desk pictures and the rules of the groups and devices pages. They sit in a folder because
Welcome Center loads every file in `extra-pages` as a page and skips folders.

The folder's `qmldir`, the file that lists a folder's QML types, makes the accent list a
singleton, one object for every page that shows swatches. A folder with a `qmldir` exposes only
the types it names, so the file lists every QML file in the folder. A part added without a line
there cannot be used by any page. `groups.js` and `devices.js` are imported by their paths and need
no line.

**Commands.** A page may only run programs through Welcome Center's `Utils.runCommand`. That
function splits one string on spaces and starts the program directly, with no shell.
`kdos/Run.qml` takes an argument list instead. It refuses to run a list that has an empty
argument or one holding a space, which would otherwise arrive as different arguments.

Every switch runs the command that owns the setting:

- `kdos theme`, `kdos phosphor`, `kdos season`, `kdos desk`, `kdos tiling` and `kdos persist` from
  [kdos-tools](#port-kdos-tools);
- `kreadconfig6` and `kwriteconfig6 --notify` for the KDE keys Plasma watches;
- `dbus-send` for the screen reader and KWin's effects, as KDE's own desktop files call them.

`Run.qml` handles three kinds of command differently:

- A command that changes a setting is counted until it exits, and the page greys its controls
  meanwhile.
- A read is not counted.
- A program that stays open (a settings page, Discover, the browser) is started with `launch`,
  which is not counted either. The page stays usable while the program is open and reports only a
  failure.

A command that fails shows Welcome Center's own failure sentence in a message at the top of the
page. Welcome Center's message ends with all of the command's error output, which for a graphical
program is a page of driver and font warnings, so `Run.qml` cuts it to the sentence and the
command's last line of output. When a command fails, Welcome Center hands back that sentence
instead of the command's output. A page that reads JSON therefore treats anything that does not
parse as the command's "nothing to report" answer.

**This Computer.** `02-Hardware.qml` shows `kdos hardware --json` as it comes, the devices that need
attention first. A level the page does not know is drawn as not checked and never as working, so
only the command's own `ok` is a tick. The command exits 0 for a report with faults in it, because
the page would otherwise be handed Welcome Center's failure sentence and lose the report. It runs
as the session's user, who cannot read the kernel log, so one button runs it with `sudo` in
Konsole.

**Freshness.** The Accessibility and Look pages read their settings again, and the Keys page its
chords (key combinations), whenever the page is shown and whenever the Welcome Center window comes
back to the front. A setting changed in System Settings, by a chord or by `kdos theme` while the
tour is open is then shown as it is.

The Accessibility page also reads them every 1.5 seconds while it is shown, skipping a tick while
one of its own writes is pending. `Meta+Alt+S` and KWin's accessibility chords change a setting
without moving the window, and a page that can only start processes cannot subscribe to the
signal that says so.

The Keys page also needs to read again at a first login, where the clipboard history's action is
registered only after Welcome Center has made the page.

**Colours.** The accent swatches are each accent's colour scheme. They are read with
`kreadconfig6` from the files [kdos-plasma-look](#port-kdos-plasma-look) installs, three keys an
accent, once for every page that shows them. Everything else is the running scheme's roles.

"High contrast" offers the dark and the light accent whose text measures the highest contrast on
its ground. The two are computed from the same files rather than named.

**Phosphor mode.** The Look page offers it only while neither a screen reader nor a magnifier is
on. It can tell because KWin's zoom and magnifier effects are in its list of active effects
exactly while they magnify.

When the session renders in software the switch is disabled and says why.
`kdos phosphor status --json` names two refusals in `refusal`, `session` and `gpu`, the same two
the Look settings page shows, and the page has its own sentence for each. For any other refusal
it shows the `reason` as the command words it.

**Make It Yours.** `95-MakeItYours.qml` lists `kdos update groups --json` and installs the ticked
groups one at a time through `pkexec /usr/libexec/kdos-discover/kdos-ports-helper install <id>`.
That is the prebuilt helper of [kdos-discover](#port-kdos-discover), whose
`kdos update install --prebuilt` takes a group id as well as a port name. Its polkit grant,
`io.kdos.ports.install`, is kept, so one password covers the whole queue. (polkit is the service
that decides whether a program may do something that needs administrator rights.)

A group whose size the command gives as null is not offered. The size is null when the signed
binhost index is not on the machine, or when a package of the group is not prebuilt, and a
prebuilt install refuses both. A binhost is a directory of packages that were already compiled
elsewhere, with a signed index.

When there is no index the page fetches it once as it opens, as Discover's Refresh does. It calls
[kdos-sysupdated](#port-kdos-sysupdated)'s `CheckNew` on the system bus with `dbus-send`, through
`Run.qml`'s `systemCall`, which waits five minutes for the reply. `CheckNew` fetches the signed
binhost index as root, and polkit allows the call to the active session without a password. The
groups are read again when it answers. If there is still no index, the page offers the network
settings and Look Again, which calls `CheckNew` again.

When every row's `binhost` is false, nothing names a binhost for this tree and no refresh can
give it one. That happens in three cases:

- the last binhost step found none named;
- the last fetch refused the published tree as older;
- the machine has no second slot and its refresh fetches no tree.

The page then says that this release installs no group ready-made and offers Discover, which can
build programs on the computer. Its header says only that Discover has every program and can
build them here, without the "downloaded ready to run" that the message under it would
contradict.

**Order.** Welcome Center puts distribution pages after its own, and before its closing Enjoy It!
page.

The Accessibility page is `00-`. [plasma-welcome](#port-plasma-welcome)'s
`early-distro-pages.patch` shows `00-` to `09-` pages straight after the welcome page, so the
number puts Accessibility before anything else is asked. It is the second page at an installed
first login, and the third on the live medium, where the live page comes before the welcome page.
Without the patch it is the first KDOS page. `02-Hardware.qml` and `05-Season.qml` follow it for the
same reason. No other page is numbered below `10-`. Make It Yours
is `95-`, the last KDOS page.

**What is installed.** The image carries the KDOS book but not KDOS from Scratch, which
`kdos-kfs` installs by name. It does not carry the Help Center or the library applications
either, which are groups and ports in Discover.

The Help and Library page therefore asks Welcome Center's `ApplicationInfo` whether a desktop
entry exists:

- Its KDOS from Scratch point reads `kdos-library-kfs-book`. Without it, the point names the
  install command as it is typed, `sudo kdos update install kdos-kfs`. The command needs `sudo`
  since `kdos update install` writes the running root.
- It greys its Open button rather than send the browser to a missing file.
- Its "On this machine" heading is shown only over at least one installed library application.

**Spacing.** `kdos/Flick.qml` insets every page's body by a grid unit, the inset of Welcome
Center's own page heading and description, so a KDOS page's content lines up with them. The Look
page's Accent heading is drawn as the form's section headings are (level 3, primary, centred), so
its four groups read alike.

**Keys.** For each action, the Keys page shows the chord KDOS teaches while it is bound, and the
first bound chord with a modifier otherwise. It reads the chords with the `globalShortcutTexts`
call that plasma-welcome's `shortcut-texts.patch` adds. The page has to choose because
kglobalaccel returns an action's chords in no stable order. The chord column is as wide as the
widest chord.

The Accessibility page names the screen reader and zoom chords the same way, so zoom in reads
`Meta+=` and not its second chord, `Meta++`. So does the Help and Library page for KRunner, whose
launch action carries four chords: it names `Meta+Space`, the Keys page's, on every open.

**Your System.** `kdos-bootctl status --json` is read three ways:

- Two slots: `configured` is true and both `slot_a` and `slot_b` are set.
- One slot: `configured` is true with one of them empty. Here an update is downloaded with
  `sudo kdos update fetch` and written over the running system with `sudo kdos update apply`, the
  same two commands System Versions' help names.
- No boot state: `configured` is false, the live medium.

Each has its own text. Only two slots show the previous version and its System Versions button:
the other two cases have no previous version to start.

**Modes.** The live-medium pages, `02-Hardware.qml` and `35-Persist.qml`, show only when
Welcome Center was started with `--live-environment`, which its kded module passes whenever
`plasma-welcomerc` says `LiveEnvironment=true`. `show` is read the moment a page is made, so each
page reads the argument rather than waiting on a command.

The holiday page, `05-Season.qml`, shows when the machine's local month is December, read the
same way, at the moment the page is made. It only offers the switch: the look stays off until a
person turns it on there or with `kdos season on`, and nothing in the tour turns it off by date.
Its falling-snow option follows `snow_supported` in `kdos season status --json`: on a software
renderer, where `kdos season on --snow` is refused, the option is off and says why.

The launcher entry passes the argument too, on the live medium alone.
`/usr/share/kdos/data-live/applications/org.kde.plasma-welcome.desktop` (from the `fs/` tree) is
upstream's entry with that `Exec`, and `kdos_session_live_data` puts the directory in front of
`XDG_DATA_DIRS` only when the root is the live overlay. A tour reopened from Kickoff on the live
medium therefore keeps the Install, This Computer and Keep Your Changes pages, and an installed machine's
launcher opens the ordinary tour.

The Privacy page reads the same argument. On the live medium, `xdg-live/kwalletrc` turns the
wallet off. The page's wallet paragraph there says the live session keeps no wallet and an
installed system's asks for its own password. It offers no Wallet Settings button, which would
open on the switched-off subsystem. Elsewhere the paragraph shows only on a machine that logs in
automatically.

The Privacy page also offers NetworkManager's captive-portal check, which
[networkmanager](#port-networkmanager)'s `20-kdos-connectivity.conf` names and leaves off, and a live boot turns on. The
page reads the `ConnectivityCheckAvailable` and `ConnectivityCheckEnabled` properties with
`dbus-send --system` and shows the point only where the check is available. Turn On and Turn Off
set `ConnectivityCheckEnabled`, which polkit allows the active session without a password and
NetworkManager keeps across restarts. The text names the address the check fetches and how often,
and selftest fails when it and the configuration name different addresses.

What's New sets `show: false`, so it is never in the tour. It is opened as
`plasma-welcome --pages 90-WhatsNew.qml`, which shows a page whatever `show` says. Two things
open it that way: [kdos-notice](#port-kdos-notice), after an update or after going back by hand
from a newer version this account used, and the Release Notes entry. `tests/launcher.cmake`
checks that the entry's `Exec` names a page in `extra-pages` that reads `kdos update notes`, and
checks its name and keywords.
