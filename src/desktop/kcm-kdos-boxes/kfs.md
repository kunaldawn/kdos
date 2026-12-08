## About

Boxes is the System Settings page for KDOS's [boxes](../../../docs/kdos/06-reference/glossary.md#box),
the containers boxed applications run in. You open it to see what a box is allowed to do and to
change that. It is under Security & Privacy → Application Permissions. It lists every box
`kdos-box list` reports, under its application's name and icon, and for one box shows:

- its lifecycle: start, stop, restart, recreate, remove, and export as a `.ktar` archive;
- its colour: the title-bar colour KWin gives its windows, one swatch per installed KDOS colour
  scheme;
- its permissions: network, home folder and what it writes, devices, graphics card and sound,
  memory, processor and process limits, when it stops while idle, whether its windows show, when
  it may use the X11 display, and which desktop-wide Wayland and bus grants it holds.

While a box runs, the page says which boundary held for it: confined, tagged or not confined. It
also says why, in the words kdos-appbox recorded at its last launch.

A distrobox is a container made with the distrobox tool. A running one with no profile and no
record reads as not confined. The one `kdos-fetch-app` makes and `distrobox enter` starts is such
a box. The reason is that a distrobox shares the home and the session's runtime directory,
display and bus. The page knows a distrobox by the container's `manager` label in
`kdos-box list --json`. kdos-box's own boxes carry that label too, since `distrobox create` makes
them, but each has a profile, so one with no record stays unknown.

The page writes no file of its own about a box and never calls podman, the container engine.
It leaves every change to KDOS's own commands:

- It reads the [profile](../../../docs/kdos/06-reference/glossary.md#box-profile), the file that
  holds a box's settings, from `~/.config/kdos/boxes/<box>.conf`.
- Beside each control it shows what `kdos-box profile <box>` says enforces that key, and every
  `!` line about a value it cannot deliver.
- It applies a change with `kdos-box profile <box> key=value` for the keys that changed.
- Lifecycle buttons run `kdos-box` and `kdos-appbox` the same way, as the user and without root.

Opening it as `systemsettings kcm_kdos_boxes --args <box>` opens that box, which is how
Discover's "Runs in a box" badge links to it.

## Flags

- `-D BUILD_TESTING=OFF` — Leave the QtTest suites, the port's automated tests, out of the
  package. They build the real `kdos-box` from `src/system/kdos-appbox` with that port's own
  `build.sh` and run it over a fake container engine, which `testing/plasmatest.sh` does in the
  development container.

## Notes

A namespace (the private view of the network or the files that the kernel gives a container), a
volume or a podman limit cannot change on a live container. So a change to network, home folder,
what it writes, devices, graphics card, the init process or a limit, on a box that has a
container, is written and takes effect only when the box is created again. Until then the page
shows a Recreate banner. It learns what is waiting from two places:

- It remembers the changes made on it in `$XDG_STATE_HOME/kcm_kdos_boxesstaterc`.
- It reads those made with `kdos-box profile` from the report's `!` line naming the keys that
  differ.

For a labelled container (`created = matches` or `differs` in the report) the report is
authoritative, and a remembered key it does not name is forgotten, whichever write set it back;
an `unrecorded` container keeps the page's memory.

Recreate stops, removes and creates the box with kdos-box. Only a
[pack](../../../docs/kdos/06-reference/glossary.md#pack) box writes outside its container. Any
other box keeps its writes inside it, so recreating or removing one deletes them, and the
confirmation says so.

The list is read from `kdos-box list --json` alone. The table `kdos-box list` prints is for a
person, and its widths and its two-word STATE make it no format to parse.

The swatches are read from `/usr/share/color-schemes/KDOS<Accent>.colors` and `KDOSBox.colors`
through KColorScheme, the KDE library that reads colour schemes. The page takes the Header set's
background, text and focus decoration, or the `[WM]` background, foreground and blend of a scheme
with no Header set. Most KDOS title bars are near-black, so the text sample and the accent stripe
are what tell the swatches apart. An accent whose scheme is not installed cannot be chosen, and
Neutral, the default, can always be.

The confirmation dialogs are parented to the window's overlay. Declared in a `SimpleKCM`, a
Kirigami dialog finds no `applicationWindow()` in a KCM's QML context, stays in the scrolled
content and is centred there, out of view behind its own modal dim.

The QML and the C++ share the translation domain `kcm_kdos_boxes`, the name under which their
translated text is looked up. It is the same as the plugin id, because
`KQuickConfigModule::mainUi()` sets the QML engine's domain to the plugin id.

`X-DocPath`, the key that names the page's help, is `kdos/04-programs/kdos-settings.html#boxes`,
a path under `help:/`. System Settings' Help button puts `help:/` in front of it, and KIO's
`help:` worker finds the page through `/usr/share/doc/HTML/en/kdos`, the link
[kdos-doc](#port-kdos-doc) installs (see
[Help](../../../docs/kdos/04-programs/kdos-settings.md#help)). The test asserts the `kdos/` form.
