# Xwayland and X11 applications

KDOS has no Xorg server. A program that speaks only X11 runs on [Xwayland]{.idx}, an X server whose
windows appear on the Wayland desktop like any other. Why X is allowed only in this form is in
[No Xorg server, and one carve-out](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Installation

Xwayland is on every image, and nothing has to be enabled. KWin creates the X display when the session
starts, and starts Xwayland when the first X11 program connects. Ten seconds after the last one leaves,
Xwayland ends. The login screen has no X server.

| Port | Provides |
|:--|:--|
| [xwayland](#port-xwayland) | `/usr/bin/Xwayland`, and no other X server |
| [mesa](#port-mesa) | OpenGL for X11 programs |
| [xkbcomp](#port-xkbcomp) | The keyboard maps |

Old Motif and Xt programs ask for the X server's own fonts, which are not on the image:

```bash
sudo kdos update install font-misc-misc font-cursor-misc font-adobe-75dpi
```

## Configuration

### KWin's settings for X11 programs

- System Settings → **Display Configuration** → **Legacy Applications (X11)** sets who enlarges X11
  programs on a scaled screen: KWin, which blurs them, or the programs themselves.
- **Application Permissions** → **Legacy X11 App Support** sets whether X11 programs may read keys typed
  into other windows: never, only with a modifier, or always. Some push-to-talk tools need it.

### Which toolkits choose X11

[Wayland]{.idx} comes first wherever a toolkit has it:

| Toolkit | Runs on |
|:--|:--|
| GTK | Wayland, unless the program sets `GDK_BACKEND=x11` |
| Qt | Wayland, or X11 when its Wayland part cannot start |
| SDL, Clutter, Firefox | Wayland |
| Tk, Motif, Java (Swing, AWT) | Xwayland only |

### Boxed applications

A [box](../17-appendices/glossary.md#box) gets the X11 display unless its profile says `x11 = no`,
because nothing says in advance which programs need it. **The display is also a way around the box's
limits:** KWin cannot tell an X11 window's box, so it filters nothing that window does. Set `x11 = no`
to confine a box that does not need X11; see
[Box profiles](../../kdos/04-programs/kdos-appbox.md#box-profiles).

In a box too, Qt and SDL programs are told to try Wayland first, and a menu entry that would force X11
is changed to use Wayland.

## Usage

### Checking that Xwayland is there

In Konsole:

```bash
echo "$DISPLAY"          # such as :0
ls /tmp/.X11-unix/       # X0 for :0
pgrep -a Xwayland        # nothing, until an X11 program runs
```

`kdos doctor` checks the same in its Desktop section.

### Running a program on X11

For one start of a GTK or a Qt program:

```bash
GDK_BACKEND=x11 <program>
QT_QPA_PLATFORM=xcb <program>
```

For every start, copy the program's desktop entry to `~/.local/share/applications/` and put
`env GDK_BACKEND=x11` at the front of its `Exec` line; see
[Adding an application to the menus](panel-and-launcher.md#adding-an-application-to-the-menus).

To test X11 itself, open a Tk window:

```bash
echo 'pack [button .b -text "X11 works" -command exit]' | wish
```

### Running an X11 program from tty2 or SSH

Log in as the session's user. Find the display's number and the path of its cookie, then give the
program both:

```bash
ls /tmp/.X11-unix/
tr '\0' '\n' < /proc/$(pgrep -u "$USER" -x kwin_wayland)/environ | grep XAUTHORITY
DISPLAY=:0 XAUTHORITY=<that path> <program>
```

### Checking OpenGL through Xwayland

The host has no `glxinfo`. It comes in a box, which needs a network to install:

```bash
kdos app install app.mesa-utils
glxinfo | head -20
glxgears                 # or es2gears_x11
```

The renderer it names is the box's Mesa, not the host's.

## Tips

- An X11 window from a box has no box colour on its title bar.
- The on-screen keyboard does not appear by itself for an X11 window. Open it from the system tray.

## Troubleshooting

**A program cannot open the display.** Its shell has no `DISPLAY` or no cookie. Start it from Konsole,
or as [above](#running-an-x11-program-from-tty2-or-ssh). In a box, look at the `x11` key with
`kdos-box profile <box>`. Remove `x11 = no`, then start the box again.

**There is no socket in `/tmp/.X11-unix/`.** The directory must belong to root with mode 1777; `rcS`
makes it at boot. Otherwise read KWin's messages, then log in again:

```bash
grep -i xwayland ~/.local/share/sddm/wayland-session.log
kpkg info xwayland
```

**A program stops with a GLX error.** If `glxinfo` shows that the `GLX` extension is there, the
program's own OpenGL libraries are missing. See
[Desktop GL and GLX](../../kdos/05-developer/testing.md#desktop-gl-and-glx).

**A Java program draws a blank or misplaced window.** Tell Java that there is no frame around it:

```bash
_JAVA_AWT_WM_NONREPARENTING=1 <program>
```

**Typing ignores the input method.** Only GTK 3 and GTK 4 programs on the host have one under Xwayland;
see [Input methods](input-methods.md).

**A program with Wayland support runs on X11 anyway.** Something forces it: `GDK_BACKEND=x11`,
`QT_QPA_PLATFORM=xcb` or `SDL_VIDEODRIVER=x11` in its environment, or its desktop entry. This lists the
entries that do:

```bash
grep -l 'GDK_BACKEND=x11\|QT_QPA_PLATFORM=xcb' /usr/share/applications/*.desktop ~/.local/share/applications/*.desktop
```

## Known gaps

- [X11 programs other than GTK ones get no input method](../../kdos/06-reference/known-gaps.md#x11-programs-other-than-gtk-ones-get-no-input-method)
- [Some applications do less on Wayland](../../kdos/06-reference/known-gaps.md#some-applications-do-less-on-wayland)

## See also

- [Xwayland in KWin](../../kdos/04-programs/kwin.md#xwayland)
- [The environment a box receives](../../kdos/03-architecture/session.md#the-environment-a-box-receives)
- [Boxes](boxes.md), [Graphics drivers](graphics-drivers.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 446.* Previous: [445. The panel and the launcher](panel-and-launcher.md) · [Contents](../README.md) · Next: [447. Input methods](input-methods.md)
