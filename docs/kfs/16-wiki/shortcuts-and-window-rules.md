# Shortcuts and window rules

This page finds, changes and adds keyboard [shortcuts]{.idx term="global shortcut"}, and sets how one
program's windows behave. Every shipped shortcut is in
[Keyboard shortcuts](../../kdos/02-user-guide/desktop.md#keyboard-shortcuts). `Meta` is the key with the
Windows logo.

## Installation

Everything is on the image.

| Port | Provides |
|---|---|
| [kwin](#port-kwin), [kglobalacceld](#port-kglobalacceld) | [Window rules]{.idx term="window rule"}, [virtual desktops]{.idx term="virtual desktop"} and the shortcuts |
| [kwin-effect-kdos-keys](#port-kwin-effect-kdos-keys) | The key card on `Meta+F1` |
| [kwin-script-kdos-runraise](#port-kwin-script-kdos-runraise) | One key for each terminal program |
| [kwin-script-kdos-window-memory](#port-kwin-script-kdos-window-memory) | A program's window opens where its last one closed |
| [krohnkite](#port-krohnkite) | Auto-tiling, off until you turn it on |

## Configuration

### The KDOS shortcuts

KDOS keeps most of KDE's shortcuts, changes a few and adds its own, in
`/usr/share/kdos/xdg/kglobalshortcutsrc`. At login each one is copied once into your
`~/.config/kglobalshortcutsrc`, where you have set nothing yourself. So a shortcut you reset or clear
stays that way. An administrator changes the set for every account with `/etc/xdg/kglobalshortcutsrc`.

These keys open a terminal program, or raise its window when it is open:

| Key | Program |
|---|---|
| `Meta+Shift+M` | `mc`, files |
| `Meta+Shift+E` | `aerc`, mail |
| `Meta+Shift+B` | `lynx`, the web |
| `Meta+Shift+U` | `rmpc`, music |
| `Meta+Shift+C` | `ikhal`, the calendar |
| `Meta+Shift+G` | `iamb`, chat |
| `Meta+Shift+W` | `micro`, the editor |

### Virtual desktops

There are four, named `main`, `www`, `hack` and `misc`, and `Ctrl+F1` to `Ctrl+F4` switch to them.
Change them on the **Virtual Desktops** page.

### Window rules

KWin keeps rules in `~/.config/kwinrulesrc`. A rule matches windows by class, title, role or type, and
sets a property such as position, size, desktop or layer.

KDOS ships none. `kdos-appbox` writes one for each [box](../../kdos/06-reference/glossary.md#box), in a
group `kdos-box-<box>`, which colours the box's title bar. It leaves your own rules alone.

### The KWin scripts

Turn the terminal keys and the window memory off on the **KWin Scripts** page. The window memory is in
`~/.local/state/kdos/window-memory`.

## Usage

### Finding a shortcut

Press `Meta+F1` or `Meta+/`. The key card lists the shortcuts in force now, and you can search it.
System Settings → **Shortcuts** lists every action, bound or not.

### Changing or removing a shortcut

1. Open System Settings → **Shortcuts** and find the action, for example **KWin → Close Window**.
2. Click the key field and press the new keys, or clear it. If another action holds the keys, the page
   asks whether to take them.
3. Choose **Apply**.

**Use Default** puts KDE's key back, not KDOS's.

### Binding a command

On the same page choose **Add New** → **Command or Script**, give a command such as `kdos theme amber`
and its keys, then **Apply**.

### Adding a window rule

1. Right-click the window's title bar → **More Actions** → **Configure Special Window Settings**.
2. Add a property, such as **Virtual Desktop**, set it to **Force** with a value, and choose **Apply**.

System Settings → **Window Rules** lists every rule, and exports and imports them as files.

### Turning on auto-tiling

```bash
kdos tiling on                     # or off, or toggle
kdos tiling on --only www,hack     # only on these desktops
```

Krohnkite's own keys that the desktop already uses, such as `Meta+L`, stay unbound until you bind them.

### Setting the touchpad and the mouse

Use System Settings → **Touchpad** and **Mouse**. The choices apply at once, per device.

## Tips

- A program sees a key only when no global shortcut holds it.
- **KDOS Key Card** on the **Desktop Effects** page turns the key card off, and its keys with it.

## Troubleshooting

**A shortcut does nothing.** Search for its keys on the key card: another action may hold them. A game
or a virtual machine's window can also keep keys to itself while it has the focus. To list KWin's own
actions, and see whether yours is there:

```bash
qdbus6 org.kde.kglobalaccel /component/kwin shortcutNames
```

**A KDOS shortcut is missing in an account copied from another machine.** Delete the record of what was
copied, then log in again:

```bash
rm ~/.local/state/kdos/kglobalshortcutsrc.seeded
```

**A boxed window's title bar is not coloured.** The program draws its own title bar, or the box has no
rule. Look with `grep -A6 kdos-box- ~/.config/kwinrulesrc`.

## Known gaps

- [Meta+A walks through activities from an account's second login](../../kdos/06-reference/known-gaps.md#metaa-walks-through-activities-from-an-accounts-second-login)

## See also

- [KWin](../../kdos/04-programs/kwin.md): its KDOS settings, scripts and effects
- [The window model](../../kdos/03-architecture/window-model.md): placement, tiling and snapping
- [Session and environment](session-and-environment.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 444.* Previous: [443. Session and environment](session-and-environment.md) · [Contents](../README.md) · Next: [445. The panel and the launcher](panel-and-launcher.md)
