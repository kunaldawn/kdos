# The desktop

This chapter is for using KDOS day to day: what is on the screen, how to start programs and arrange
windows, and which keys do what.

The desktop is KDE Plasma 6.8. KDOS changes its defaults, gives it its own look and adds a few
pieces. Plasma's own documentation applies to everything not described here. `Meta` below is the key
with the Windows or Command logo.

## What is on the screen

This is the default desk:

| Where | What |
|---|---|
| Bottom-left | **Start**, which opens the application menu |
| Beside it | The pager: the four desktops, `main`, `www`, `hack` and `misc` |
| Middle | The pinned applications, and a button for each open window |
| Right of them | The meters: processor, memory and network |
| Right | The system tray, the clock with the date, and Show Desktop |

Change a panel the Plasma way: right-click an empty part of it and choose **Add or Manage
Widgets…** or **Show Panel Configuration**. Right-click the wallpaper for **Enter Edit Mode** and
**Desktop and Wallpaper**. Your changes outlive every colour switch and every update. Only laying
out a desk again replaces them.

## The desks

A *desk* is an arrangement of panels, with the window behaviour that goes with it:

| Desk | Panels | Windows |
|---|---|---|
| **KDOS**, the default | One panel along the bottom of each screen | Float, and snap to the edges |
| **Dock** | A thin bar at the top with the window's menu, the tray and the clock, and a dock at the bottom that moves out of a window's way | Float, and snap |
| **Tiling** | One thin bar at the top, with the window list and the processor and memory as text. No pinned applications | Every new window is tiled |

Choose one in the Welcome tour, by typing `desk dock` in KRunner, or from a prompt:

```sh
kdos desk                 # which desk this account is on
kdos desk tiling          # lay the panels out as the Tiling desk
kdos desk undo            # put back the panels the last desk replaced
```

**Laying out a desk replaces every panel.** KDOS first saves the old ones, for `kdos desk undo` and
as a dated copy under `~/.local/share/kdos/desk-backup/` that nothing deletes. The desk also sets
auto-tiling: Tiling turns it on, the other two turn it off.

The KDOS desk needs a screen about 1,400 logical pixels wide, which is the width divided by the
scale. On a narrower one it leaves things out as it is laid out:

| Logical width | What the panel leaves out |
|---|---|
| Under 1,400 | The word Start, and the network meter |
| Under 1,150 | The pager as well |
| Under 900 | It does not fit. Use the Dock or Tiling desk |

Run `kdos desk kdos` after you change the scale, the resolution or the font size. Without it a panel
that became too narrow is cut off at the right, where the clock is.

**Pinned applications** are Konsole, Dolphin, Firefox ESR and Kate. To pin another, right-click its
task and choose **Pin to Task Manager**. To unpin one, drag it off.

A new account gets the desk named in `/etc/xdg/kdosrc`, which the installer writes. Your own choice
is in `~/.config/kdosrc`.

## The panel

Click a **meter** for a larger chart. Right-click it and choose **Configure** to pick other
sensors: each box's processor, memory and disk use are among them, and the energy an application has
used. **System Monitor** in the Start menu shows the same on its **KDOS** page.

### The system tray

The tray holds Plasma's own items (volume, network, Bluetooth, battery, notifications, devices and
others), the input method, and three of KDOS's:

