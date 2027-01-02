# Writing desktop software

This chapter is for developers who add or change a part of KDOS's desktop. KDOS's desktop is KDE
Plasma, and the code KDOS writes for it is ordinary Plasma code: C++ against Qt 6 and KDE
Frameworks 6, QML with Kirigami, and JavaScript where KWin takes it. The chapter calls each
separate part a *piece*.

A piece is a [port](../06-reference/glossary.md#port), so read [Writing ports](writing-ports.md)
first. [The design language](../03-architecture/design-language.md) says how a piece looks. What
each existing piece does is in its own chapter:
[System Settings](../04-programs/kdos-settings.md),
[The Plasma shell](../04-programs/plasma-shell.md), [Discover](../04-programs/discover.md) or
[KWin](../04-programs/kwin.md).

## What KDOS writes for Plasma

Find the piece closest to yours and read its source. Each one is a port under
`src/desktop/<name>/`.

| Port | Kind | What it is |
|---|---|---|
| `kcm-kdos-system` | System Settings module | System Versions: the A/B slots, their trial, where updates come from |
| `kcm-kdos-boxes` | System Settings module | The boxes' permissions, grants, colour and lifecycle, over `kdos-box` |
| `kcm-kdos-firewall` | System Settings modules | The firewall, encrypted DNS, and the prompt that offers to let a blocked program in |
| `kcm-kdos-look` | System Settings module | One accent everywhere, and Phosphor mode |
| `kcm-kdos-health` | System Settings module | The Health page, and the KDOS rows of About this System |
| `ksystemstats-kdos` | ksystemstats plugin, sensor face and page | System Monitor's KDOS sensors and the KDOS Meters |
| `plasmoid-kdos-privacy` | Plasma widget | Microphone, camera and screen lamps in the tray |
| `plasmoid-kdos-checklist` | Plasma widget and QML module | The first-run checklist |
| `kdos-runner` | KRunner D-Bus runner, in C | KDOS's results in KRunner |
| `kdos-notice` | Session program, in C | The system's notices, and the confirmation of a booted slot |
| `kded-kdos` | kded6 module | Follows the accent, offers the sets on a stick, starts Samba for a login that can share folders, restarts a plasmashell that has stopped |
| `kdos-discover` | Discover backend and notifier plugin | Packs, boxes and ports in Discover, and the A/B update notifier |
| `kio-library` | KIO worker | `library:/`, the offline library as a folder |
| `kdos-transcribe` | KIO file-item action plugin | Transcribe in Dolphin's menu |
| `kdos-migrate` | Two Kirigami applications, and a root helper in C | Move from Windows, and the answer to a double-clicked Windows program |
| `kdos-webapps` | Kirigami application | Web Apps, over `kdos webapp` |
| `kdos-about` | Kirigami application | About KDOS: the release, every package's licence, and the credits |
| `kdos-kwin-motion` | KWin effects (JavaScript) | Windows unfold and fold, the splash powers on, logout powers down |
| `kwin-effect-kdos-keys` | KWin effect (QML) | The key card on `Meta+F1` and `Meta+/` |
| `kwin-script-kdos-runraise` | KWin script | One key per terminal program raises its window or opens one |
| `kwin-script-kdos-window-memory` | KWin script | A program's window opens where its last one closed |
| `kdos-plasma-look` | Plasma packages, generated | The global themes, the `kdos` Plasma style, the three desks, KSplash, and the defaults under `/usr/share/kdos/xdg` |
| `kdos-welcome` | Welcome Center pages | The KDOS tour |
| `kdos-installer-gui` | Kirigami application | The graphical installer, a front end over `kinstall` |

Phosphor mode's CRT effect is not in the table. It is compiled code, and KWin refuses a compiled
effect built for another release, so it is a patch to the `kwin` port. See
[KWin](../04-programs/kwin.md#phosphor-mode).

## Where the code lives

Give a new piece its own directory, `src/desktop/<name>/`, holding:

- `kpkgbuild`, with no `source =` line, because the code is already in the tree
- `build.sh`
- `kfs.md`, the port's note
- the sources

Name it in the `src-desktop` section of `script/phases/50_desktop/packages.txt`. That
[phase](../06-reference/glossary.md#phase) installs KWin, `plasma-workspace`, Discover and the rest
of what a piece builds against, and it is the only one that reads `src/desktop`. No port of
`41_system` to `44_apps` may depend on a piece, because those phases are built first.
[A port of KDOS's own](writing-ports.md#a-port-of-kdoss-own) has the details.

Code that is not part of the session goes elsewhere, even when a piece uses it: system programs in
`src/system`, root daemons in `src/daemons`, generated artwork in `src/art`.

### The build.sh

A Qt piece is configured from `$PORT_SRC`, its own directory, and built in the empty `$SRC`:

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

`KDE_INSTALL_USE_QT_SYS_PATHS=ON` puts plugins and QML modules where Plasma looks for them.
`BUILD_TESTING=OFF` keeps the tests out of the package; the test runner turns it on. The other flags
are in [Writing ports](writing-ports.md#kde-frameworks-plasma-and-gear).

A piece with a helper in C compiles it after the CMake build, with `gcc` against `src/libs`, as
`kdos-discover` does. See [The C libraries](c-libraries.md#how-the-libraries-are-built).

### The CMakeLists.txt

Every Qt piece starts the same way:

1. Find ECM, KDE's additions to CMake, and include `KDEInstallDirs`, `KDECMakeSettings` and
   `KDECompilerSettings`.
2. Find the Qt 6 and KF6 components it uses, at stated minimum versions.
3. Define its translation domain.
4. End with `feature_summary(... FATAL_ON_MISSING_REQUIRED_PACKAGES)`, so a missing component stops
   the configure instead of dropping a feature.

Put the logic in a static library, and link that library into both the plugin and the tests. A test
cannot load a plugin into System Settings or plasmashell, so logic that lives only in the plugin
cannot be tested. From `kcm-kdos-look`:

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

Tests use `ecm_add_test` with `Qt6::Test`. A test that drives a command runs a fake from `tests/`,
named by a compile definition, and not the real program.

## Names

Every name a piece registers carries KDOS's prefix, so it cannot collide with KDE's or an
application's:

| Name | Form | Examples |
|---|---|---|
| C++ namespace | `Kdos` | `Kdos::KdosCommand` |
| D-Bus service and interface | `io.kdos.*` | `io.kdos.Runner`, `io.kdos.Power1` |
| polkit action | `io.kdos.*` | `io.kdos.firewall.set`, `io.kdos.ports.install` |
| System Settings module | `kcm_kdos_*` | `kcm_kdos_look` |
| Plasma package and plugin id | `org.kdos.*` | `org.kdos.privacy`, `org.kdos.desk.tiling` |
| KWin effect and script id | `kdos_*` | `kdos_unfold`, `kdos_runraise` |
| Translation domain | `kdos-<piece>` | `kdos-kcm-look`; `kcm-kdos-system` and `kcm-kdos-boxes` use their module ids |
| Exported C symbol | its library's prefix | see [The C libraries](c-libraries.md#the-set) |

`testing/preflight.sh` refuses a widget, global theme, desk layout or wallpaper whose id is outside
`org.kdos.*`, and any metadata without what Plasma needs to load it: a name, an id, a widget's API
version.

## The toolkit rule

- Only code in `src/desktop` may link Qt 6, KDE Frameworks 6 and Plasma's libraries.
- No KDOS code links any other toolkit: no GTK, libadwaita or WebKitGTK, no Qt 5 or KF5, no
  wxWidgets, FLTK or Tk, and no Xlib named directly. (The KF6 libraries reach Xlib themselves; that
  is allowed.)
- `src/system`, `src/daemons`, `src/art` and `src/devtools` link no toolkit at all.
- Inside `src/desktop`, a program that is set-id, installed under `sbin` or started by
  [`rcS`](../06-reference/glossary.md#rcs) links no toolkit either.

The rule keeps code that runs as root or before the login small. `testing/preflight.sh` enforces it
on the built tree and names each file that breaks it. The reasons are in
[Principles](../01-philosophy/principles.md#the-desktop-is-kde-plasma).

## Kinds of piece

### A System Settings module

KDE calls a settings page a KCM. It has four parts:

- **The plugin**, built by `kcmutils_add_qml_kcm()`, which compiles the page `ui/main.qml` into it.
- **The JSON file** beside the sources: the name, icon and description, the category
  (`X-KDE-System-Settings-Parent-Category`), the search words (`X-KDE-Keywords`) and the help link
  (`X-DocPath`).
- **The page**, a `KCM.SimpleKCM` holding a `Kirigami.FormLayout`, or a `KCM.ScrollViewKCM` for one
  long list.
- **The controller**, the C++ class the page talks to. The logic lives here, and the tests drive it.

`X-DocPath` is what the Help button opens: `kdos/04-programs/kdos-settings.html#<anchor>`.
`testing/anchorcheck.py` fails when the anchor names no heading of that page.

### A Plasma widget

Build a widget with `plasma_add_applet(org.kdos.<name> QML_SOURCES ... CPP_SOURCES ...)`. Its
`metadata.json` must carry `X-Plasma-API-Minimum-Version` 6.0, or plasmashell does not load it. A
widget for the system tray also names its `X-Plasma-NotificationAreaCategory`.

A widget with a C++ applet class:

- registers the class with `QML_ELEMENT` and `QML_UNCREATABLE`
- passes `QML_ARGS DEPENDENCIES org.kde.plasma.plasmoid` to `plasma_add_applet`
- reads its members as `Plasmoid as <Alias>.<Class>`, after
  `import plasma.applet.org.kdos.<name> as <Alias>`

qmllint fails three things that run perfectly well, so write them this way:

- Read a class member through the alias, never through the plain `Plasmoid`.
- Read settings through a `var`: `readonly property var settings: Plasmoid.configuration`. The same
  holds for a wallpaper's `configuration` and a sensor face's `controller.faceConfiguration`.
- Hand a `QModelIndex` back to its model (`model.data(model.index(row, 0), role)`), and never read a
  member such as `row` from it.

A QML module that several pieces import is installed as a module of its own, as the checklist's
`org.kdos.checklist` is.

### A KRunner runner

`kdos-runner` is a C program that answers KRunner over D-Bus. Two files connect it: a
`krunner/dbusplugins/*.desktop` file with `X-Plasma-API=DBus2`, naming the service and object path,
and a D-Bus service file that starts it on the first query. It links no Qt, so a Plasma release does
not rebuild it, and a crash costs only its own rows.

`Run` must execute only the argument vector that `Match` built for that row. An id that `Match` did
not hand out does nothing.

### KWin effects and scripts

Three kinds of package go under `share/kwin`, installed with `kpackage_install_package`:

- a JavaScript effect (`KWin/Effect` with `X-Plasma-API` `javascript`)
- a QML effect (`declarativescript`)
- a KWin script (`KWin/Script`)

They use KWin's scripting API and keep working across releases. Import KWin's types as
`import org.kde.kwin as KWinComponents`, and name each one qualified
(`KWinComponents.ShortcutHandler`).

### A kded module

A kded module is a helper with no window that runs for the whole session. `kded-kdos` watches
configuration with `KConfigWatcher` and devices with Solid, raises notifications through the events
in its `.notifyrc`, and serves `io.kdos.Kded1` at `/modules/kdos`.

### The Discover backend

`kdos-discover` shows packs, boxes and ports as Discover resources, and its notifier puts the A/B
update into Plasma's update notification. Both use interfaces internal to Discover, so they are
rebuilt and tested at every Plasma release.

### Plasma packages and Welcome pages

`kdos-plasma-look` writes its packages at build time: `genlook.py` and `kdos-theme` expand the
palette into the global themes, colour schemes, Plasma style, desks and KSplash. Change the
generator or the palette, never a generated file.

`kdos-welcome` installs Welcome Center's extra pages. A page whose file name starts `00-` to `09-`
is shown straight after the welcome page; every other one comes before the last page.

### Session programs in C

A piece with no window can be a C program on the session bus, as `kdos-runner` and `kdos-notice`
are. It links `basu` for D-Bus and the `libk*` libraries it needs, uses no shell and no `system()`,
and is tested by `testing/selftest.sh`.

## Conventions

### Colour

Take every colour from the theme: a `Kirigami.Theme` role in QML, `KColorScheme` in C++. A role
follows the accent, the light and dark switch and Phosphor mode. A literal follows none of them, and
is unreadable on at least one scheme.

Three roles are easy to confuse:

| For | QML | C++ |
|---|---|---|
| The selection, which is not the accent | `highlightColor` | the Selection set |
| A mark in the accent: a rule, an outline, a sparkline | `focusColor` | `KColorScheme::FocusColor` |
| Text in the accent: a heading, a readout | `activeTextColor` | `KColorScheme::ActiveText` |

Do not use `focusColor` for text: it is held to a contrast of 3:1, and text needs 4.5:1. Do not use
`linkColor` for accent text either, because on some accents a link is blue. See
[the role mapping](../03-architecture/design-language.md#the-role-mapping).

`testing/preflight.sh` reads every `.qml`, `.js`, `.cpp` and `.h` under `src/desktop`, and the QML
and JavaScript under `src/art`. It fails a quoted `#rgb`, `#rrggbb` or `#aarrggbb`, a `Qt.rgba`,
`Qt.hsla`, `Qt.hsva` or `QColor` built from numbers, a `QColor` built from a string, a
`Qt::GlobalColor` other than `transparent`, and a named colour given to a colour property. Tests are
not read. A colour no scheme can supply needs an entry in the check's allow list, with its file,
its exact text and the reason.

### Strings

Every string a person reads goes through KI18n: `i18n()`, `i18nc()` or `i18ndc()` in QML,
`KLocalizedString` in C++. Give it a context such as `@title:group`, `@label` or `@action:button`.
The image [ships English only](../06-reference/known-gaps.md#every-program-speaks-english), and the
strings stay translatable all the same.

### Layout and messages

Follow the KDE Human Interface Guidelines:

- A settings page is a `Kirigami.FormLayout`, with `Kirigami.FormData.label` for labels and a
  `Kirigami.Separator` with `Kirigami.FormData.isSection` between groups.
- An error, a warning or a step the person must take is a `Kirigami.InlineMessage` at the top of the
  page.
- Sizes and spacing come from `Kirigami.Units`, never from pixel counts.

### Accessibility

Every control needs an accessible name. A stock control with text has one. On anything else, such as
a swatch, a lamp, an icon button or a custom delegate, set `Accessible.role` and `Accessible.name`.
[The accessibility gate](#the-accessibility-gate) fails a visible control without a name.

### Starting a program

Use `QProcess` with a program and an argument list: `setProgram()`, `setArguments()`, `start()`.
Never use `sh -c` or one command string: a box, file or package name that reaches a shell could run
a command of its own.

- Find the program with `QStandardPaths::findExecutable()`. For `kdos`, fall back to
  `/usr/local/bin/kdos`, which may not be on the session's `PATH`.
- Give the command a timeout that kills it, and read its standard error so that you can show why it
  failed.
- Let a command that must finish, such as an accent switch, run on when its page closes.

### Reaching the root daemons

A piece never runs as root. It has two ways to reach what needs root.

**A daemon on the system bus.** `kdos-powerd` serves `io.kdos.Power1` (the firewall, the accent, the
splash and file sharing), and `kdos-sysupdated` serves `io.kdos.Slots1` and
`org.freedesktop.sysupdate1`. Call the method; the daemon asks polkit about the caller, and the
polkit agent prompts. To show a control as available or not, ask polkit first without a prompt, as
the firewall module does.

**pkexec on one helper**, for an operation that runs as root from start to end. A polkit policy
names the helper's path in `org.freedesktop.policykit.exec.path`:

| Command | Action |
|---|---|
| `kdos-ports-helper install` | `io.kdos.ports.install` |
| `kdos-ports-helper remove` | `io.kdos.ports.remove` |
| `kdos-ports-builder` | `io.kdos.ports.build` |
| `kinstall` | `io.kdos.installer.run` |
| `kdos-migrate-helper open` | `io.kdos.migrate.open` |

pkexec takes the first action whose path matches, and whose
`org.freedesktop.policykit.exec.argv1` matches the first argument when the action has one. So when
one program's verbs sit under two actions, each action must name its verb: an action with the path
alone matches every verb. Two operations that must never share a grant need two programs. That is
why the builder is separate: a password kept from an install never covers a build.

See [The daemons](../04-programs/daemons.md) and
[the security model](../03-architecture/security-model.md#polkit-and-the-authentication-agent).

### Shortcuts

Declare a global shortcut in a desktop entry's `X-KDE-Shortcuts`, a `kglobalaccel` service file, a
KWin script's `registerShortcut()`, or a QML effect's `ShortcutHandler` with literal `name:` and
`sequence:` strings. `testing/chordcheck.py` fails a chord that two owners want. In a running
session the first one to ask would get it, and the other would be told nothing.

### Data packs in the library

A data pack (offline encyclopedias, maps, models, documentation, courses) puts an item in the
offline library and in the menu's Library category by installing a desktop entry with these keys:

```
Categories=X-KDOS-Library;
X-KDOS-Library-Kind=Books
X-KDOS-Library-Path=<the item's absolute path>
X-KDOS-Pack=<the pack's id>
```

The kind is `Books`, `Maps`, `Models`, `Docsets` or `Courses`. The entry's `Name=` and `Icon=` win
over what `kio-library` finds by itself.

## Testing a piece

Qt code is tested in the development image, a container holding the SDK and the tree's own packages:

```sh
testing/devdeps-image.sh plasmatest                  # every piece
testing/devdeps-image.sh plasmatest kcm-kdos-look    # one piece and what generates it
testing/devdeps-image.sh plasmatest --selftest       # the harness on its own fixtures
```

Inside the image, `make plasmatest` with `PLASMATEST_ARGS` runs the same script. On a bare host it
refuses to run and names what is missing. It has four stages:

1. **Build and QtTest.** Each piece is built with `BUILD_TESTING=ON`, and its tests run without a
   screen, each with a session bus of its own.
2. **Plugins.** Each installed plugin is loaded. This catches a missing symbol, a missing library or
   metadata with no name, which Plasma would drop without a word.
3. **Packages.** Each Plasma package is installed with `kpackagetool6` into a scratch root.
4. **qmllint.** Each QML file is linted. What a file reads from a context property, or a type
   registered at run time, is reported and does not fail. Anything else does.

The C pieces and helpers are tested on the host by `testing/selftest.sh`. `make check` runs the
preflight checks named on this page, but not the Qt suite. [Testing](testing.md) describes every
harness.

### The accessibility gate

The gate reads each surface as a screen reader does and compares it with a saved dump, its golden,
under `testing/atspi/goldens`.

- `testing/atspi/headless.sh` dumps one piece built in the development image.
- `make atspi` boots the shipped image and dumps every surface named in `testing/atspi/surfaces`.
- `make atspi ATSPI_ARGS=--update` writes the goldens. Nothing else does, because a golden describes
  the shipped image.

## Trying a change on the desktop

Build the one port in its phase:

```sh
make build BUILD_ARGS="--phases 50_desktop --rebuild kcm-kdos-look"
```

To see it without packaging an ISO, use `testing/quick.sh`. It builds the port, boots the last ISO,
unpacks the port's files over the live session and restarts what reads them:

```sh
testing/quick.sh plasmoid-kdos-privacy -- --sleep 3 --shot build/shots/x.png
KDOS_QUICK_KEEP=1 testing/quick.sh kcm-kdos-look -- ...
```

KWin is restarted for its plugins, and plasmashell for a widget or Plasma package. An effect, a
script or a kded module is reloaded in place, and a settings module, Discover or the installer is
simply opened again. `KDOS_QUICK_RESTART` names what to restart instead.

It cannot carry a program that owns a name on the session bus, the login screen's theme, a new port
or anything under `fs/`. What it shows is not evidence about the shipped image, which is the ISO
`make build` writes. See [Testing](testing.md#the-qemu-rig).

## Pieces tied to a Plasma release

Most pieces use interfaces that stay the same between Plasma releases. Rebuild and test these at
every release:

| Piece | Tied to |
|---|---|
| `kdos-discover` | `libdiscover` and the notifier plugin API, both internal to Discover |
| `ksystemstats-kdos` | `libksysguard`'s sensor plugin and face API |
| The `kwin` patches, the CRT effect among them | KWin's internal C++ API and plugin version |
| `kdos-welcome` | The patch on `plasma-welcome` that places the extra pages |

The steps are in [Writing ports](writing-ports.md#kde-frameworks-plasma-and-gear).

## The checklist

- [ ] The piece is a port at `src/desktop/<name>/`, named in the `src-desktop` section of
      `50_desktop`'s list, with a `kfs.md`.
- [ ] Every name it registers carries KDOS's prefix.
- [ ] It links Qt 6 and KF6 and no other toolkit. Nothing it installs that links them is set-id,
      under `sbin` or started by `rcS`.
- [ ] Every colour is a theme role, every string goes through KI18n with a context, and every
      control has an accessible name.
- [ ] It starts programs with an argument list, and reaches root only through a daemon or one helper
      that a polkit policy names.
- [ ] `testing/devdeps-image.sh plasmatest <port>` passes.
- [ ] Its behaviour is written in the book, its `X-DocPath` names a real heading, and
      `bash testing/docscheck.sh`, `python3 testing/anchorcheck.py` and `python3 testing/booknav.py`
      pass.

## See also

- [The design language](../03-architecture/design-language.md) — accents, colour roles, fonts and
  motion
- [Writing ports](writing-ports.md) — the recipe format and the KDE build shape
- [The C libraries](c-libraries.md) — what a C piece or helper compiles in
- [The daemons](../04-programs/daemons.md) — the root daemons a piece reaches
- [Testing](testing.md) — preflight, the Qt suite, the accessibility gate and the rig

<!-- book-nav -->
---

*Part V — Building and developing, chapter 36.* Previous: [35. The C libraries](c-libraries.md) · [Contents](../README.md) · Next: [37. Testing](testing.md)
