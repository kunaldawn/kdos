# Writing desktop software

This chapter is for developers who want to add a piece of KDOS's desktop, or change one that
exists. You do not need to have written KDE software before, but you will get more from the page
if you have built a small Qt program.

KDOS's desktop is KDE Plasma, and the code KDOS writes for it is ordinary Plasma code. The page
calls each separate part a *piece*. The pieces are:

- System Settings modules
- Plasma widgets
- a KRunner runner (KRunner is the desktop's search box, the one Alt+Space opens)
- KWin effects and scripts (KWin is the program that draws and arranges windows)
- a kded module (kded is a background service of the session that loads small helpers)
- a Discover backend (Discover is the software centre)
- Welcome Center pages
- the graphical installer

The code is in three languages:

- C++ against Qt 6, the toolkit that draws Plasma's windows and controls, and KDE Frameworks 6
  (KF6), the libraries KDE programs share on top of Qt
- QML, Qt's language for describing a screen, with Kirigami, KDE's set of QML controls
- JavaScript where KWin takes it

The chapter covers, in this order:

- where the code lives and how a port of it is built
- the names every piece carries
- the toolkit rule that keeps Qt out of the rest of the tree
- each kind of piece and the shape KDOS gives it
- the conventions for colour, strings, layout, accessibility, starting programs and reaching the
  root daemons
- how a change is tested and tried on a running desktop

Read three things first:

- [The design language](../03-architecture/design-language.md). It says how a KDOS piece looks:
  the accents and the colour roles they become, the fonts, motion and Phosphor mode.
- The Part IV chapter for the kind of piece you are writing. Each piece's behaviour is documented
  there, not here:
  - the settings modules and the System Monitor sensors are in
    [System Settings](../04-programs/kdos-settings.md)
  - the runner, the Welcome pages and the widgets are in
    [The Plasma shell](../04-programs/plasma-shell.md)
  - the Discover backend, the update notifier and `kdos-sysupdated` are in
    [Discover](../04-programs/discover.md)
  - KWin's patches, effects and scripts are in [KWin](../04-programs/kwin.md)
- [Writing ports](writing-ports.md). Every piece is a [port](../06-reference/glossary.md#port),
  which is KDOS's word for one piece of software as the repository describes it: a directory
  holding the recipe that builds it. A piece is built and packaged like any other port.

You can call a piece finished when all of these are true:

- it builds from its own port
- it passes its tests in the development image
- it names every control for a screen reader
- it takes every colour from the theme
- its behaviour is written in the book

## What KDOS writes for Plasma

This table lists every piece, so you can find one that is close to what you want to write and read
its source. Every piece is a port under `src/desktop/<name>/`. Most are Qt. Two are C programs
that speak to Plasma over D-Bus and link no Qt at all. D-Bus is the message system that programs
on one machine use to call each other.

| Port | Kind | What it is |
|---|---|---|
| `kcm-kdos-system` | System Settings module | The A/B system slots: which version starts, its trial, where updates come from |
| `kcm-kdos-boxes` | System Settings module | Per-box permissions, grants, colour and lifecycle, over `kdos-box` |
| `kcm-kdos-firewall` | System Settings modules | The firewall's named services through `kdos-powerd`, encrypted DNS through `kdos-settingsd`, and the prompt that offers to let a blocked program in |
| `kcm-kdos-look` | System Settings module | One accent everywhere, and Phosphor mode |
| `kcm-kdos-health` | System Settings module | The Health page of Info Center and System Settings, and the KDOS rows of About this System |
| `ksystemstats-kdos` | ksystemstats plugin, sensor face and page | System Monitor's KDOS sensors: boxes, energy by application, the A/B slots; the KDOS Meters face and page |
| `plasmoid-kdos-privacy` | Plasma widget | Microphone, camera and screen lamps in the tray, naming the program and its box |
| `plasmoid-kdos-checklist` | Plasma widget and QML module | The first-run checklist, ticking itself as each step is done |
| `kdos-runner` | KRunner D-Bus runner, in C | The `kdos` verbs, favourites, routes, packs on the boot medium, shortcuts, the offline library and the local language model in KRunner |
| `kdos-notice` | Session program, in C | The system's notices: restarts after an update, CVEs, the trial slot, a rollback, memory kills, missing firmware; confirms a booted slot |
| `kded-kdos` | kded6 module | Keeps the accent in step with Plasma, offers the sets it finds on a stick, starts Samba for a login that can share folders, and restarts a plasmashell that has stopped |
| `kdos-discover` | Discover backend and notifier plugin | Packs, boxes and ports in Discover, and the A/B update notifier |
| `kio-library` | KIO worker | `library:/`, the offline library as a folder in Dolphin and the file dialogs |
| `kdos-transcribe` | KIO file-item action plugin | Transcribe in Dolphin's menu for audio and video, offline, while a speech model is installed |
| `kdos-migrate` | Two Kirigami applications, and a root helper in C | Move from Windows: files, bookmarks and a Firefox profile from a Windows volume opened read-only; and what a double-clicked Windows program answers |
| `kdos-webapps` | Kirigami application | Web Apps: a site as an application, over `kdos webapp` |
| `kdos-kwin-motion` | KWin effects (JavaScript) | Windows unfold and fold, the splash powers on, logout powers down |
| `kwin-effect-kdos-keys` | KWin effect (QML) | The key card on `Meta+F1` and `Meta+/` |
| `kwin-script-kdos-runraise` | KWin script | One key per terminal program raises its Konsole window or opens one |
| `kwin-script-kdos-window-memory` | KWin script | A program's window opens where its last one closed |
| `kdos-plasma-look` | Plasma packages, generated | The eight global themes, the `kdos` Plasma style, the three desks, KSplash, and the defaults under `/usr/share/kdos/xdg` |
| `kdos-welcome` | Welcome Center pages | The KDOS tour: accessibility, the look and Phosphor mode, the desk picker, the system, persistence, software, the library, keys, privacy, help, getting started, what's new and making it yours |
| `kdos-installer-gui` | Kirigami application | The graphical installer, a front end over `kinstall` |

The full-screen CRT effect of Phosphor mode is not among them. It is a built-in KWin effect, added
by a patch to the `kwin` port. KWin refuses a compiled effect that lives outside its own source
tree and was built for another point release, so the effect has to be built with KWin itself. See
[KWin](../04-programs/kwin.md).

## Where the code lives

A new piece goes in a directory of its own, `src/desktop/<name>/`. That directory holds four
things:

- `kpkgbuild`, the recipe's metadata, with no `source =` line because the code is already in the
  tree
- `build.sh`, the commands that build it
- `kfs.md`, the notes that explain the port
- the sources

This is a port of KDOS's own; see [A port of KDOS's own](writing-ports.md#a-port-of-kdoss-own).

The build runs in numbered stages called [phases](../06-reference/glossary.md#phase), and each
phase has a list of the ports it builds. A piece's recipe is named in the `src-desktop` section of
`script/phases/50_desktop/packages.txt`. `50_desktop` is the only phase whose `PORT_REPO` includes
`src/desktop` and `src/daemons`. It is also the phase that installs KWin, `plasma-workspace`,
Discover and the rest of the session these pieces build against.

No port from `41_system` to `44_apps` may depend on a `50_desktop` port, because those phases are
built first. A piece is therefore never a dependency of an application.

Code that is not part of the session lives elsewhere, even when a piece uses it:

- box and system infrastructure written in C (`kdos-boxsock`, `kinstall-core`) is under
  `src/system`
- root daemons (`kdos-sysupdated`, `kdos-settingsd`) are under `src/daemons`
- generated artwork (`kdos-theme`, `kdos-wallpapers`, `kdos-sddm-theme`) is under `src/art`

### The build.sh

`build.sh` is the script that compiles the piece and installs it into the package. A Qt piece uses
the same CMake commands as every KDE port. CMake is the build tool most KDE software uses. The one
difference is that it is configured from `$PORT_SRC`, the port's own directory: the port has no
tarball to unpack, so the build tree is made in the empty `$SRC`.

```bash
cmake -S "$PORT_SRC" -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D BUILD_TESTING=OFF \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
```

The first command configures the build, the second compiles, and the third installs the result
into `$PKG`, the directory that becomes the package. Two of the flags need a word here:

- `KDE_INSTALL_USE_QT_SYS_PATHS=ON` puts plugins and QML modules in Qt's own directories, where
  Plasma looks for them. The flags are explained in
  [Writing ports](writing-ports.md#kde-frameworks-plasma-and-gear).
- `BUILD_TESTING=OFF` keeps the tests out of the package. The test runner turns it on (see
  [Testing a piece](#testing-a-piece)).

A piece can also have a helper program written in C. Such a piece compiles the helper after the
CMake build with `gcc`, against `src/libs`, as any C program of KDOS's own does. `kdos-discover`
builds `kdos-ports-helper` that way. It also builds `kdos-ports-builder` from the same source with
`-DKPH_BUILD`. See [The C libraries](c-libraries.md#how-the-libraries-are-built).

### The CMakeLists.txt

`CMakeLists.txt` tells CMake what to build. Every Qt piece starts the same way:

1. Find ECM (Extra CMake Modules, KDE's additions to CMake).
2. Include `KDEInstallDirs`, `KDECMakeSettings` and `KDECompilerSettings`.
3. Find the Qt 6 and KF6 components it uses, at stated minimum versions.
4. Define its translation domain, the name under which its translated strings are looked up.
5. End with `feature_summary(... FATAL_ON_MISSING_REQUIRED_PACKAGES)`, so a missing component stops
   the configure instead of dropping a feature.

Put the logic a test needs into a static library of its own, and link that library into both the
plugin and the tests. A test cannot load a plugin into System Settings or plasmashell, so logic
that lives only in the plugin cannot be tested. From `kcm-kdos-look`:

```cmake
add_definitions(-DTRANSLATION_DOMAIN=\"kdos-kcm-look\")

add_library(kdoslook STATIC kdoscommand.cpp kdedclient.cpp accentmodel.cpp lookcontroller.cpp)
set_target_properties(kdoslook PROPERTIES POSITION_INDEPENDENT_CODE ON)

kcmutils_add_qml_kcm(kcm_kdos_look SOURCES lookkcm.cpp)
target_link_libraries(kcm_kdos_look PRIVATE kdoslook KF6::CoreAddons KF6::KCMUtilsQuick Qt6::Qml)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

The tests use `ecm_add_test` with `Qt6::Test`. A test that drives a command does not run the real
program. A compile definition points it at a fake under `tests/` instead.

## Names

A piece registers many names with the desktop: services, settings modules, plugins, translations.
Every name a piece introduces carries KDOS's prefix, so nothing it registers can collide with
KDE's or with an application's. Use this table to pick the right form:

| Name | Form | Examples |
|---|---|---|
| C++ namespace | `Kdos` | `Kdos::KdosCommand`, `Kdos::LibraryShelf` |
| D-Bus service and interface | `io.kdos.*` | `io.kdos.Runner`, `io.kdos.Kded1`, `io.kdos.Slots1`, `io.kdos.Power1` |
| polkit action | `io.kdos.*` | `io.kdos.firewall.set`, `io.kdos.slots.bless`, `io.kdos.slots.install-route`, `io.kdos.ports.install`, `io.kdos.ports.remove`, `io.kdos.ports.build`, `io.kdos.installer.run`, `io.kdos.migrate.open` |
| System Settings module | `kcm_kdos_*` | `kcm_kdos_look`, `kcm_kdos_system` |
| Plasma package and plugin id | `org.kdos.*` | `org.kdos.privacy`, `org.kdos.meters`, `org.kdos.desk.tiling` |
| KWin effect and script id | `kdos_*` | `kdos_unfold`, `kdos_keys`, `kdos_runraise` |
| Translation domain | `kdos-<piece>` | `kdos-kcm-look`, `kdos-plasmoid-privacy`; `kcm-kdos-system` and `kcm-kdos-boxes` use their module ids, `kcm_kdos_system` and `kcm_kdos_boxes` |
| Exported C symbol | its library's prefix | see [The C libraries](c-libraries.md#the-set) |

polkit, which appears in the table, is the service that decides whether a user may carry out an
administrative action. Each such action has a name.

`testing/preflight.sh`, the script that checks the tree's wiring, looks at these names for you. It
reads every KDOS `metadata.json` and plugin JSON for what Plasma and KCMUtils refuse to load
without: a name, a package id, a widget's API version. It also refuses a KDOS widget, global
theme, desk layout or wallpaper whose id is outside `org.kdos.*`.

## The toolkit rule

A toolkit is a library that draws windows, buttons and text. The rule decides which KDOS code may
link one, and it exists so that the root daemons, `kpkg`, `kinstall` and `kdos-appbox` stay small
and start before the session exists.

The rule has three parts:

- Only code in `src/desktop` may link Qt 6, KDE Frameworks 6 and the Plasma libraries built on
  them.
- No KDOS code links anything else from the toolkit list: no GTK, no libadwaita or WebKitGTK, no
  Qt 5 or KF5, no wxWidgets, FLTK or Tk, and no Xlib named directly. The KF6 libraries reach Xlib
  themselves, and that is allowed.
- Every other area of `src/` (`src/system`, `src/daemons`, `src/art` and `src/devtools`) keeps the
  full ban and links no toolkit at all.

There is one exception inside `src/desktop`. A program there is held to the full ban as well if it
is set-id (marked to run with the rights of the user or group that owns the file, not of the
person who starts it), installed under `sbin`, or started by
[`rcS`](../06-reference/glossary.md#rcs), the script that brings the system up at boot. Code that
runs as root or before anyone has logged in links no toolkit.

`testing/preflight.sh` enforces this on the built tree. A compiled program lists the shared
libraries it needs in its `NEEDED` entries. The check reads those entries for every ELF file (the
format of compiled programs and libraries on Linux) that a `src/` port installs. It also reads the
entries of each library those name, one level down. It then names each file that breaks its area's
rule.

Before it trusts its own answer, the check proves itself on `testing/fixtures/toolkit`, a set of
small test cases. There, each of these must be refused:

- a Qt link in `src/system`, `src/daemons` and `src/art`
- a GTK, Qt 5 or Xlib link in `src/desktop`
- a Qt link from a set-id, `sbin` or `rcS`-started program

A module linking Qt 6 and KF6 must pass. Why the desktop is Plasma and the rest of KDOS links no
toolkit is in [Principles](../01-philosophy/principles.md).

## Kinds of piece

Each kind of piece has a shape Plasma expects and a few KDOS habits on top. Read the section for
the kind you are writing.

### A System Settings module

A System Settings module is a page of settings. KDE calls it a KCM, and it is a QML page inside a
plugin. The parts are:

- **The plugin.** `kcmutils_add_qml_kcm()` builds the plugin and compiles the page from
  `ui/main.qml` into it.
- **The JSON file.** The plugin's JSON beside the sources carries its name, icon and description,
  the category it sits under (`X-KDE-System-Settings-Parent-Category`), its search keywords
  (`X-KDE-Keywords`) and its help link (`X-DocPath`).
- **The page.** It is a `KCM.SimpleKCM`, or a `KCM.ScrollViewKCM` for a page that is one long list,
  and it holds a `Kirigami.FormLayout`.
- **The controller.** The page talks to a C++ controller the plugin exposes. The logic lives in the
  controller, and the controller is what the tests drive.

`X-DocPath` connects the module's Help button to this book. It names the module's section of the
book under `help:/`: `kdos/04-programs/kdos-settings.html#<anchor>`. System Settings' Help button
opens `help:/` followed by the key. KIO, KDE's library for opening files and other addresses, has a
`help:` worker that finds the page through `/usr/share/doc/HTML/en/kdos`, the link `kdos-doc`
installs to the book (see [Help](../04-programs/kdos-settings.md#help)).

`testing/anchorcheck.py` fails when the anchor names no heading of that page. If you rename a
heading without changing the JSON, the check catches it.

### A Plasma widget

A Plasma widget, also called a plasmoid, is a small item on a panel, in the system tray or on the
desktop. It is built with `plasma_add_applet(org.kdos.<name> QML_SOURCES ... CPP_SOURCES ...)`.

It carries a `metadata.json` with `X-Plasma-API-Minimum-Version` 6.0. plasmashell, the program
that draws the panels and the desktop, needs that key before it will load the widget at all. A
widget that belongs in the system tray also names its `X-Plasma-NotificationAreaCategory`.

A widget can have a C++ applet class behind its QML. Such a widget does three things:

- it registers the class with `QML_ELEMENT` (and `QML_UNCREATABLE`)
- it passes `QML_ARGS DEPENDENCIES org.kde.plasma.plasmoid` to `plasma_add_applet`
- it reads the class's members through `Plasmoid as <Alias>.<Class>` after
  `import plasma.applet.org.kdos.<name> as <Alias>`

The third step is needed because the attached `Plasmoid` is typed as the base `Plasma::Applet`,
which does not have your class's members. qmllint, Qt's checker for QML files, runs in
[`make plasmatest`](testing.md) and fails a member read through the plain `Plasmoid`.

A widget reads its settings through a `var` property that holds its configuration map
(`readonly property var settings: Plasmoid.configuration`). A wallpaper's `configuration` and a
System Monitor face's `controller.faceConfiguration` are read the same way. The QML type
information that libplasma and libksysguard install describes that map as a
`KConfigPropertyMap` with no members, so qmllint fails every setting read through it directly.
Held as a `var` it is the same map, and a binding on one of its settings still follows the
setting.

A `QModelIndex`, the handle a Qt model gives for one of its items, is opaque to qmllint in the
same way. QML hands an index back to its model (`model.data(model.index(row, 0), role)`) and never
reads a member such as `row` from one.

A QML module that several pieces import is built and installed as a module of its own. The
checklist's `org.kdos.checklist` is one: the Welcome pages show it as well.

### A KRunner runner

A runner supplies results to KRunner as you type. `kdos-runner` is a C program that answers
KRunner's D-Bus runner API. Two files connect it to KRunner:

- a `krunner/dbusplugins/*.desktop` file with `X-Plasma-API=DBus2`, which names the service and
  object path
- a D-Bus service file, which starts the program on the first query

It links `basu` (the D-Bus library KDOS's C programs use), SQLite, `libkbase`, `libkxdg` and
`libkcolor`, and no Qt. It is therefore not rebuilt for every Plasma release, and a crash costs
KRunner one runner's rows rather than its process.

KRunner asks a runner for matches with `Match`, and tells it to act on one with `Run`. `Run`
executes only the argument vector (a program and its arguments, held as a list) that its own
`Match` built for that row. An id it did not hand out does nothing.

### KWin effects and scripts

Effects change how windows are drawn and animated. Scripts change how windows behave. KWin loads
three kinds of package from `share/kwin`:

- a JavaScript effect (`KWin/Effect` with `X-Plasma-API` `javascript`)
- a QML effect (`declarativescript`)
- a KWin script (`KWin/Script`)

Each is installed with ECM's `kpackage_install_package`. Each keeps working across KWin releases,
because it reaches KWin through its scripting API rather than its C++ classes.

A compiled effect does not keep working. KWin embeds its version in the plugin's interface id and
refuses one built for another release. For that reason KDOS's one compiled effect is carried as a
patch to the `kwin` port.

A package's QML imports KWin's types as `import org.kde.kwin as KWinComponents` and names every
one qualified (`KWinComponents.ShortcutHandler`), as KWin's own effects do. A shortcut a script or
effect registers is checked against every other binding the session makes (see
[Shortcuts](#shortcuts)).

### A kded module

A kded module is a helper with no window that runs for the whole session. `kded-kdos` is a kded6
plugin, and it does four things:

- it loads with the session
- it watches configuration with `KConfigWatcher` and devices with Solid, KDE's hardware library
- it raises notifications through the events in its `.notifyrc`
- it serves `io.kdos.Kded1` at `/modules/kdos` for the pieces that ask it something

### The Discover backend

A backend teaches Discover about a kind of software. `kdos-discover` shows packs, boxes and ports
as Discover resources, and its notifier puts the A/B update into Plasma's update notification.

It links `libdiscover` and the notifier plugin API. Both are internal to Discover and change
between Plasma releases, so the backend is rebuilt and its tests run on every Plasma bump. The
behaviour is in [Discover](../04-programs/discover.md).

### Plasma packages and Welcome pages

A Plasma package is a directory of files Plasma installs as one unit, such as a theme or a desk
layout. `kdos-plasma-look` writes its packages at build time. `genlook.py` and `kdos-theme` expand
the palette into the eight global themes, the colour schemes, the Plasma style, the desk layouts
and KSplash. Because the files are generated, no accent is ever spelled by hand.

`kdos-welcome` installs Welcome Center's extra pages. A patch to `plasma-welcome` decides where
they appear. A page whose file name starts `00-` to `09-` (KDOS's Accessibility page) is shown
straight after the welcome page and before Plasma's own. Every other page keeps its place before
the last page.

A piece that ships a package Plasma installs is checked by `kpackagetool6` in the test run.

### Session programs in C

A piece with no window of its own can be a C program on the session bus, the D-Bus that belongs to
one logged-in user. `kdos-runner` and `kdos-notice` are such programs. A program like this:

- links `basu` for D-Bus and the `libk*` libraries it needs
- keeps the [C libraries](c-libraries.md)' rules (no shell, no `system()`)
- is tested by `testing/selftest.sh` on a bare host, on a fake session bus where it needs one

## Conventions

These are the habits every piece shares. Where a script checks one, the section names the
script.

### Colour

Take every colour from the theme, and write no colour value into the code yourself. In QML the
theme is `Kirigami.Theme`: its `textColor`, `highlightColor`, `negativeTextColor` and the rest,
under the colour set the item asks for. In C++ it is `KColorScheme`. Each of these named colours is
called a role.

The reason is that the KDOS accents reach Plasma only as the colour schemes generated from
`libkcolor`'s palette. A role follows the accent, the light and dark switch and Phosphor mode. A
literal follows none of them and is unreadable on at least one of the eight schemes. A swatch that
shows another scheme reads that scheme's roles through `KColorScheme` too, as `kcm-kdos-look`'s
accent picker does.

Choosing the right role for the accent takes some care:

- `highlightColor` is the selection, not the accent. On a dark accent it is the accent darkened
  until the view's text reads on it.
- A mark drawn to show the accent itself (a rule, an outline, a sparkline, a swatch's stripe)
  reads `focusColor`, or `KColorScheme::FocusColor` in C++. That role is the accent held to a
  contrast of 3:1 in every set but the Selection.
- Text in the accent (a heading, a readout) reads `linkColor` or `activeTextColor`,
  `KColorScheme::LinkText` or `KColorScheme::ActiveText` in C++. Those roles hold the accent to the
  4.5:1 text floor. `focusColor` on text fails that floor on any accent that clears only 3:1.

See [the role mapping](../03-architecture/design-language.md#the-role-mapping).

`testing/preflight.sh` checks this. It reads every `.qml`, `.js`, `.cpp` and `.h` under
`src/desktop` (and the QML and JavaScript under `src/art`) with comments removed, and fails any of
these:

- a quoted `#rgb`, `#rrggbb` or `#aarrggbb`
- a `Qt.rgba`, `Qt.hsla` or `Qt.hsva` built from numbers
- a `QColor` built from numbers or a string
- a `Qt::GlobalColor` other than `transparent`
- a named colour assigned to a colour property

Tests are not read, because their colours are the values they check a role mapping against.

A literal can be a colour that no scheme supplies. Such a literal is let through by an entry in
the check's allow list. The entry names its file and its exact text, with the reason beside it. A
whole file is never let through.

### Strings

Every string a person reads goes through KI18n, KDE's translation library. In QML use `i18n()`,
`i18nc()` with a context, or `i18ndc()` with the piece's domain. In C++ use `KLocalizedString`.

The image ships English only (see
[Known gaps](../06-reference/known-gaps.md#every-program-speaks-english)), and the strings stay
translatable all the same.

A context says what the string is: `@title:group`, `@label`, `@action:button`. It also makes a
short word unambiguous to the next reader.

### Layout and messages

A piece follows the KDE Human Interface Guidelines, KDE's rules for how an interface is laid out.
In practice:

- A settings page is a `Kirigami.FormLayout`. Its groups are `Kirigami.Separator` items with
  `Kirigami.FormData.isSection`, and its labels go on `Kirigami.FormData.label`.
- An error, a warning or a step the person must take is a `Kirigami.InlineMessage` at the top of
  the page, closable where it can be dismissed.
- Sizes and spacing come from `Kirigami.Units`, never from pixel counts, so a page scales with the
  font and the output.

### Accessibility

Every control has an accessible name, which is the text a screen reader speaks for it. A stock
Kirigami or Qt Quick Controls control with a text of its own has one already. Anything else (a
swatch, a lamp, an icon button, a custom delegate) sets `Accessible.role` and `Accessible.name` to
the words a screen reader should say.

The AT-SPI gate checks this (see [Testing a piece](#testing-a-piece)). AT-SPI is the interface
screen readers use to learn what is on the screen. The gate reads each KDOS module, Welcome page
and installer page as a screen reader would, and fails a visible control without a name.

### Starting a program

A piece starts another program with `QProcess`, giving it a program path and an argument list:
`setProgram()`, `setArguments()`, `start()`.

Do not use `sh -c` or a single command string. A box name, a file name or a package name that
reaches a shell is an injection point: a name containing shell characters could run a command of
its own. The C libraries keep the same rule with their argument-vector builder.

A few more habits make a started program dependable:

- Find the program with `QStandardPaths::findExecutable()`. For the `kdos` command, fall back to
  `/usr/local/bin/kdos`, which a session started without a login shell may not have on `PATH`.
- Give a command a timeout that kills it.
- Read its standard error, so a failure can be shown with its reason.
- A command that must finish once started (an accent switch) is left to finish when its page
  closes rather than killed half done.

### Reaching the root daemons

Some actions need root, the administrator account: changing the firewall, installing software. A
piece never runs as root. It reaches what needs root one of two ways.

**A daemon on the system bus.** A daemon is a background service, and the system bus is the D-Bus
shared by the whole machine. Two daemons matter here:

- `kdos-powerd` serves `io.kdos.Power1` (the firewall, the accent, the splash and file sharing)
- `kdos-sysupdated` serves `io.kdos.Slots1` and `org.freedesktop.sysupdate1`

Each asks polkit about the caller for each method that changes something. The piece calls the
method, and the polkit agent prompts when an administrator must approve. A module that shows a
control as available or not asks polkit first without a prompt, as the firewall module does.

**pkexec on one program.** pkexec is polkit's command for running one program as root after
permission is given. Where a whole operation runs as root (installing a port, removing one,
building one, installing the system), the piece runs `pkexec` on one helper. A polkit policy names
that helper's path in `org.freedesktop.policykit.exec.path`:

- `kdos-ports-helper install` under `io.kdos.ports.install`
- `kdos-ports-helper remove` under `io.kdos.ports.remove`
- `kdos-ports-builder` under `io.kdos.ports.build`
- `kinstall` under `io.kdos.installer.run`
- `kdos-migrate-helper open` under `io.kdos.migrate.open`

pkexec takes the first action whose path matches the program it is asked to run. Where the action
names a first argument in `org.freedesktop.policykit.exec.argv1`, that argument has to match too.
Two things follow:

- The policy and the program's installed path must agree.
- When one program's verbs sit under two actions, each action names its verb. An action naming the
  path alone would match any verb.

Two operations that must not share a grant, whatever is asked, are two separate programs. The
builder is a separate binary so that a password kept from a prebuilt install never covers a build.

The daemons, their interfaces and their grants are in [The daemons](../04-programs/daemons.md) and
[the security model](../03-architecture/security-model.md).

### Shortcuts

A global shortcut is a key combination that works whichever window has the focus. Declare it where
kglobalaccel (KDE's shortcut service) or KWin reads it, in one of these places:

- a desktop entry's `X-KDE-Shortcuts`
- a `kglobalaccel` service file
- a KWin script's `registerShortcut()`
- a QML effect's `ShortcutHandler` with literal `name:` and `sequence:` strings

`testing/chordcheck.py` looks for clashes. It builds the session's whole set of bindings from
KDE's defaults, the input method's hotkeys, the shipped `kglobalshortcutsrc` files and every KDOS
script and effect. It fails a chord two owners want, because the one that asks first gets it and
the other is told nothing.

### Data packs in the library

A data pack holds content rather than a program: offline encyclopedias, maps, models,
documentation sets, courses. It makes its items appear in the offline library through a desktop
entry it installs. The entry carries four keys:

- `Categories=X-KDOS-Library;`
- `X-KDOS-Library-Kind=` one of `Books`, `Maps`, `Models`, `Docsets` or `Courses`
- `X-KDOS-Library-Path=` the item's absolute path
- `X-KDOS-Pack=` the pack's id

`kio-library` reads these keys. The entry's `Name=` and `Icon=` win over what its own scan of the
known directories finds. The same entry is the item's row in the menu's Library category.

## Testing a piece

Tests tell you whether a piece builds, loads and reads correctly before you look at it on a
desktop. KDOS's Qt code is tested where Qt, KDE Frameworks and Plasma's development files are
installed. That place is the development image (`testing/devdeps-image.sh`), a container image,
and not a bare host.

The image is the KDOS SDK with the tree's own builds of those libraries installed over it, from
`build/binhost`. A piece is therefore tested against the releases and patches it ships with. These
commands run the tests:

```sh
testing/devdeps-image.sh plasmatest                  # every piece, in the development image
testing/devdeps-image.sh plasmatest kcm-kdos-look    # one piece and what generates it
testing/devdeps-image.sh plasmatest --selftest       # the harness on its own fixtures
```

Inside the image, `make plasmatest` (with `PLASMATEST_ARGS`) runs the same script. On a bare host
`testing/plasmatest.sh` refuses to run and names what is missing. It does not skip, because a
skipped run would read as a pass.

The script runs four stages, and each can fail on its own:

1. **Build and QtTest.** Each piece is built by its own `build.sh` with `BUILD_TESTING=ON`, and its
   tests run under `ctest --output-on-failure`. They run headless, without a screen
   (`QT_QPA_PLATFORM=offscreen`), with a fresh home. Each test has a session bus of its own, so
   tests that serve fakes of the same D-Bus name do not take it from each other.
2. **Plugins.** Every plugin a piece installs is loaded with `QPluginLoader`. A missing symbol, a
   library the image lacks or metadata with no name is a plugin Plasma drops without a word, so
   this stage catches what Plasma would hide.
3. **Packages.** Every Plasma package (a look-and-feel, a desk, a Plasma style, a plasmoid, a KWin
   script or effect) is installed with `kpackagetool6` into a scratch root under its package
   structure. The login screen's theme is checked for what the greeter loads.
4. **qmllint.** Every QML file is linted against the installed QML modules and the ones just built.
   What a file reads from a context property (a KCM's `kcm`) or a type registered at run time is
   reported and does not fail. Anything else qmllint finds does.

### The accessibility gate

The accessibility gate reads each surface's AT-SPI tree as a screen reader does. It compares a
text dump of the tree with that surface's golden, the saved expected dump, under
`testing/atspi/goldens`. There are two ways to run it:

- `testing/atspi/headless.sh` dumps a piece built in the development image in about a minute, on
  weston's headless backend rather than KWin.
- `make atspi` (`testing/atspi/golden.sh`) boots the shipped image and dumps every surface named in
  `testing/atspi/surfaces` inside the Plasma session.

Only `make atspi ATSPI_ARGS=--update` writes a golden, because a golden describes the shipped
image. Either way of running the gate fails a visible control without a name.

`make check` runs the gate's own fixtures and loads every surface file (`atspi-selftest`), and
runs every preflight check above. It does not run the Qt suite, which needs the development image.

The C pieces (`kdos-runner`, `kdos-notice`) and the C helpers are tested by `testing/selftest.sh`,
on the host. [Testing](testing.md) describes every harness.

## Trying a change on the desktop

Once the tests pass, you will want to see the change. Build the one port in its phase:

```sh
make build BUILD_ARGS="--phases 50_desktop --rebuild kcm-kdos-look"
```

That runs the `50_desktop` phase and rebuilds `kcm-kdos-look` in it.

An ISO is the image file a machine boots the system from. Packaging one takes much longer than
building one port, so `testing/quick.sh` lets you see the piece on a running desktop without
packaging an ISO. It does this:

1. builds the port into `build/fs`
2. tars exactly the files the package owns
3. boots the last ISO built and untars them over its live session
4. restarts what reads them

```sh
testing/quick.sh plasmoid-kdos-privacy -- --sleep 3 --shot build/shots/x.png
KDOS_QUICK_KEEP=1 testing/quick.sh kcm-kdos-look -- ...   # a module is started fresh; restart nothing
```

The first command tries the privacy widget, waits 3 seconds and saves a screenshot to
`build/shots/x.png`.

What is restarted depends on the piece:

- KWin is restarted for KWin and its plugins.
- plasmashell is restarted for a widget or a Plasma package.
- An effect, a KWin script or a kded module is reloaded in place.
- A KCM, Discover or the installer runs the new code the next time it is opened.

`KDOS_QUICK_RESTART` names exactly what to restart instead.

Some things cannot be tried this way:

- anything that owns a D-Bus name on the session bus, because a restarted owner races the old one
  for the name
- the login screen's theme
- a new port
- anything under `fs/`

What this shows is not evidence about the shipped image. The shipped image is the ISO `make build`
writes. See [Testing](testing.md#the-qemu-rig).

## Pieces tied to a Plasma release

This section names the pieces that need attention when Plasma moves to a new release. Most pieces
use stable API, meaning programming interfaces that stay the same between releases: KCMUtils,
Kirigami, KRunner's D-Bus interface, kded and KWin's scripting API keep working from one Plasma
release to the next. Four do not, and each is rebuilt and its tests run on every Plasma bump:

| Piece | Tied to |
|---|---|
| `kdos-discover` | `libdiscover` and Discover's notifier plugin API, both internal to Discover |
| `ksystemstats-kdos` | `libksysguard`'s sensor plugin and face API, which are not stable |
| The `kwin` patches, the CRT effect among them | KWin's internal C++ API and its plugin version |
| `kdos-welcome` | `plasma-welcome`'s extra pages, through the patch carried on it |

The bump procedure is in [Writing ports](writing-ports.md#kde-frameworks-plasma-and-gear).

## The checklist

Go through this list before you call a piece done. Each line sums up a section above.

- [ ] The piece is a port at `src/desktop/<name>/`, named in the `src-desktop` section of
      `50_desktop`'s list, with a `kfs.md` beside its recipe.
- [ ] Every name it introduces carries KDOS's prefix: `Kdos`, `io.kdos.*`, `kcm_kdos_*`,
      `org.kdos.*`, `kdos_*`, `kdos-<piece>`.
- [ ] It links Qt 6 and KF6 and nothing else from the toolkit list, and nothing it installs is
      set-id, under `sbin` or started by `rcS`.
- [ ] Every colour is a `Kirigami.Theme` or `KColorScheme` role.
- [ ] Every string goes through KI18n with a context.
- [ ] Every control has an accessible name.
- [ ] Every program it starts is a `QProcess` with an argument list, and everything that needs root
      goes through a daemon's bus interface or `pkexec` on one helper a polkit policy names.
- [ ] Its logic sits in a library its QtTest suite links, and
      `testing/devdeps-image.sh plasmatest <port>` passes.
- [ ] A settings module's `X-DocPath` names a heading that exists in the book.
- [ ] Its behaviour is written in its Part IV chapter, and `python3 testing/booknav.py`,
      `bash testing/docscheck.sh` and `python3 testing/anchorcheck.py` pass.

## See also

- [The design language](../03-architecture/design-language.md) — the accents, the colour roles,
  fonts and motion every piece follows
- [KWin](../04-programs/kwin.md) — KWin's configuration, patches, effects and scripts
- [The Plasma shell](../04-programs/plasma-shell.md) — the runner, the widgets and the Welcome pages
- [System Settings](../04-programs/kdos-settings.md) — the KDOS modules and the System Monitor
  sensors
- [Discover](../04-programs/discover.md) — the backend, the notifier and the update daemon
- [The daemons](../04-programs/daemons.md) — the root daemons a piece reaches and their grants
- [Writing ports](writing-ports.md) — the recipe format and the KDE build shape
- [The C libraries](c-libraries.md) — what a C piece or helper compiles in
- [Testing](testing.md) — preflight, the Qt suite, the AT-SPI gate and the rig
- [Principles](../01-philosophy/principles.md) — why the desktop is Plasma and the rest links no
  toolkit

<!-- book-nav -->
---

*Part V — Building and developing, chapter 36.* Previous: [35. The C libraries](c-libraries.md) · [Contents](../README.md) · Next: [37. Testing](testing.md)
