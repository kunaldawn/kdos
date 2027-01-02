# Principles

These are the rules every change to KDOS is held to. Each section says what the rule is and
what it prevents, and what it costs where the cost is real. [Decisions](decisions.md) covers the choices that could have gone the
other way.

| Principle | What it prevents |
|---|---|
| [No systemd init, units or service manager](#no-systemd-init-units-or-service-manager) | One component owning init, services, logging, devices and the network |
| [No Xorg server](#no-xorg-server-and-one-carve-out) | A second display stack on the login path |
| [The desktop is KDE Plasma](#the-desktop-is-kde-plasma) | A desktop KDOS would have to maintain alone |
| [Built from source](#everything-that-runs-on-the-host-is-built-from-source) | Binaries nobody can read or rebuild |
| [Offline by construction](#offline-by-construction) | Builds that stop working, and a machine that uses the network unasked |
| [Reproducible by construction](#reproducible-by-construction) | Signed packages nobody can check |
| [One implementation of an idea](#one-implementation-of-an-idea) | Two answers to one question |
| [Absent, never partial](#a-thing-that-does-not-parse-whole-is-absent-never-partial) | Acting on half-read data |
| [Never invent a number](#never-invent-a-number) | A missing reading shown as a real one |
| [Measure rather than assume](#measure-rather-than-assume) | Claims nobody checked |
| [Say what cannot be enforced](#say-what-cannot-be-enforced) | Confinement that exists only in a settings file |
| [Documentation describes the present](#documentation-describes-the-present) | Comments about a past nobody can act on |
| [Every change updates its documentation](#every-change-updates-its-documentation-in-the-same-change) | Pages that contradict the code |

<a id="no-systemd"></a>

## No systemd init, units or service manager

Each job systemd does elsewhere is done here by a separate program that does only that job.

| Job | KDOS uses |
|---|---|
| Init | sysvinit's `init`, with runlevels in `/etc/inittab` |
| Services | Numbered scripts in `/etc/init.d/`, run by `rcS`; [`ksvc`](../06-reference/glossary.md#ksvc) keeps each daemon running |
| Logins, seats and sessions | `elogind`, serving `org.freedesktop.login1` |
| Each user's services | [`turnstile`](../06-reference/glossary.md#turnstile), which runs the scripts in `/etc/kdos/user-services/` under `ksvc` |
| The sd-bus library | `basu` |
| Devices | `eudev` |
| Message bus | `dbus` |
| Name, clock, language, keyboard | `kdos-settingsd`, serving `hostname1`, `timedate1` and `locale1` |
| System updates | `kdos-sysupdated`, serving `sysupdate1` |
| Network | NetworkManager, or `dhcpcd` when it is turned off |
| DNS cache | `dnsmasq`, on `127.0.0.1` and `::1` |
| Time | `chrony` |
| System log | `sysklogd` |
| Crash records | A line in the system log. A program leaves a core only if its shell raised `ulimit -c` |
| Scheduled jobs | `snooze`, and `cronie` for the crontabs users write |

`kpkg` refuses a package that installs anything under `usr/lib/systemd` or `lib/systemd`. A recipe
whose upstream installs units deletes them.

`eudev`, `basu` and `elogind` come from systemd's source and run on their own. Elogind is the large
one. It is here because Plasma is built on `login1`: SDDM, KWin, PowerDevil and the lock screen all
need it.

A KDOS daemon may serve a D-Bus interface that systemd also serves, and
[The daemons](../04-programs/daemons.md) documents which part of it. KDE's pages call these
interfaces, and nothing of systemd stands behind them.

What this costs:

- Nothing starts on demand when a program connects to its socket. Every service is started by a
  script.
- KIO starts applications without systemd scopes, so System Monitor cannot group processes by
  application.
- DrKonqi, KDE's crash reporter, is not ported, because its build requires libsystemd. A crash
  leaves a line in the system log and no dialog.
- A box can have memory and CPU limits only when it is started from a login that elogind tracks. See
  [Containers](../03-architecture/security-model.md#containers).

## No Xorg server, and one carve-out

There is no `xorg-server` port, no X11 session and nothing of X on the login path. KWin alone owns
the screen and the input devices. An Xorg server would be a second complete display stack to build
and secure.

The login screen is SDDM, whose greeter runs on `kwin_wayland`. That KWin is started without
`--xwayland`, so no X server runs before somebody logs in.

`/etc/X11/` must never exist. `kpkg` refuses a package that installs anything under `etc/X11`.

The one exception is Xwayland. KWin starts it in a user's session for applications that have no
Wayland path, boxed or native, such as Xastir, VLC 3 and programs written in Motif, Tk or Java's
Swing. Each of their windows is an ordinary window that KWin places and decorates.

An application may link any X client library it needs; the `x11` shelf holds them. The X core fonts
(`font-misc-misc`, `font-adobe-75dpi`, `font-cursor-misc`) are installed on the host, because
Xwayland runs there and cannot see a font inside a box.

## The desktop is KDE Plasma

KDOS does not write a desktop. The desktop is KDE Plasma on KWin, Wayland only, with KDE Gear's
applications.

What KDOS adds goes where Plasma already loads code from: System Settings modules, applets, a
KRunner runner, KWin effects and scripts, a Discover backend, the look packages and the installer's
window. This code lives in `src/desktop/`. It may link Qt 6, KDE Frameworks 6 and Plasma's
libraries, and no other toolkit.

**Code that links no toolkit.** Nothing under `src/system/`, `src/daemons/` or `src/art/`, no
`libk*` library, and no KDOS program that runs as root or before the login links a toolkit. These
are the programs you repair a machine with when the desktop is broken, so a broken Qt must not stop
them. It also keeps a toolkit's parsers out of KDOS's root processes. A settings page reaches the
root side through a [daemon](../04-programs/daemons.md) and polkit.

**Changing how Plasma behaves.** Use Plasma's own configuration first. KDOS's defaults are in
`/usr/share/kdos/xdg`, below `/etc/xdg`, so your files and the machine owner's override them.

A patch against a KDE module is allowed only where no option exists. One line of its description
says where it stands:

- `Offered upstream: <merge request>`
- `To offer upstream: <group>/<repo>`
- `KDOS-only: <reason>`

The price is weight and a release lock. Qt, KDE Frameworks and Plasma are more code than the
rest of the host. The KDOS code that uses Plasma's internal interfaces is rebuilt and tested again
for every Plasma minor release.

### Applications bring their own toolkit

A native application is built with the toolkit it is written in: GTK 3 or 4, libadwaita, WebKitGTK,
Qt 5 or 6, QtWebEngine, KDE Frameworks, wxWidgets, FLTK or Tk.

Wayland is the default wherever a toolkit has it. `/etc/profile.d/10-wayland.sh` sets
`QT_QPA_PLATFORM="wayland;xcb"`, and leaves `GDK_BACKEND` unset because GTK tries Wayland first. Tk
has only X11, so a Tk application always runs through Xwayland.

GTK applications take the Breeze GTK theme and Plasma's file chooser. Qt 5 applications load `qt5ct`
with colours that [`kdos theme`](../04-programs/kdos-command.md#kdos-theme) writes.

An application is filed on the [shelf](../06-reference/glossary.md#shelf) of what a person does with
it, never by its toolkit. A library's own window is built only where a ported application uses it.

## Everything that runs on the host is built from source

Every program, library and module that runs on the host's own processor is compiled in this tree,
from source pinned by its SHA-256. A release publishes the result, signed with the release key, and
a machine installs a package or an image only when its signature verifies.

To compile instead of downloading, use `kdos update install --source` for one port,
`kdos update apply --source` for an update, or
[`kdos rebuild`](../04-programs/kdos-command.md#kdos-rebuild) for everything.

Five classes are exempt, and nothing else is:

- firmware and code for another processor;
- compiled font data;
- bootstrap seeds;
- data with no other source form;
- JavaScript built upstream.

[Why KDOS](why-kdos.md#what-is-not-built-from-source) lists every port in each class. A new
exemption is added there in the same change. A prebuilt object that fits no class is deleted or
rebuilt.

The applications in the catalogue are outside the rule. They are Debian's packages, run in a box and
are never part of the host.

What this costs is capability. A feature whose only form is an upstream binary, such as
`go build -race`, is absent.

## Offline by construction

**The build.** `make build` starts its container with `--network none`. A recipe that reaches out
fails at once, instead of working for its author and failing for everyone else a year later.
`make fetch` downloads everything beforehand, and checks each file against its recipe.

The work falls on whoever adds a port. A language that downloads its dependencies needs a
[vendor bundle](../06-reference/glossary.md#vendor-bundle), which `make fetch` produces when the
recipe sets `vendoring =`. About 180 ports carry one.

**The running machine.** KDOS uses the network when you ask it to:

- opening Discover or pressing its Refresh, which fetches the release's signed indexes at most once
  an hour and no package;
- `kdos update fetch` and `kdos update apply`;
- `fwupdmgr refresh`;
- installing a port or a catalogue application.

Two things use it without being asked:

- **The clock.** chrony sets it from `pool.ntp.org`. Change the servers in
  `/etc/chrony/chrony.conf`.
- **Your location**, when a program asks for it. GeoClue looks it up at beaconDB from the Wi-Fi
  networks around you. See [Known gaps](../06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked).

Two more apply only in some cases:

- **The live session** fetches `http://networkcheck.kde.org/` to notice a network that wants a
  sign-in. On an installed machine the check is off.
- **Flatpak.** No remote is configured, so nothing happens until you add one. From then on, opening
  Discover refreshes the remote's list when it is over six hours old. The tray notifier looks for
  updates of your Flatpaks after a login, after a long sleep, and when one is installed or removed.

No other shipped timer touches the network. The nightly update check compares what is installed with
what is already on the machine.

Three things other Plasma systems offer are turned off:

- **"Get New…"** is off in every program. A reviewed set of wallpapers, colour schemes, KWin scripts
  and plasmoids is in the base instead.
- **Ratings and reviews** are not fetched by Discover.
- **Telemetry** does not exist here. KUserFeedback is not ported, and the KDE modules that can use
  it are built without it.

In exchange, some data is less fresh. The firmware list is as new as the release, or the last
`fwupdmgr refresh`.

## Reproducible by construction

A package built twice from the same tree is byte-identical, so anyone can check a published package
by building it again:

```sh
kpkg verify --repro <port>
```

`kpkg` makes this true in one place, by packing every package itself with fixed timestamps, owners
and order. A recipe installs files and never rolls its own archive.

Three packages are not identical: `linux`, `python3` and `libcamera`.
[Packaging](../03-architecture/packaging.md#reproducible-packages) says why.

## One implementation of an idea

Where two programs would answer the same question, one owns the answer and the other asks it. Two
copies agree on the day they are written and drift apart afterwards.

- **The palette** is one table in `libkcolor`. The splash, the consoles and every generated colour
  scheme come from it.
- **What is out of date** is `/var/lib/kdos/update.json`, written by `kdos update check`. Discover's
  system-update side reads the same file.
- **Which slot boots next** is written only by `kdos-bootctl`.

When you are about to write a second implementation, make the first one reachable instead.

## A thing that does not parse whole is absent, never partial

A parser treats malformed input as nothing there, never as some of it. Half a structure that looks
complete makes a machine act confidently on something untrue: a half-read boot state could name a
root slot that was never installed.

So when the initramfs cannot read `/EFI/kdos/bootstate`, it boots the `root=` on the kernel command
line. A build snapshot with a damaged manifest is no snapshot. A pack whose footer does not add up
is not mounted.

The cost is that a file with one bad byte is discarded whole.

## Never invent a number

Where the machine does not publish a value, the interface says so and does not show a zero. A `0`
for a missing sensor reads as an idle machine.

- [`kdos-energy`](../04-programs/daemons.md#kdos-energyd) reports shares of CPU energy and no
  watt-hours, because the processor's counters cannot see the panel, the radio or the disk.
- [`kdos cve`](../04-programs/kdos-command.md#kdos-cve) reports a package its database does not
  carry as unknown, never as clean.

## Measure rather than assume

A claim about performance, contrast, timing or size is made only where it was measured.

[`kdos march`](../04-programs/kdos-command.md#kdos-march) is the clearest case. It builds a port
twice, once for your processor's highest x86-64 level, and runs the port's benchmark on both. It
keeps the flags only where the median gain is over 3 per cent plus the measured noise. A port with
no `bench =` line cannot be measured, and is never counted as a gain.

The palette is held to the same rule: a test fails when a colour scheme's text or accent falls below
its [contrast floor](../03-architecture/design-language.md#colour).

## Say what cannot be enforced

KDOS does not offer confinement it cannot deliver. Where a setting is only advice, it says so.

`kdos-box profile <box>` prints what was enforced, not what the profile asked for, and marks with
`!` what could not be. For example, a box that shares the host's devices gets all of `/dev`, so it
cannot be given the speaker and denied the camera.

[`kdos sandbox`](../04-programs/kdos-command.md#kdos-sandbox) offers no option the kernel cannot
hold, and [The security model](../03-architecture/security-model.md#what-is-not-protected) has a
section on what is not protected.

## Documentation describes the present

No document, comment or shipped configuration file records history: not what something was, which
bug a line fixed, or how a lesson was learned. Write the constraint, which is what the code does and
what breaks if it changes. Git holds the rest.

```c
/* WRONG — narrates a past defect */
/* This read the buffer size before the offset, which overflowed on a full
 * buffer and reported EOF. Fixed by clamping first. */

/* RIGHT — states the rule and its consequence */
/* Clamp before the read: a full buffer would otherwise ask for a
 * zero-length read and take the result for EOF. */
```

`testing/docscheck.sh` catches common phrases that narrate the past. It cannot recognise a paragraph
that tells a story in its own words.

## Every change updates its documentation, in the same change

A change in behaviour updates every page, comment and shipped configuration file that describes that
behaviour, before the change is done. The update replaces the old description; it does not append to
it.

A comment that contradicts its code is worse than none, because the next reader will act on it.

## See also

- [Why KDOS](why-kdos.md): what KDOS is, and what is not built from source
- [Decisions](decisions.md): the close choices, and what each costs
- [The security model](../03-architecture/security-model.md): what is enforced
- [Writing ports](../05-developer/writing-ports.md): these rules applied to a recipe

<!-- book-nav -->
---

*Part I — Introduction, chapter 3.* Previous: [2. How KDOS differs](how-kdos-differs.md) · [Contents](../README.md) · Next: [4. Decisions](decisions.md)