| Item | Shows | Click |
|---|---|---|
| **Software updates** | An update ready to install, one waiting for a restart, or known vulnerabilities an update closes | Opens Discover. Nothing is installed unasked |
| **Privacy lamps** | A lamp for the microphone, the camera and the screen, while something captures it | See [Who is using the camera and microphone](#who-is-using-the-camera-and-microphone) |
| **Getting started** | A checklist for a new machine, such as a backup, a phone and the disk's encryption. It ticks itself, and hides when everything is done | Opens the list, where you can dismiss an item |

## The Start menu

**Start**, or `Meta` on its own, opens the menu. Type to search it. KDOS adds two categories:
**Boxes**, for applications you exported from a box, and **Library**, for the offline books, maps
and courses on this machine.

An application that runs in a box has a row like any other. Its first start in a session is slower,
because its container has to start.

## KRunner and the KDOS runner

`Meta+Space`, `Alt+Space` or `Alt+F2` opens KRunner. It finds applications, files, settings pages and
open windows, does sums and unit conversions, and runs a command line.

It also runs KDOS's own commands:

| Type | Gets |
|---|---|
| `accent amber`, `accent next`, `phosphor on`, `night light`, `reduced motion` | The look |
| `desk dock`, `tiling off` | A desk; auto-tiling |
| `update check`, `doctor`, `do not disturb`, `stay awake` | The checks and the switches |
| `box stop www`, `box enter www` | Start, stop or restart a box, or open a shell in it |
| `install gimp` | A search for it in Discover |
| `why /etc/fstab` | Which package a file comes from |
| `keys tile` | The shortcuts whose names match, with their current keys |
| `setup network` | A page of settings by its name in `/etc/kdos/menu.conf` |
| `lib photosynthesis` | A search of the offline library alone |
| `ask what is a box?` | An answer from the language model on this machine, if you installed one (see [Ask](../04-programs/plasma-shell.md#ask)) |

The offline library is this book, the `kdos*` manual pages, Zeal's docsets, ZIM archives that
`kiwix-serve` is serving, Kolibri's courses and map coordinates.

On the live medium KRunner keeps no file index, so it finds only recent documents and paths you
type. Use Dolphin's search there.

## Windows

Windows float. A new window opens where the same application's last one closed, at the same size, or
in the centre of the screen. To have every window open centred, turn off KDOS's window-memory script
on System Settings' KWin Scripts page.

**Snapping.** Drag a window to an edge or a corner, or press `Meta` with an arrow key, for a half or
a quarter of the screen. Drag it to the top to maximize it. `Meta+T` opens the tile editor, where you
draw tiles of your own; hold `Shift` while dragging a window to drop it into one.

**Auto-tiling** places every new window in a tile. It is off by default. `Meta+Shift+T` switches it:

```sh
kdos tiling on                     # also off and toggle
kdos tiling on --only hack,misc    # tile these desktops alone
```

It brings keys of its own, which the key card lists while it is on.
[The window model](../03-architecture/window-model.md) has the details of placement and tiles.

**Boxed windows** have a title bar in the box's colour, so you can tell them from the host's. You
choose the colour on the box's page in System Settings (see [Boxes](applications.md#boxes)).

**The window menu**, `Alt+F3` or a right-click on the title bar, moves and resizes a window, keeps it
above the others and sends it to another desktop or screen. **More Actions → Configure Special Window
Settings** writes a rule for that window.

## Workspaces

KDOS sets up four virtual desktops in a row. `Ctrl+F1` to `Ctrl+F4` go to each, and `Meta+Ctrl+←` and
`Meta+Ctrl+→` move along. `Meta+W` shows every window and desktop, and `Meta+G` the desktops as a
grid. Add, remove and rename them on System Settings' Virtual Desktops page.

## Keyboard shortcuts

`Meta+F1` or `Meta+/` opens the **key card**: every shortcut with its current key, yours included,
and a search box. `kdos help --keys` prints the same list. The shortcuts are KDE's, and the tables
mark the ones KDOS added or moved with †.

| Key | Action |
|---|---|
| `Meta` | The Start menu |
| `Meta+Space`†, `Alt+Space`, `Alt+F2` | KRunner |
| `Meta+Return`†, `Ctrl+Alt+T` | Konsole |
| `Meta+E` | Dolphin |
| `Meta+V` | The clipboard history |
| `Meta+Shift+T`† | Auto-tiling on or off |
| `Meta+Ctrl+Shift+N`† | Night Light on or off |

### Terminal programs, one key each

| Key | Program |
|---|---|
| `Meta+Shift+M` | `mc`, files |
| `Meta+Shift+E` | `aerc`, mail |
| `Meta+Shift+B` | `lynx`, the web |
| `Meta+Shift+U` | `rmpc`, music |
| `Meta+Shift+C` | `ikhal`, the calendar |
| `Meta+Shift+G` | `iamb`, chat |
| `Meta+Shift+W` | `micro`, the editor |

The key raises the program's window, or opens one in Konsole when there is none. The window stays
after the program exits, so you can read an error; close it before you press the key again.

Only `lynx` is on every machine. Until you install one of the others, its key opens a plain shell:

```sh
for p in mc aerc rmpc khal iamb micro; do sudo kdos update install "$p"; done
```

### Window keys

| Key | Action |
|---|---|
| `Meta+Q`†, `Alt+F4` | Close the window |
| `Alt+Tab`, `Alt+Shift+Tab` | Switch applications |
| `Meta` with an arrow | Snap to that half; a second arrow makes it a quarter |
| `Meta+PgUp`, `Meta+PgDown` | Maximize; minimize |
| `Meta+T` | The tile editor |
| `Alt+F3` | The window menu |
| `Meta+W`, `Meta+G` | The Overview; the desktop grid |
| `Meta+D` | Show the desktop |

### Session, screen and media

| Key | Action |
|---|---|
| `Meta+L` | Lock the screen |
| `Ctrl+Alt+Del` | Log out, restart, shut down or sleep |
| `Print`† | Screenshot of the whole screen |
| `Shift+Print`†, `Meta+Shift+S` | Screenshot of a rectangle you draw |
| `Alt+Print`†, `Meta+R` | Record a rectangle to a video |
| `Meta+P` | Extend, mirror or switch screens |

Screenshots are Spectacle's. `kdos-shot` takes them from a prompt.

### Accessibility

`Meta+Alt+S` turns the Orca screen reader on or off, on the login screen too. `Meta+=`, `Meta+-` and
`Meta+0` zoom in, out and back. See [Accessibility](accessibility.md).

### Changing the bindings

Use System Settings → Keyboard → Shortcuts. Your keys are in `~/.config/kglobalshortcutsrc`, and an
update never moves one you changed.

Two keys are not on that page. `Ctrl+Space` turns the input method on and off, and `Meta+Alt+Space`
cycles its groups (see [Input methods](administration.md#input-methods)).

### Switches from a prompt

```sh
kdos toggle                  # every switch and its state
kdos toggle dnd              # Do Not Disturb on or off
kdos toggle night-light on
kdos toggle stay-awake       # no sleep and no screen lock until switched off
kdos toggle reduced-motion   # every animation off
```

## Notifications

The bell in the tray keeps every notification. System Settings → Notifications decides what each
program may show. KDOS's own are listed there as **KDOS Tools**.

KDOS tells you, among other things, when:

- programs were updated and still run the old version, so you should log out or restart;
- an installed package has a known vulnerability (not on the live medium);
- a device needs firmware that `sudo kdos firmware sync` would install;
- the last update did not start, and the earlier version is running;
- a program was closed to free memory.

Plasma warns when a disk falls to 10% free, or to about 98 GiB on a disk larger than about a
terabyte.

Raise one yourself with `make && kdos notify done`, or later with `kdos remind in 10m "tea"`.

## Files

Dolphin, on `Meta+E`, is the file manager. `F4` opens a terminal in the folder. Dragging between two
folders on one filesystem moves the files without asking; across filesystems a menu opens.

Its side bar has the KDOS **Library**, `library:/`: the offline books, maps, models, docsets and
courses on this machine, with their sizes. `kdos places add DIR` adds a folder to the side bar.

Right-click a file for KDOS's own actions:

| Action | Does |
|---|---|
| **Open in a throwaway box** | For a document you do not trust. Opens it read-only in a box of its own with no network and an empty home, and destroys the box afterwards. Offered for the types a boxed application opens |
| **Send with a Code Word** | Sends files to another machine over one code word (see [`kdos share`](../04-programs/kdos-command.md#kdos-share)) |
| **Verify** | Checks the file against a `SHA256SUMS`, `.sha256`, `SHA512SUMS` or `.sha512` beside it, or checks its KDOS signature |
| **Git Status Here** | Opens `lazygit` in the folder, once it is installed |
| **Transcribe** | Writes the speech of an audio or video file as text, once the `whisper.cpp` and `whisper-model-base-en` ports are installed |

Double-clicking a `.ktar` application set or a `.kpack` pack opens it in Discover, which installs it
with no network.

### The trash

Deleting in Dolphin moves a file to the trash. The same trash works from a prompt:

```sh
kdos trash report.odt          # move a file to the trash
kdos trash --list              # what is in it
kdos trash --restore <name>    # put one back where it came from
kdos trash --empty             # delete everything in it
```

### Opening a file

Every type has a default application; the table is in
[Default applications](applications.md#default-applications). To change one, right-click a file and
choose **Open With**, then *Other Application…*. System Settings' Default Applications and File
Associations pages do the same. Your choices are in `~/.config/mimeapps.list`.

## The clipboard

`Meta+V` shows what you copied before, text and pictures, and pastes any of it again. Selecting text
and pressing the middle button pastes without touching the clipboard. `wl-copy` and `wl-paste` reach
the clipboard from a prompt.

## Locking, idle and power

On mains power the screen dims after 5 minutes, locks after 10 and turns off after 15. For the first
5 seconds of the lock, a key or a move unlocks it without a password. On battery, dimming and turning
off come sooner. The screen also locks before every sleep.

| To change | Go to |
|---|---|
| Dimming, turning off, sleep, the lid and the power button | System Settings → Power Management |
| Locking, and the lock screen's wallpaper | System Settings → Screen Locking |
| The power profile | The battery item in the tray. TLP applies it, so your settings in `/etc/tlp.d` stay in force |

**The power button shuts the machine down**, wherever you are. Open applications are asked to close
first. After 2 minutes the machine shuts down anyway and unsaved work is lost; the notification's
**Cancel Logout** stops it. Held for a second in a session, the button opens the logout screen
instead. With nobody logged in, closing the lid puts the machine to sleep.

The live medium and a virtual machine never lock by themselves, and a virtual machine does not sleep
when idle.

Before a presentation or a long job, run `kdos toggle stay-awake`. From a prompt, `kdos-power
suspend`, `kdos-power reboot` and `kdos-power poweroff` do what the menu's buttons do. A Hibernate
button appears only with a [disk swap as large as memory](../06-reference/known-gaps.md#hibernation-needs-a-disk-swap-as-large-as-memory).

## Displays

System Settings → Display & Monitor sets each screen's place, resolution, refresh rate, scale and
colour profile. `Meta+P` switches between extending, mirroring and one screen. From a prompt:

```sh
kscreen-doctor -o                            # list the screens
kscreen-doctor output.HDMI-A-1.scale.1.5     # change one
```

## Removable media and devices

Plug in a stick, a disk or a phone, and the Device Notifier offers to open it. It appears at
`/run/media/<user>/<label>`. Use **Safely remove** before you pull it out.

The person at the machine needs no password for a removable disk. An internal disk needs an
administrator's, unless you are in `wheel`.

A Windows (NTFS) disk that was not shut down cleanly, or that holds a hibernated Windows, opens
**read-only**, so you can copy files off it. To write to it, shut Windows down fully, with fast startup
off. [Known gaps](../06-reference/known-gaps.md#a-disk-windows-left-in-use-opens-read-only) says what to
do without Windows at hand.

| Job | Program |
|---|---|
| Partition, format, resize, check | Partition Manager |
| Write a disk image to a stick | ISO Image Writer |
| A disk's health | Info Center. Plasma also notifies you when a disk reports that it is failing |
| An encrypted folder | Plasma Vaults, in the tray |
| A camera's photos | `camera:/` in Dolphin |
| A phone's files | KDE Connect over the network, or `mtp:/` in Dolphin over USB |

## Who is using the camera and microphone

A lamp lights in the tray while a program uses the microphone, the camera or the screen. It names the
program and its box, such as "Firefox in box www". A click mutes every microphone, or stops every
camera or screen capture it can. The middle button lists each one with its own **Mute** or **Stop**.

```sh
kdos privacy                  # who has the microphone, the camera and the screen now
kdos privacy mute <id>        # mute one the list names; also unmute, stop
kdos privacy --watch --json   # a line at every change, for a script
```

A program that opens a camera device directly is seen too. When two boxes run the same program under
the same process number, the lamp names it with no box.

## When the desktop misbehaves

Start with `kdos doctor`, or System Settings' Health page, which shows the same report.

| Symptom | What to do |
|---|---|
| The panel or the desktop is frozen | `kquitapp6 plasmashell; kstart plasmashell` from Konsole or KRunner. One that crashed comes back by itself |
| The panels are not as you left them | `kdos desk undo`. Older ones are under `~/.local/share/kdos/desk-backup/` |
| Windows tile when they should float | `kdos tiling off`, or `Meta+Shift+T` |
| A key does nothing | `Meta+F1` shows what it is bound to now |
| The look is wrong after an accent change | `kdos theme --audit` says what does not match; `kdos theme <accent>` repairs it |
| Phosphor mode is hard to read | `kdos phosphor off` |
| The screen is black, or the login screen comes back | `Ctrl+Alt+F2`, log in, and read the logs below |

The session's log is `~/.local/share/sddm/wayland-session.log`. The login screen's is
`/var/log/sddm.log`, which needs `sudo` to read. The system's is `/var/log/messages`, which an
administrator can open directly. A session does not start without its message bus: check it with
`service --user status dbus`.

## See also

- [Theming](theming.md): the accents, Phosphor mode, fonts and the wallpaper
- [Applications](applications.md): Discover, boxes and the default applications
- [Administration](administration.md): networking, printers, users, updates and backups
- [Accessibility](accessibility.md): the screen reader, zoom and the keyboard aids
- [KWin](../04-programs/kwin.md) and [The Plasma shell](../04-programs/plasma-shell.md): how KDOS
  configures them

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 7.* Previous: [6. Installation](installation.md) · [Contents](../README.md) · Next: [8. Applications](applications.md)
