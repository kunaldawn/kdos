# Xwayland and X11 applications

This page is for anyone running a program that is older than Wayland or was never ported to it.
Wayland is the display system the KDOS desktop uses. X11 is the older one, and some programs can
only speak the X11 protocol.

KDOS has no Xorg server, the traditional X11 display server. Programs that need X11 run on
[Xwayland]{.idx} instead. Xwayland is an X server that is itself a client of KWin, the desktop's
window manager, and it draws each X11 window as a window of the desktop.

This page covers:

- how Xwayland is started;
- which settings decide whether a program uses it;
- how to run an X11 program on purpose from a terminal, from another console or inside a box;
- how to check that X11 and its OpenGL work;
- what to look at when an X11 program does not open.

Why X is allowed only in this form is explained in
[No Xorg server, and one carve-out](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out),
and how KWin runs it in [KWin](../../kdos/04-programs/kwin.md).

## Installation

There is nothing to switch on. Xwayland is part of every image that has the desktop, and it is
not a service. Several packages work together to make it useful. Each link below goes to the page
of the port, the KDOS recipe that builds that package:

- [xwayland](#port-xwayland) installs `/usr/bin/Xwayland`. Its recipe builds no other X server.
- [kwin](#port-kwin) is built with its X11 window management, which it needs to run Xwayland and
  manage X11 windows. KWin starts Xwayland itself.
- [mesa](#port-mesa) is the graphics library. It is built with the X11 platform and GLX behind
  [libglvnd](#port-libglvnd), so an X11 client gets OpenGL. GLX is the X11 extension through
  which an X11 program asks for OpenGL.
- [xkbcomp](#port-xkbcomp) compiles the keymaps Xwayland asks for, from
  [xkeyboard-config](#port-xkeyboard-config)'s data. A keymap says which character each key
  produces.
- [font-misc-misc](#port-font-misc-misc), [font-cursor-misc](#port-font-cursor-misc) and
  [font-adobe-75dpi](#port-font-adobe-75dpi) are the core X fonts, the ones a Motif or Xt program
  asks the server for by name. They are not in the base the ISO carries.
  `sudo kdos update install <port>` adds each one (see
  [Installing software](updating.md#installing-software)).
- The X client libraries, `libX11`, `libxcb` and the rest, are ports on the `x11` shelf. Any
  application that needs them links them.

The start happens in two steps:

1. When the session's KWin starts, it creates the X display. It puts `DISPLAY` and `XAUTHORITY`
   into the session's environment, so every program the session starts has them. `DISPLAY` names
   the display an X11 program should connect to. `XAUTHORITY` is the path of the file that holds
   the cookie, a secret an X11 program must present before the server accepts it.
2. Xwayland itself starts when the first X11 client connects. KWin then runs plasma-workspace's
   `/usr/lib/libexec/plasma-setup-xwayland` with `DISPLAY` set, and takes the X11 window-manager
   selections. Taking them is how a program tells an X server that it is the window manager.

The greeter is the login screen, and its KWin starts no X server at all. Nothing is enabled by
hand, and `fs/etc/X11/` does not exist.

The live medium and an installed system behave the same.

## Configuration

### The Xwayland build

These are the switches the recipe builds Xwayland with:

<!-- kfs:include ports/core/x11/xwayland/build.sh lines=12-30 pin=6112a6b18978 -->

What each switch does is on the [xwayland](#port-xwayland) package page. The keymaps it compiles
at run time are written to `/var/lib/xkb`.

### KWin's settings for X11 programs

Two pages of System Settings change how KWin treats X11 programs:

- **Display Configuration** → **Legacy Applications (X11)** sets who scales X11 programs. Either
  KWin scales them, which blurs them on a scaled screen, or they apply the scaling themselves.
- **Application Permissions** → **Legacy X11 App Support** sets whether an X11 program may read
  the keys typed into Wayland windows: never, only with a modifier, or always. Programs that rely
  on global key grabs, such as some push-to-talk tools, need it.

### Which toolkits choose X11

A toolkit is the library a program draws its windows with, such as GTK or Qt. Many toolkits have
two back ends, one for Wayland and one for X11, and an environment variable tells them which to
use. Every login shell exports the toolkits' back ends, and [Wayland]{.idx} comes first in each
that has one:

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=96-107 pin=a3a54207979f -->

What that means for each toolkit:

- **GTK** tries Wayland first on its own. `GDK_BACKEND` is left unset, so a program that sets
  `GDK_BACKEND=x11` for itself gets Xwayland.
- **Qt** takes the list `wayland;xcb` and uses X11 only when its Wayland plugin cannot start.
- **SDL** is built with its Wayland driver alone, so `SDL_VIDEODRIVER` names no fallback.
- **Clutter** and **Firefox** are told to use Wayland.
- **Tk** and **Motif** have only an X11 back end, so every Tk or Motif program runs on Xwayland.
- **Java** Swing and AWT run on Xwayland.

A port whose program misbehaves on Wayland can force X11 in its own [desktop entry]{.idx}, the
`.desktop` file that puts the program in the menus and says how to start it. Brasero's
recipe does:

<!-- kfs:include ports/core/optical/brasero/build.sh lines=35-35 pin=e5ebc99b52b4 -->

### Boxed applications

A [box](../17-appendices/glossary.md#box) is a container that one application runs in. Handing
a box the X11 display limits how far the box can be confined, so the box's profile has a key for
it.

A box receives no profile environment, so the login shell's exports above do not reach it. KWin
normally knows which box a window comes from, because the box connects through a Wayland socket
that carries a tag, and KWin refuses a tagged client some of the protocols it offers. Xwayland is
one client to KWin, so an X11 window in a box is drawn untagged and nothing it binds is filtered.

A box is handed the X11 display anyway unless its profile's `x11` key says `no`. There are two
reasons. Tk, Java, Motif, FLTK, GTK 2 and Xt programs have no other way to open a window, and
nothing in a package says which toolkit a program draws with.

The cost shows in the state recorded for each launch. A box handed the display is at most
`tagged`, which means it has a tag and also a way past it. `x11 = no` is what confines one: a
launch is recorded as `confined` only when the box has no X11 display in reach.

[`kdos-appbox`]{.idx}, the program that starts boxed applications, sets `DISPLAY` and
the cookie itself (`src/system/kdos-appbox/main.c`):

<!-- kfs:include src/system/kdos-appbox/main.c lines=609-619 pin=d5d375bfd8a5 -->

A launch with no `DISPLAY`, from a prompt outside the session, takes the session's display and
cookie from the command line of your `kwin_wayland` (`--xwayland-display` and
`--xwayland-xauthority`). The sockets in `/tmp/.X11-unix` cannot say which display that is:
`kwin_wayland_wrapper` keeps a second one there for Xwayland to start on, and it answers no
client.

It also exports `QT_QPA_PLATFORM=wayland;xcb` and `SDL_VIDEODRIVER=wayland,x11` into every box,
because Qt 5 and SDL 2 would otherwise take `DISPLAY` over the tagged Wayland socket. A catalogue
or pack `env` row that forces X11 is exported after them and wins.

When `kdos-appbox` writes launchers for a boxed application, it removes from the entry's `Exec`
line the assignments that would force X11. An application whose distribution entry asks for
X11 therefore runs on Wayland:

<!-- kfs:include src/system/kdos-appbox/launchers.c lines=409-413 pin=9b7f3a80babb -->

## Usage

### Checking that Xwayland is there

Use these steps when you want to know whether an X11 program has a display to connect to.

1. In Konsole (`Meta+Return`):

   ```bash
   echo "$DISPLAY"
   ls /tmp/.X11-unix/
   ```

   The first command prints the value of `DISPLAY`, and the second lists the directory that holds
   X11 sockets. `DISPLAY` names the display, such as `:0`, and `/tmp/.X11-unix/` holds its socket,
   `X0` for `:0`.

2. See whether the server is running at this moment. With no X11 client it is not:

   ```bash
   pgrep -a Xwayland
   ```

   `pgrep -a` prints the command line of each running process with that name. While a client is
   connected it prints a line such as
   `Xwayland :0 -rootless -core -terminate 10 -listenfd 20 -listenfd 21 -displayfd 76 -wm 67`.
   Ten seconds after the last client leaves, the process is gone and `X0` is still there.

3. `kdos doctor`'s Desktop section checks the socket `DISPLAY` names when it is set. With no
   `DISPLAY` it checks that Xwayland is installed and that `/tmp/.X11-unix` exists, root-owned
   and mode 1777. KWin does not create that directory, and without it no X11 program opens.

### Running a program on X11

You can make a program that would choose Wayland use X11 instead, by setting a variable in front
of its command.

1. To run a GTK program on X11 instead of Wayland, for one start:

   ```bash
   GDK_BACKEND=x11 <program>
   ```

2. For a Qt program:

   ```bash
   QT_QPA_PLATFORM=xcb <program>
   ```

3. A Tk program needs nothing, because Tk speaks only X11. This command opens a test window,
   which closes when its button is pressed:

   ```bash
   echo 'pack [button .b -text "X11 works" -command exit]' | wish
   ```

To make the choice for every start of one program, write your own copy of its desktop entry into
`~/.local/share/applications/`. Put `env GDK_BACKEND=x11` (or `QT_QPA_PLATFORM=xcb`) at the front
of its `Exec` line; see [The panel and the launcher](panel-and-launcher.md#adding-an-application-to-the-menus).

### Running an X11 program from tty2 or SSH

A shell outside the session, such as one on a second console or one you reach over SSH, has no
`DISPLAY`, and Xwayland requires the session's cookie. You supply both by hand.

1. Log in as the same account as the session.
2. Read the display number off the socket, and the cookie's path from KWin's own environment:

   ```bash
   ls /tmp/.X11-unix/
   tr '\0' '\n' < /proc/$(pgrep -u "$USER" -x kwin_wayland)/environ | grep XAUTHORITY
   DISPLAY=:0 XAUTHORITY=<that path> wish
   ```

   The first line lists the socket. The second prints the `XAUTHORITY` line from the environment
   of your running `kwin_wayland` process. The third starts `wish`, Tk's shell, with both values
   set.

### Checking OpenGL through Xwayland

`glxinfo` and `glxgears` are the usual programs for testing OpenGL on X11. The host's
`mesa-demos` port is built for Wayland alone, so `glxinfo` and `glxgears` come from a box. The
host has `es2gears_wayland` and none of the three below.

The `app.mesa-utils` catalogue entry builds Debian's `mesa-utils` and puts the three X11 programs
on the host's path. This needs a network for the first install; without one it stops at
`app.mesa-utils: base did not build`:

```bash
kdos app install app.mesa-utils
glxinfo | head -20
glxgears
es2gears_x11
```

The first command installs the entry. The second prints the first 20 lines of `glxinfo`'s report,
and the last two each run a test program.

`glxinfo` shows two things. One is the GLX extension, which Xwayland on the host serves. The
other is the renderer, which is the box's own Mesa: an X11 client in a box draws with its box's
libraries. Comparing `es2gears_x11` with the host's `es2gears_wayland` shows what the X11 path
costs; see [Desktop GL and GLX](../../kdos/05-developer/testing.md#desktop-gl-and-glx).

## Tips

- An X11 video player that blocks the screensaver through `org.freedesktop.ScreenSaver`, as VLC
  does, is answered by PowerDevil, so the screen does not dim during playback.
- An X11 window from a box carries no box tag, so it has no box colour on its title bar and none
  of the box's restrictions at KWin. That is why a box is handed the display only when it needs it.
- The title of an X11 window from a box carries no host name. KWin shows an X11 window's client
  machine only when it differs from this one's, and a box answers to the machine's own.
- The Task Manager finds the launcher of an X11 window from a box by the window's class, which
  the generated launcher's `StartupWMClass` names; see
  [Naming rules](../../kdos/04-programs/kdos-appbox.md#naming-rules).
- The on-screen keyboard never rises by itself for an X11 window, which does not speak the
  text-input protocol. Show it from the system tray.
- `kdos why /usr/bin/Xwayland` names the package and recipe it came from.

## Troubleshooting

**An X11 program exits saying it cannot open or connect to the display.** Its shell has no
`DISPLAY` or no cookie. Inside the session, start it from Konsole, or set both as in
[Running an X11 program from tty2 or SSH](#running-an-x11-program-from-tty2-or-ssh).

In a box, the profile's `x11` key decides. `kdos-box profile <box>` shows it, and a box with
`x11 = no` is handed no display. Remove the line, or set `x11 = yes`, and start the box again.

**There is no socket in `/tmp/.X11-unix/`.** KWin could not create the X display. Read the session
log for KWin's Xwayland lines. This command prints every line of the log that mentions Xwayland:

```bash
grep -i xwayland ~/.local/share/sddm/wayland-session.log
```

Check that the package is installed with `kpkg info xwayland`. The display is created when KWin
starts, so log in again after installing it.

**An X11 program starts and exits at once with a GLX error, or says no GLX extension is
present.** Run `glxinfo` from the box above. What it lists tells you where to look:

- When it lists no `GLX` extension, the X server is the cause. Xwayland serves GLX only when it
  is built with `-Dglx=true`, as the [xwayland](#port-xwayland) page explains.
- When the extension is listed and a host program still fails, check that the host's OpenGL
  libraries are installed; see
  [Desktop GL and GLX](../../kdos/05-developer/testing.md#desktop-gl-and-glx).

**A Java program draws a blank or misplaced window.** Java's AWT toolkit does not always recognise
the window manager it runs under, and then draws for the wrong kind. The variable
`_JAVA_AWT_WM_NONREPARENTING` tells it not to expect a frame around its window. The login profile
does not set it, so set it on the command line:

```bash
_JAVA_AWT_WM_NONREPARENTING=1 <program>
```

**Typing in an X11 program ignores the input method.** An input method is the program that turns
keystrokes into text for languages a keyboard cannot type directly. An X11 program has an
input-method route only when it is a GTK 3 or GTK 4 program on the host, through fcitx5-gtk's
module ([Input methods](input-methods.md)); every other X11 program has none. See
[X11 programs other than GTK ones get no input method](../../kdos/06-reference/known-gaps.md#x11-programs-other-than-gtk-ones-get-no-input-method).

**A program that has a Wayland back end runs on X11 anyway.** Something is forcing it. Check its
environment for a forcing variable (`GDK_BACKEND=x11`, `QT_QPA_PLATFORM=xcb`,
`SDL_VIDEODRIVER=x11`) and its desktop entry's `Exec` line for an `env` prefix. This command
names every desktop entry, system-wide or your own, that forces GTK or Qt onto X11:

```bash
grep -l 'GDK_BACKEND=x11\|QT_QPA_PLATFORM=xcb' /usr/share/applications/*.desktop ~/.local/share/applications/*.desktop
```

## Known gaps

- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used)

## See also

- [No Xorg server, and one carve-out](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out): what the carve-out allows and what it keeps out
- [Xwayland](../../kdos/04-programs/kwin.md#xwayland): how KWin runs it
- [Input methods](../../kdos/03-architecture/session.md#input-methods): which X11 windows get one
- [The environment a box receives](../../kdos/03-architecture/session.md#the-environment-a-box-receives): `DISPLAY` and the rest inside a box
- [Desktop GL and GLX](../../kdos/05-developer/testing.md#desktop-gl-and-glx): what an X11 client draws with
- [Session and environment](session-and-environment.md), [Input methods](input-methods.md), [Boxes](boxes.md),
  [Graphics drivers](graphics-drivers.md), [Virtual machines](virtual-machines.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 442.* Previous: [441. The panel and the launcher](panel-and-launcher.md) · [Contents](../README.md) · Next: [443. Input methods](input-methods.md)
