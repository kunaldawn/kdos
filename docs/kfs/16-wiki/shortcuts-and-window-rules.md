# Shortcuts and window rules

This page is for when you want to find, change or add a keyboard shortcut, or make one window
always behave a certain way. A [key chord](../../kdos/06-reference/glossary.md#key-chord) is a key
combination pressed together, such as `Meta+F1`. `Meta` is the key that carries the Windows logo
on most keyboards.

Two KDE mechanisms do all of this on KDOS:

- Every desktop-wide key chord is a KDE global shortcut: a chord that works whichever window has
  the focus. Global shortcuts are held by `kglobalaccel` inside
  [KWin](../../kdos/06-reference/glossary.md#kwin), the program that puts every window on the
  screen.
- Every per-window setting is a KWin window rule: a saved instruction that KWin applies to the
  windows it matches.

The page covers both as tasks:

- finding which [shortcuts]{.idx term="global shortcut"} exist
- the chords KDOS adds to KDE's
- changing and removing a chord
- the touchpad and the mouse
- [virtual desktops]{.idx term="virtual desktop"}, which are separate screens of windows that you
  switch between
- [window rules]{.idx term="window rule"} and the rule each box gets
- the KDOS KWin scripts
- what to check when a chord does nothing

The full table of shipped chords is in
[Keyboard shortcuts](../../kdos/02-user-guide/desktop.md#keyboard-shortcuts), and how KWin is set up
on KDOS is in [KWin](../../kdos/04-programs/kwin.md).

## Installation

Nothing here is enabled by hand. These are the ports (the packages KDOS builds) that provide each
part:

| Port | Provides |
|---|---|
| [kwin](#port-kwin) | The compositor, window rules, virtual desktops and the scripting and effect interfaces |
| [kglobalacceld](#port-kglobalacceld) | The global shortcut daemon KWin loads |
| [systemsettings](#port-systemsettings) with [plasma-desktop](#port-plasma-desktop) | The **Shortcuts**, **Window Rules**, **Virtual Desktops**, **KWin Scripts**, **Mouse** and **Touchpad** pages |
| [kwin-effect-kdos-keys](#port-kwin-effect-kdos-keys) | The key card on `Meta+F1` and `Meta+/`: every global shortcut the session holds, searchable |
| [kwin-script-kdos-runraise](#port-kwin-script-kdos-runraise) | One key per KDOS terminal program, which raises its window or opens one in Konsole |
| [kwin-script-kdos-window-memory](#port-kwin-script-kdos-window-memory) | A program's window opens where its last one closed |
| [krohnkite](#port-krohnkite) | The auto-tiling script, installed and off |
| [kdos-appbox](#port-kdos-appbox) | Writes one window rule per box |

The KDOS defaults are in `/usr/share/kdos/xdg/`. That is the last of the configuration
directories, the list of directories a program searches in order for its settings files; see
[Session and environment](session-and-environment.md#where-the-kdos-defaults-live).

## Configuration

### The KDOS shortcuts

This section explains where the KDOS chords come from and how they reach your account. You need it
when a chord is missing or when you want to change the defaults for a whole machine.

KDE's defaults keep the window-management chords. KDOS rebinds two and adds the chords KDE leaves
free, from `fs/usr/share/kdos/xdg/kglobalshortcutsrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/kglobalshortcutsrc lines=30-81 pin=39167e823377 -->

`kglobalaccel` reads `~/.config/kglobalshortcutsrc` alone, never a file in a configuration
directory. So the script `plasma-workspace/env/kdos-shortcuts.sh` copies each entry above into a
person's file before KWin starts. It copies each entry once, under two conditions:

- the person's file has no value for that entry, and
- the script has not copied that entry before.

The copies are recorded in `$XDG_STATE_HOME/kdos/kglobalshortcutsrc.seeded`; `$XDG_STATE_HOME` is
`~/.local/state` unless you have set it. Because of that record, a chord a person resets to KDE's
default stays reset. A `kglobalshortcutsrc` in `/etc/xdg` is a layer above KDOS's, read the same
way.

No KDOS chord collides with any of these:

- KDE's own defaults
- a chord an installed program declares in its `X-KDE-Shortcuts`, a line of its desktop entry
  (the `.desktop` file that describes a program to the desktop)
- the hotkeys of fcitx5, the input method framework
- a chord the auto-tiler would take once it is switched on

`testing/chordcheck.py` checks all four. `testing/preflight.sh` and `make check` both run it.

`Meta+Shift+T` and `Meta+Ctrl+Shift+N` are not in that file. They are the desktop entries
`org.kdos.tiling.desktop` and `org.kdos.nightlight.desktop` in `/usr/share/kglobalaccel/`, from
[kdos-tools](#port-kdos-tools). They run `kdos tiling toggle` and `kdos toggle night-light`.

One more file protects the chords at a first login. `kconf_update` is KDE's
configuration-migration tool. A new account runs every `kconf_update` step at its first login,
with KWin already up. One of KWin's steps, `kwin-6.1-remove-gridview-expose-shortcuts`, would then
delete the Present Windows keys (`Meta+F9`, `Meta+F10`, `Meta+F7`) the Window View effect has just
registered. `fs/usr/share/kdos/xdg/kconf_updaterc` records that step as done, and `kconf_update`
reads its record along the configuration directories, so the step does not run.

The same file records plasma-workspace's `migrate-calendar-plugins` as done. That step would
otherwise rewrite the panels file under the desk's first layout; see
[How a desk is laid out](../../kdos/04-programs/plasma-shell.md#how-a-desk-is-laid-out):

<!-- kfs:include fs/usr/share/kdos/xdg/kconf_updaterc lines=36-40 pin=1232d6a274df -->

### Virtual desktops

KDOS sets up four desktops in one row, named `main`, `www`, `hack` and `misc`, from
`fs/usr/share/kdos/xdg/kwinrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/kwinrc lines=21-31 pin=ead3226488be -->

`Ctrl+F1` to `Ctrl+F4` switch to them. To add, remove or rename desktops, use the Virtual Desktops
page.

### Window rules

A window rule lets you fix how particular windows behave, for example which desktop a program
always opens on. KWin keeps window rules in `~/.config/kwinrulesrc`.

A rule has two parts:

- It matches windows by class, title, role or type. The class is the name a program gives its
  windows.
- It sets or forces any window property: position, size, desktop, layer, decoration, colour
  scheme, focus.

KDOS ships no rule of its own. kdos-appbox writes one rule per
[box](../../kdos/06-reference/glossary.md#box), the container an application runs in. Each rule is
a group named `kdos-box-<box>`, and it matches the box's windows by class `^<box>(\.[^.]+)?$`. It
forces the title bar's colour scheme to the box's accent, or `KDOSBox` for a box with none.

kdos-appbox rewrites only its own groups and keeps every other rule where it was. A window that
draws its own title bar takes no decoration colour.

### The KDOS KWin scripts

A KWin script is a small add-on that KWin loads. KDOS ships two of its own.

The first is [kwin-script-kdos-runraise](#port-kwin-script-kdos-runraise). It gives each KDOS
terminal program one key, which raises the program's window or opens one in Konsole. These are its
run-or-raise keys:

| Key | Program |
|---|---|
| `Meta+Shift+M` | `mc`, files |
| `Meta+Shift+E` | `aerc`, mail |
| `Meta+Shift+B` | `lynx`, the web |
| `Meta+Shift+U` | `rmpc`, music |
| `Meta+Shift+C` | `ikhal`, the calendar |
| `Meta+Shift+G` | `iamb`, chat |
| `Meta+Shift+W` | `micro`, the editor |

Pressed again from one of the program's windows, the key moves to the next.

The second is the window memory script, which opens a program's window where its last one closed.
It keeps one place per program, by application id, in `$XDG_STATE_HOME/kdos/window-memory`.

Both are on by default. You can turn either off on the KWin Scripts page.

## Usage

### Finding the chords that exist

There are three ways to see which chords are bound:

- Press `Meta+F1` or `Meta+/` to open the key card. It is grouped into Windows, Desktops, Launch,
  KDOS, Accessibility and System, and it has a search field. It asks kglobalacceld each time it
  opens, so it shows the chords in force now.
- Open System Settings → **Shortcuts**. It lists every component's actions and lets you search by
  key.
- From a terminal, run `qdbus6 org.kde.kglobalaccel /kglobalaccel allMainComponents`. It asks the
  shortcut daemon for the components that have registered shortcuts.

### Changing a shipped binding

1. Open System Settings → **Shortcuts**.
2. Find the action, for example **KWin → Close Window**.
3. Click the key field and press the new chord, or **Add** a second one. If another action holds
   that chord, the page reports it and gives you the choice to take it.
4. Click **Apply**. The change applies at once and is saved in `~/.config/kglobalshortcutsrc`.

**Use Default** puts KDE's chord back. A KDOS chord reset that way is not copied in again at the
next login.

### Removing a binding

On the Shortcuts page, select the action and clear its key field (the cross beside it), then click
**Apply**.

### Binding a command

You can give any command a chord of its own.

1. Open System Settings → **Shortcuts** → **Add New** → **Command or Script**.
2. Give the command, for example `kdos theme amber`, and a chord.
3. Click **Apply**. The entry is a desktop file in `~/.local/share/applications/` with the chord
   recorded against it.

### Adding a window rule

1. Right-click a window's title bar → **More Actions** → **Configure Special Window Settings**.
   The rule starts filled in with that window's class and title.
2. Add a property, for example **Virtual Desktop**, set it to **Force** and the value, and click
   **Apply**.

System Settings → **Window Rules** lists every rule, a box's among them. It also imports and
exports rules as files.

### Turning on auto-tiling

Auto-tiling arranges windows side by side for you. It is off until you turn it on with this
command:

```bash
kdos tiling on      # or off, or toggle
```

You can also turn **Krohnkite** on on the KWin Scripts page. While it is on, windows tile by
themselves. Krohnkite would ask for eight chords that the session already holds. Those eight stay
unbound until you bind them.

### Setting the touchpad and the mouse

Open System Settings → **Touchpad** and **Mouse**. They set tap to click, natural scrolling, speed
and acceleration, per device. KWin applies them at once and keeps them in `~/.config/kcminputrc`.

## Tips

- A chord that a program grabs itself, such as a terminal's `Ctrl+Shift+C`, reaches the program
  only when no global shortcut holds it.
- `kdos tiling on --only www,hack` tiles only the virtual desktops named, by their names in the
  running session. Krohnkite leaves every other desktop floating.
- The key card is an effect. System Settings → **Desktop Effects** → **KDOS Key Card** turns it
  off, and its chords go with it.

## Troubleshooting

**A chord does nothing.**

1. Open the key card and search for the chord. A chord listed under another action is held by it.
2. Check that no application grabbed the keyboard. A virtual machine viewer or a game in full
   screen keeps chords from KWin while it has focus.
3. Run `qdbus6 org.kde.kglobalaccel /component/kwin shortcutNames`. It lists KWin's own actions.
   An action missing there belongs to a script or effect that is off.

**A KDOS chord is missing after an account was copied from another machine.** The copy brought a
`kglobalshortcutsrc.seeded` record that says the chord was already given. Delete
`~/.local/state/kdos/kglobalshortcutsrc.seeded` and log in again. Only entries your file has no
value for are copied.

**A boxed window's title bar is not tinted.** Either the window draws its own title bar, or its
box has no rule. To see the rules that exist, run `grep -A6 kdos-box- ~/.config/kwinrulesrc`,
which prints each box rule in your rules file. `kdos-appbox` writes the rule when it generates the
box's launchers.

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [Keyboard shortcuts](../../kdos/02-user-guide/desktop.md#keyboard-shortcuts): every shipped chord
- [KWin](../../kdos/04-programs/kwin.md): KWin as KDOS configures it, its scripts and effects
- [The window model](../../kdos/03-architecture/window-model.md): placement, tiling and snapping
- [Session and environment](session-and-environment.md), [Accessibility](accessibility.md),
  [Input methods](input-methods.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 439.* Previous: [438. Session and environment](session-and-environment.md) · [Contents](../README.md) · Next: [440. The panel and the launcher](panel-and-launcher.md)
