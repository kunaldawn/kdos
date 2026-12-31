# Known gaps

This chapter lists what KDOS does not do. It also lists what KDOS does but has never been tried on
real hardware or against a real peer. Read it when something seems to be missing and you want to
know whether it is a bug, a limitation or a choice. It is for anyone using, administering or
contributing to KDOS.

If what you are looking for is described here, KDOS does not do it, or has not been shown to. If
it is not described here and it misbehaves, it is probably a bug worth reporting.

You do not need to have read any earlier chapter. The
[Architecture overview](../03-architecture/overview.md) gives context for the component names used
below, and terms such as *KWin*, *box*, *pack* and *rig* are defined in the
[Glossary](glossary.md).

Each entry has a heading that states the gap in one line. The text under it says what exactly is
missing, why, and what to do instead where there is something. Some entries are known defects:
behaviour the code has today that contradicts its own documentation or usage text. They are listed
so that a reader who meets one knows it is known.

The sections follow the shape of the system: the desktop, applications and boxes, hardware,
installation, boot and updates, security, ports built without a feature, building, sources and
publishing, testing, and this book. Every entry describes the tree, the KDOS source repository, as
it stands. When a gap closes, its entry is removed rather than marked as closed (see
[Principles](../01-philosophy/principles.md#documentation-describes-the-present)).

Three other chapters answer the neighbouring questions:

- [Decisions](../01-philosophy/decisions.md) covers what is absent on purpose, and the reasoning
  behind it.
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#what-you-give-up) covers what that costs
  next to other distributions.
- [Status](status.md) covers how mature the parts that do exist are.

## Desktop

These gaps are in what you see and touch after the machine boots: the login screen, the Plasma
desktop, how programs look, and the small tools around them.

### The login screen runs on a Wayland greeter upstream calls experimental

[SDDM](glossary.md#sddm) is the display manager, the program that puts up the login screen. Its
[greeter](glossary.md#greeter), the part that draws that screen, runs on its own `kwin_wayland`,
the way `/etc/sddm.conf.d/00-kdos.conf` asks. SDDM itself says its Wayland support is
experimental, and Plasma's build marks the Wayland session file for SDDM as not yet for final
users. KDOS has no X server to fall back to.

Nobody has yet shown on real hardware that the greeter starts, logs a person in and out, switches
user, locks and survives a suspend. See [Boot and init](../03-architecture/boot-and-init.md).

### The screen is black with the pointer before KSplash

Between the boot splash and KSplash, Plasma's loading screen, the screen shows only the mouse
pointer on black. This is expected and does not mean the boot has hung. On an idle host with
plain virtio-vga graphics it lasts:

| When | Black screen |
|---|---|
| A live boot | about 1.3 to 1.5 seconds |
| The first login at the login screen after a boot | about 2.9 to 3.6 seconds |
| A later login | about 1.6 to 2.7 seconds |

A busy host makes each of these longer. On a live boot the interval runs from KWin's first mode
set, the moment it sets the display's resolution, to KSplash's first frame. After a login at the
login screen it also includes the login screen's fade-out and the exit of the login screen's own
compositor (the program that draws the screen, which here is a second copy of KWin).

**Why it happens.** Plasma's session starter, `plasma_session`, starts KWin's wrapper. It waits
only until the wrapper's name, `org.kde.KWinWrapper`, appears on the session bus, the message bus
the programs of one login use to talk to each other. That takes a few milliseconds. It then starts
`ksplashqml`, the program that draws KSplash, alongside KWin.

The black interval is therefore the time `ksplashqml` needs from its start to its first frame,
minus the time KWin needs to set the display mode. `ksplashqml` needs about half a second when its
files are already in memory. Most of the interval is `ksplashqml` reading Qt, Qt Quick, Kirigami
and Mesa from the disk or the live image for the first time.

The first login after a boot is the longest, and reading files for the first time explains only
part of the difference. Pre-loading those files from [`rcS`](glossary.md#rcs), before the services
start, takes about 0.65 seconds off a difference of 1.3 to 2 seconds. It also delays the login
screen by about 2 seconds, because the login screen's compositor reads most of the same files.
KDOS therefore does not pre-load them.

**What KDOS controls.** Only the KDOS splash theme, which costs about 0.1 seconds. With its files
in memory, `ksplashqml` shows its first frame after about 0.49 seconds with the shipped theme and
0.39 seconds with a theme of a single rectangle. Nothing in KWin 6.8 changes the rest:

- KWin clears a screen with no window on it to black in its renderer's code. That is a step from
  the boot splash's near-black `(10,10,9)` background. A matching colour would still leave a
  blank screen without the mark and the progress bar.
- None of KWin's `KWIN_DRM_*` variables keeps the picture already on the screen when KWin takes
  over the display.
- KWin draws the pointer from its first frame.

`ksplashqml` cannot start sooner, because it is a client of the compositor that starts beside it.
Closing the gap would need the compositor itself to draw a frame until the first client's frame
arrives, which neither KWin nor plasma-workspace does.

**The handover is not seamless.** KSplash's first frame repeats the boot splash's mark, rule and
progress bar (the bar where the boot splash left it), but it is not the same picture:

- The mark stays on the same pixels. The rule and the bar stay too while the release number shares
  the name's line. On a screen too narrow for both, the release has a line of its own; there that
  line goes, and the rule and the bar move up two lines.
- The release number leaves the name's line, so the name re-centres.
- The boot stage rows disappear, and "Plasma by KDE" appears at the bottom right.
- The lower half of the wordmark takes its shade from the colour scheme (its focus colour mixed
  towards its hover colour). The boot splash mixes the accent towards `libkcolor`'s dim colour
  instead, which no KDE colour role carries. On some [accents](glossary.md#accent), Bone among
  them, that shade therefore changes at the handover.

See [Boot and init](../03-architecture/boot-and-init.md).

### A greeter that keeps failing is not seen by `kdos-dm`

`kdos-dm` gives a password prompt on `tty1`, the first text console, when SDDM is missing or exits
three times in a minute. A greeter that crashes does not make SDDM exit: SDDM itself restarts the
greeter and stays up. After three crashes in a row, each within a minute of its start, SDDM stops
restarting it. A greeter that never draws leaves a black `tty1` and nothing for `kdos-dm` to see.

`tty2` is the recovery console for that case. Press `Ctrl+Alt+F2`, log in, and read
`/var/log/sddm.log`.

### The overview is silent under the screen reader, and the lock screen only partly read

Orca, the screen reader, speaks what a program publishes on the accessibility bus, the message bus
on which programs describe their controls to assistive tools. Two parts of the desktop publish
little or nothing there.

- **The overview.** KWin's overview (`Meta+W`) draws its windows, desktops and search field in a
  scene inside KWin that publishes nothing on the accessibility bus. Orca echoes the keys pressed
  there and says nothing else.
- **The lock screen.** It publishes its password field and its Show Password and user buttons,
  and its Virtual Keyboard button where an on-screen keyboard is chosen. Orca reads those. `Tab`
  also stops on one control that Orca announces with nothing, and never reaches the Sleep and
  Switch User buttons.

Both are upstream behaviour of KWin and of the screen locker, and nothing in KDOS changes them.
See [The screen reader](../02-user-guide/accessibility.md#the-screen-reader).

### The lock screen's and the polkit dialog's password fields have no accessible name

Qt Quick gives a field in the password-edit state no accessible name of its own, only one its QML
sets with `Accessible.name`. Plasma's lock screen (`kscreenlocker_greet`, drawing plasma-desktop's
`MainBlock.qml`) and the polkit agent's password dialog (`polkit-kde-authentication-agent-1`) set
none, so each field reaches the accessibility bus with an empty name and the description
"Password" ("Password…" in the polkit dialog). Orca speaks the description, so the field is
announced, but a tool that finds controls by name does not find it. The login screen's field is
named by KDOS's greeter theme.

Both are upstream QML that KDOS does not patch; an explicit `Accessible.name` on each field closes
it.

### Screen capture has been tried in virtual machines only

Recording and sharing the screen have been checked on the rig, a virtual machine, on plain and on
virgl graphics:

- Spectacle recorded the screen on both, and a window and a region on plain graphics.
- A program that asked the ScreenCast portal for the monitor recorded it on both.
- Firefox ESR shared the monitor from a web page on both, and on virgl it was seen to keep running
  after the share ended.

Each recording was decoded and its frames change. `testing/flows/08-screen-capture.sh` repeats the
Spectacle screen recording and the portal share.

What has not been tried is a session drawn by a real graphics card, OBS Studio, a share from a
boxed browser, a recording with sound, and any format but WebM.

`PipeWire remote error: -2 target not found` in the session's log is not a failed recording.
WirePlumber sends it to a reader whose stream KWin has already closed, which happens whenever the
portal's chooser opens and replaces its previews.

### Orca reads a panel's description twice

A Qt control with the panel role and a description is read as its name and then the description
twice: the installer's console, on the Install and Done pages, is one. Orca speaks a panel's
description as its static text and again among what follows any control, and the check meant to
drop the second copy runs after a cache that already holds the first. Every word is spoken; the
repeat is Orca's, and nothing in KDOS changes it.

### Phosphor mode needs hardware OpenGL

[Phosphor mode](glossary.md#phosphor-mode) draws its CRT pass with a KWin effect. The effect
refuses to load on software rendering (llvmpipe, where the processor does the drawing a graphics
card would do), because a full-screen pass every frame would be the desktop's whole budget there.

A virtual machine with plain graphics, the rig among them, cannot turn Phosphor mode on:
`kdos phosphor on` refuses before it changes anything. `make run-hw`, a GPU passed through to a
guest and VirtualBox's VMSVGA adapter with 3D acceleration can. On VirtualBox KWin's renderer is
`SVGA3D`, and Phosphor mode has been turned on and photographed there.

Two cases have not been photographed:

- An output in HDR gets the plain picture.
- With several outputs and the effect's full-screen pass off, while a full-screen window is
  active on one output, KWin may put the cursor or an overlay on a hardware plane above the pass
  on the others.

See [Phosphor mode](../04-programs/kwin.md#phosphor-mode).

### A login that typed no password leaves the wallet locked

The session's Secret Service, `ksecretd`, keeps saved passwords for KDE programs and for anything
using libsecret or QtKeychain. `pam_kwallet5`, a module that runs as part of logging in, unlocks
it with the password typed at the login screen. An automatic login types none, so the first
program to ask for a saved secret makes the wallet ask for its password once.

The live medium turns the wallet off (`/usr/share/kdos/xdg-live/kwalletrc`), so a live session
keeps no secrets at all. Nothing provides `org.freedesktop.secrets`, the bus name of the Secret
Service, there. As a result:

- `secret-tool`, KeepSecret and any other libsecret or QtKeychain program, and the secret portal,
  report that the service is missing.
- KWallet Manager offers only to turn the wallet on.

See [The security model](../03-architecture/security-model.md).

### System Monitor's Applications page lists nothing

A cgroup is the kernel's way of grouping processes so that they can be counted and limited
together. Plasma's System Monitor groups processes into applications by the cgroup scope each
launch runs in, and almost no process on KDOS is in one:

- A program started on the host has none. Without a systemd user manager, nothing gives a launch
  a scope of its own.
- A store box has none, and a pack box has one only when it was created in a login the user owns
  (see [Boxes are measured by their processes](#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

Every host program shares the login's `session` cgroup, and a box without a scope sits in a cgroup
named by its container's ID. The Applications page, and the Applications table on the Overview
page, therefore list no host program and no such box, and those processes are on the Processes
page only. See
[Boxes on the Applications page](../04-programs/plasma-shell.md#boxes-on-the-applications-page).

### The energy sensors are empty for an account outside `wheel`

`kdos-energyd` serves its ledger to root and `wheel`, the group of administrators, only. System
Monitor's KDOS energy sensors ask it as the person logged in, so for anyone else they stay empty.
The processor's energy counter is a side channel: a reading that can reveal what other programs
are doing. Widening the tier is therefore a decision about how much of that counter other accounts
may see.

### A crashed program shows no crash dialog

KDE's crash handler hands a crash to DrKonqi, which is not a port. A KDE program that crashes is
restarted where its handler restarts it, and nothing offers a backtrace or a report.

Nothing collects a core either. A core is a file holding the memory of a crashed program, which a
debugger can read. The core-file limit is the kernel's default of zero, so a crash leaves only the
kernel's `potentially unexpected fatal signal` line in `/var/log/messages` and whatever the
program printed to the session log.

To collect a core, run `ulimit -c unlimited` in a shell, which lifts the limit for that shell, and
start the program from it. The core is written to the program's working directory.

### Session restore reopens applications, not their documents

The session is set to restore the previous one by default. With that setting, the next login
starts each application that had a window open, from its desktop entry (the `.desktop` file that
describes how to start it) and with no arguments. That means:

- No documents, tabs or window positions come back.
- An application with several windows gets one.
- A window whose program Plasma cannot match to a desktop entry is not restored at all.

The reason is that Wayland applications do not speak the X11 session protocol, so ksmserver saves
none of them, and Plasma's fallback restore records only the desktop entries. See
[Ending a session](../03-architecture/session.md#ending-a-session). Boxes and boxed applications
come back through KDOS's own record.

### Non-KDE programs draw Breeze's icons in Breeze's blue

The KDOS icon themes are the KDOS marks over Breeze. Breeze's symbolic icons follow the colour
scheme only in programs that load them through KDE's icon loader. A GTK, libadwaita or plain Qt
program draws them in the blue baked into the files. The KDOS marks themselves are raster images
and keep their colours under every accent.

### Celluloid draws three of its buttons as missing icons

In a Plasma session, Celluloid, a GTK 4 program, draws its seek-back, seek-forward and sidebar
buttons as GTK's page-with-warning placeholder. There is no workaround, and the buttons still work
when clicked. Other GTK 4 programs may show the same placeholder on other buttons.

**What is known.** GTK's icon lookup (`GTK_DEBUG=icontheme`) finds no icon for
`media-seek-backward-symbolic`, `media-seek-forward-symbolic` or `sidebar-show-right-symbolic` and
falls back to `image-missing`. The cause is not Breeze's files:

- Both seek names are in `breeze-dark` and in Adwaita, the last theme of the chain, and the
  sidebar name is in Adwaita alone.
- Every theme cache lists them, yet GTK misses all three in every theme.
- Celluloid's play and volume buttons, also Breeze Dark's, draw.

The same GTK 4.24 with the same icon tree finds and draws all three under a bare Wayland
compositor, with no portal and GTK's software renderer, whether or not the caches are present. The
miss therefore comes from something the Plasma session adds: the portal's settings, the GL
renderer, the session's scale, the `~/.config/gtk-4.0/settings.ini` Plasma writes, or the
session's `XDG_DATA_DIRS`. Which of them it is has not been established.

**Narrowing it down on your own machine.** Start Celluloid from a terminal in the session with
`GTK_DEBUG=icontheme,iconfallback celluloid`, which makes GTK print its icon lookups. Then start
it again with `GDK_DEBUG=no-portals` and with `GSK_RENDERER=cairo` added, and compare the output.

### A program started with `pkexec` reads none of KDOS's defaults

`pkexec` starts a program as root, and it clears the environment of the program it starts. That
leaves `XDG_CONFIG_DIRS` unset, so a KDE program run as root that way reads `/etc/xdg` alone,
never `/usr/share/kdos/xdg`. It gets KDE's own defaults, not KDOS's fonts, colours and icons.

No KDOS program starts a window that way: the root work of System Settings, Discover and the
installer runs in helpers that draw nothing. A program a person starts with `pkexec` looks like
stock KDE.

### Qt 5 programs look like Qt 5, not like Breeze

KDE's platform theme and the Breeze widget style exist for Qt 6 only. A Qt 5 program (VLC,
LMMS, Mumble and the rest) loads qt5ct under the same platform theme name, `kde`. It draws in the
Fusion style with the accent's palette, the KDOS icons and the desktop's fonts, which `kdos theme`
keeps in step. Its widgets are Fusion's shapes, not Breeze's.

Its Open and Save dialogs are KDE's: qt5ct's `standard_dialogs=xdgdesktopportal` sends them to the
file-chooser [portal](glossary.md#portal).

### Tk, FLTK and Java programs keep their own colours

The accent reaches Qt 6 and KDE programs through the platform theme, GTK programs through
Plasma's GTK bridge and Qt 5 programs through qt5ct. Nothing writes colours for any other toolkit.
These programs show their toolkit's own light-grey defaults in every accent, `paper` included:

- Tk programs (`wish` and the Tk front ends).
- FLTK programs (flrig, fldigi).
- Java programs drawn with Swing or AWT (Digital among them).

Tk and FLTK read X resources at start under Xwayland, and KDOS writes none. Swing would need a
look and feel that follows a colour file, which no shipped package provides.

### *Get New…* downloads nothing

KDE's add-on downloads are switched off for the whole system: `ghns=false` is locked in
`kdeglobals`. Each surface shows it its own way:

- The settings pages have no *Get New…* button.
- The wallpaper dialog's *Get New Plugins…* is greyed.
- The *Get New…* menu of Add Widgets holds only *Install Widget From Local File…*.

Wallpapers, colour schemes, KWin scripts and widgets come from the KDOS add-ons on the image
instead. See [Add-ons](../04-programs/plasma-shell.md#add-ons) and
[Decisions](../01-philosophy/decisions.md#nothing-downloads-at-run-time).

### There is no KDOS widget style

The Union style engine is built, and no style is written for it. The widget style stays Breeze in
KDOS's colours.

### Read Aloud appears in the clipboard's actions only after `kdos speech sync`

Klipper, the clipboard manager, keeps its actions in your `klipperrc`, and its actions have no
condition. `kdos speech sync` therefore adds the Read Aloud action to that file while a voice is
installed and removes it when the last one goes. `kdos speech voice get` and `voice remove` run
`kdos speech sync`, and its autostart entry runs it at each login.

Klipper reads the file when the clipboard applet starts. A voice fetched in the middle of a
session therefore reaches Klipper at the next login.

### Emoji draw everywhere except the text console on `tty1`

Noto Color Emoji ships, and fontconfig resolves the generic `emoji` family to it, so every program
on the desktop draws them. The text console is different. The Linux virtual terminal's font holds
512 monochrome glyphs, which is a kernel limit, and a character the font does not carry renders as
a blank cell. An emoji on `tty1` or `tty2` is therefore a blank cell.

### A fingerprint unlocks `sudo` and the lock screen, and nothing else

PAM is the framework that decides how each program checks who you are, and each program has its
own list of PAM modules, its stack. `pam_fprintd`, the fingerprint module, is in two of them:

- `sudo`'s PAM stack, ahead of the password.
- The lock screen's `kde-fingerprint` stack, which the lock screen offers once a finger is
  enrolled.

The login screen and the console login ask for the password only. To enrol a finger, use System
Settings' Users page or `fprintd-enroll`.

For an account with a fingerprint enrolled, `sudo` over SSH waits on the machine's reader before
asking for the password. `pam_fprintd` is built against basu, which has no login-session queries,
so its only remote-login test is `PAM_RHOST`, which `sudo` never sets.

No reader has been used on this system.

### A security key unlocks nothing until you add it to a PAM stack

`pam_u2f` is a port, and no PAM stack names it: installing it changes no login, no `sudo` and no
lock screen. A key reaches `sudo` once you add its line to `/etc/pam.d/sudo`, as
[Administration](../02-user-guide/administration.md#a-security-key-for-sudo) shows, and a file the
`sudo` package owns is the only place for it, so an update of `sudo` can take the line out again.
The lock screen's own security-key authenticator is compiled out of `kscreenlocker`, so the lock
screen asks for the password or a finger whatever stack has the module. No key has been used with
this system.

### X11 programs other than GTK ones get no input method

An input method is the program that turns key presses into text in scripts a keyboard cannot type
directly; on KDOS it is fcitx5. What reaches it depends on how the application draws:

- **Under [Xwayland](glossary.md#xwayland), on the host.** fcitx5 is built without the XIM front
  end X clients use, and `fcitx5-qt` without its X11 part. An application under Xwayland
  therefore gets no input method unless it is a GTK 3 or GTK 4 program on the host, which loads
  `fcitx5-gtk`'s module and reaches fcitx5 over D-Bus.
- **Under Xwayland, in a box.** No X client has one.
- **Qt 6, GTK 3 or GTK 4 on Wayland.** The application reaches fcitx5 through KWin's
  `text-input-v3`. Pinyin has been typed into a GTK 4 entry (`zenity --entry`) and into AbiWord,
  a GTK 3 program, on the rig.
- **Qt 5 on Wayland.** The application speaks only text-input-unstable-v2, which KWin also
  serves. That has not been tried.

See [the session](../03-architecture/session.md#input-methods).

### AbiWord's candidate window opens at the window's corner

AbiWord's document view gives the input method no cursor position. fcitx5 therefore draws the
candidate list at the top-left of AbiWord's window, over the menu bar, while the text being
composed shows in the page. The text is typed correctly. Fixing it is AbiWord's; `GTK_IM_MODULE`
stays unset host-wide (see [the session](../03-architecture/session.md#input-methods)).

### Rime runs without its plug-ins, and Rime and Chewing have not been typed with

`librime` is built without plug-ins: there is no `librime-lua`, `librime-octagram`,
`librime-predict`, `librime-charcode` or `librime-proto`. A Rime configuration that calls a Lua
filter or translator, as many popular community schema sets do, loads with that step missing,
and Rime has no grammar model and no prediction. The preset schemas of `rime-data` (Luna Pinyin,
Terra Pinyin, Bopomofo, Cangjie 5 and Stroke) need none of them. `fcitx5-rime` and
`fcitx5-chewing` have not been typed with on a booted system. See
[Input methods](../02-user-guide/administration.md#input-methods).

### A GTK program that builds its own file dialog keeps GTK's

A GTK program gets KDE's Open and Save dialogs when it asks the file-chooser
[portal](glossary.md#portal) for them. Two kinds do:

- A GTK 4 program asks the portal.
- A GTK 3 program that uses GTK's native chooser asks it too, because `GTK_USE_PORTAL=1` sends
  that chooser to the portal.

A GTK 3 program that builds GTK's own dialog widget never asks the portal: the Open dialogs of
GIMP, Inkscape and AbiWord are GTK's. Nothing short of changing the program moves it.

### Nerd Font icons are blank on `tty1`, and the shipped configurations turn them off everywhere

Nerd Font icons are the small symbols some terminal programs draw, for example in front of a
filename. They are private-use characters, and the console font cannot carry them, for the reason
given under emoji above, so on `tty1` an icon in front of a filename shows as a hole.

The face itself is on the image. `nerd-fonts-symbols` installs Symbols Nerd Font and its Mono
variant under `/usr/share/fonts/nerd-fonts`. Its `66-nerd-font-symbols.conf` accepts the Mono face
as a fallback for `monospace`, `Terminus` and `Terminus (TTF)` and the proportional face for
`sans-serif` and `serif`, so Konsole can draw one.

What turns them off is each program's own configuration:

- The `yazi` theme that `kdos theme` generates empties all five `[icon]` arrays.
- The shipped `starship.toml` uses plain text and box drawing only.
- The `eza` aliases in `/etc/bash.bashrc` say `--icons=never` rather than relying on a default.
- `lazygit`, for which KDOS installs no configuration, draws none by default.

To turn them back on, configure those four programs one at a time, knowing the same shell on
`tty1` will show holes.

### The on-screen keyboard does not vibrate

`plasma-keyboard` gives haptic feedback through feedbackd's session service, which is not a port,
so a key press is silent to the touch.

### A running session does not reliably follow a keymap change

`kdos keymap <map>` changes the console keymap and, through
[locale1](../04-programs/daemons.md#kdos-settingsd), the system's graphical layout. Measured in a
virtual machine: `kdos keymap de` from a Plasma session moved that session to `de` at once, and
`kdos keymap us` run afterwards as root set locale1, `/etc/keymap` and `/etc/xdg/kxkbrc` back to
`us` while the running session stayed on `de`. The next login takes the stored layout. To change
the layout of the session you are in, use System Settings → Keyboard.

### Meta+A walks through activities from an account's second login

KDOS offers no activity switcher (see
[the window model](../03-architecture/window-model.md)), and unbinds the switcher's Meta+Q. The
switcher's two walk actions, **Walk through activities** (Meta+A) and its reverse
(Meta+Shift+A), still take KDE's keys: plasmashell registers them when it first loads the
switcher, and an entry KDOS seeds for them is deleted by Plasma's one-time
`plasma6.0-remove-old-shortcuts` update at the account's first login. Measured in a virtual
machine: neither key is bound in the first session; from the next plasmashell start both are,
and the key card lists them under Desktops. With one activity, the walk only shows the switcher
while Meta is held. Either key can be cleared in System Settings → Shortcuts → plasmashell;
whether that holds across later logins has not been measured.

### Plasma Keyboard's Enter does not unlock the lock screen

With Plasma Keyboard chosen as the on-screen keyboard (System Settings → Keyboard → Virtual
Keyboard), the lock screen shows its **Virtual Keyboard** button, and a password typed on the
on-screen keyboard reaches the password field. The on-screen keyboard's Enter key then left the
screen locked in two tries of two, and the arrow button beside the field unlocked it in one of
two. A physical Enter key unlocked it. A password typed on the physical keyboard, then Enter or the
arrow, unlocked it in five tries of five.

fcitx5, the default input method, draws no keyboard, so its lock screen has no **Virtual
Keyboard** button and is not affected.

Whether the on-screen Enter reaches an ordinary text field, and whether the typed text is still
held uncommitted when it is pressed, has not been measured, so the cause is not known. KDOS
changes neither Plasma Keyboard nor the screen locker. See
[On the lock screen and the login screen](../02-user-guide/accessibility.md#on-the-lock-screen-and-the-login-screen).

### Info Center has no X Server and no GLX page

Those two pages show what `xdpyinfo` and `glxinfo` print, and neither program ships: there is no X
server outside Xwayland, and `mesa-demos` is built without X11.

### KSystemLog's kernel tab is empty

The kernel tab shows what `dmesg` prints. `dmesg` is restricted to root, while KSystemLog runs as
you. Running KSystemLog as root is not a way round it: a root graphical program reaches no display
on the Wayland session, where `kdesu` loses the session's runtime directory.

The kernel's lines are in the system tab too, which reads `/var/log/messages`. That file,
`/var/log/kern.log` and `/var/log/auth.log` are readable by the `wheel` group, so an
administrator's KSystemLog shows them and an account outside `wheel` sees only the cron tab.

`sudo dmesg` prints the ring buffer, the kernel's own store of its recent messages.

### The Help Center cannot search manual pages

Its search asks `whatis` for the pages matching a word. mandoc's `whatis -w` prints file names
instead of matching them, so a manual-page search finds nothing.

### Kup keeps no versioned backups with `bup`

Kup's `bup` backup type needs `bup`, which is not a port. `par2`, the other program it runs,
comes from `par2cmdline-turbo`. Kup's `rsync` type and the `restic` type KDOS adds are built, and
`kdos backup run` can share a restic repository with it.

### There is no Colour Management page and no colour-management daemon

colord and KDE Gear's colord-kde are not ports. As a result:

- System Settings has no Colour Management page and no ICC profile importer.
- No device is assigned a profile through colord: `cupsd` registers no printer queue with one,
  and a scanner or printer has no colour profile beyond the driver's own.

Under Wayland colord would list no display either, since colord-kde's output mapper is X11-only. A
display's ICC profile is chosen in System Settings → Display Configuration, and KWin applies it
without colord.

## Applications and boxes

These gaps are in the applications and in the services they rely on. Some applications are
compiled by this repository and installed on the host, the system itself. Others run in a
[box](glossary.md#box), a container that one application, or one working environment, runs in.

### A running GTK 4 or libadwaita program takes a new accent only at its next start

`kdos theme` applies a KDOS global theme. Plasma tells every running KDE program, which repaints.
GTK programs follow through kde-gtk-config's [kded](glossary.md#kded) module, which rewrites the
GTK settings, the GSettings keys and the `colors.css` files GTK and libadwaita read. What a
running GTK program does next depends on its GTK version:

- A running GTK 3 program repaints at once: the module serves `org.gtk.Settings`, which loads
  `colorreload-gtk-module` into it.
- GTK 4 has no such module and re-reads `~/.config/gtk-4.0/gtk.css` only when the dark or light
  preference changes.

An accent switch that keeps the preference therefore leaves a running GTK 4 or libadwaita program
in the accent it started with. A switch between dark and light does reload it, but the portal
announces the preference before the module writes the new `colors.css`, so the program reloads the
colours of the switch before. For example, gnome-mines started in `amber` stays amber through
`perfect`, turns `perfect`'s blue on the switch to `paper`, and `paper`'s light colours on the
switch back to `bone`.

Each takes the right accent when it next starts. A Qt 5 program reads its qt5ct palette when it
starts.

### Boxes are measured by their processes, and their limits hold only in a login the user owns

A cgroup is the kernel's way of grouping processes so that they can be counted and limited
together. elogind runs each login in `/sys/fs/cgroup/<session>`. For a login of the user's, which
is the graphical session and the session turnstile runs the user's services in, the user owns
that directory, its `cgroup.procs`, and the `session` and `delegated` cgroups inside it, each with
the `cpu`, `memory` and `pids` controllers. A login of root's, such as `su -` from root's console,
is root's, and an ssh login or a cron job has no elogind session at all.

Where a box's processes sit depends on where it starts:

- A pack box created in a login the user owns runs in its scope,
  `<session>/delegated/app-kdos-<box>-<n>.scope`, which `kdos-appbox` names when it creates the
  box.
- Any other box started in a login the user owns runs in a cgroup that `crun` makes beside the
  login's `session` cgroup and names by the container's ID. A store box, the box every catalogue
  and Debian install makes, never has a scope: its writes are inside its container, and a
  container whose cgroup parent went with an ended login could never start again.
- A box started anywhere else sits in its caller's cgroup.

In either cgroup of its own, the kernel holds a box to its profile's `memory`, `cpus` and `pids`,
and `kdos-box profile` names which of the two holds it. System Monitor's KDOS page reads a box's
limit only from a scope.

The privacy lamps, `kdos hey` and System Monitor's KDOS page find a box's processes by the
`KDOS_BOX` in their environment, in a mount namespace other than the host's, and read a pack box's
scope where it has one. `kdos hey` and the privacy lamps also give a Chromium or Electron process,
whose environment `/proc` cannot show, the box of another process in its mount namespace. A
namespace is the kernel's way of giving a group of processes its own view of one part of the
system, here the mounted filesystems.

What that cannot give is a cgroup's accounting. The System Monitor figures of a box with no scope
are the sums of its running processes, so:

- Its memory is their proportional set size with no page cache.
- The CPU time of a process that has exited leaves the sum (that sample shows no rate).
- Its `memoryLimit` sensor reads 0.
- Its `kdos-boxinit`, the box's init and the one that stays as the parent of each application
  it started, runs as a user-namespace root the session's user does not own, and is not counted.

A pack box's scope stays in the login that created it, because the user may move a process only
between two cgroups whose common ancestor's `cgroup.procs` the user may write, and two logins share
no ancestor below the root, which is root's. A start of a stopped pack box from another login, or
after the login that created it has ended, therefore makes the box again in the login the start
comes from, over the same packs. A pack box keeps nothing in its container, so nothing is lost;
a box stopped and started in turn from two logins is made again at each start, which costs a
compose and a `podman create`. The old container's scope is removed with it once no process is
left in it, and an ephemeral box's scope goes when its keeper ends. A running, stopping or paused box is never made again, so the box
moves to another login only once it has stopped. The
remove and the new create run under `$XDG_RUNTIME_DIR/kdos-appbox.create.lock`, held through the
`podman start`, so two logins starting one box at once start it once.

A login whose cgroup is root's cannot hold a scope: an `ssh` login or a cron job with no elogind
session, or `su - <user>` from root's console. From one of those:

- A stopped pack box with another login's scope and a `memory`, `cpus` or `pids` limit is not
  started and not removed. Its container would not start there, because `crun` refuses a limit
  without a cgroup, and the start fails with "start it from the login session that made it".
- A box with no limit is made again under podman's default and runs in its caller's cgroup.
- A stopped pack box made that way, with no scope, gets one back the next time it is started
  from a login that can hold one. Until then System Monitor's KDOS page reads no limit for it, and
  its processes carry no `app-kdos-<box>` scope for the portal to take its app id from.

A launch into a running box from another login of the same account runs outside the box's
cgroup, for the same reason. The graphical session is one login, and each of these is another: a
console login on `tty2`, an ssh login, a cron job, `su -` from root's console, and the session turnstile runs the
user's services in, where every program the session bus starts lives. `crun`'s
`exec-outside-cgroup.patch` leaves such a launch in the cgroup it came from. It runs in the box
and sees the box's files, but the box's limits do not hold it, and `podman stop` refuses the box
while it runs with `has active exec sessions`.
[`kdos-box stop <name>`](../04-programs/kdos-appbox.md#how-stop-ends-a-box) ends it with the box.

A box whose container records a limit starts only from a login whose cgroup belongs to the user,
which is the graphical session or the session of the user's services. `crun` makes a cgroup for a
container that carries a `memory`, `cpus` or `pids` limit, and in a cgroup that root owns it refuses the start with `crun: cannot set
limits without cgroups: create /sys/fs/cgroup/<session>/<id>: Permission denied`. `su - kdos`
from root's console login is in root's cgroup. A profile that sets one of the three keys makes
such a box, and so does every store box made by KDOS v0.2: its container records the unset `pids`
as an explicit limit of `-1`, which `crun` treats as a limit, where a box made now records no
limit. Start such a box from the Plasma session, where it starts with its writes intact.
[`kdos-box remove <name>`](../04-programs/kdos-appbox.md#what-remove-keeps-and-deletes) and the
next launch make it again with no limit, but a store box keeps its writes inside its container,
and they go with it.

### A PulseAudio or portal capture in a box is named by the pid it claims

PipeWire knows a client's process from its socket only when the program opened its own connection.
A program that records through the PulseAudio interface reaches PipeWire through `pipewire-pulse`,
so the PipeWire server knows only `pipewire-pulse`'s pid. A camera or screen capture that the
desktop portal opened, with `xdg-desktop-portal` handing the connection to the program, carries the
portal's pid. In both, and where the pid the socket gave names a process that cannot be inspected,
the program's own pid is the one it gives itself, which in a box with a PID namespace of its own is
its pid inside the box. The privacy lamps and the release sweep's `pw` column translate it back to a
host process by the last field of each process's `NSpid` line and the binary the program names. Two
processes that match, such as the same program at the same in-box pid in two boxes, or none, leave
the capture listed with no box (see
[kdos privacy: Who is named](../04-programs/kdos-command.md#kdos-privacy)). A program can give any
pid and binary it likes, so the box named for such a capture is the program's word. Only a client
that opened its own connection is named by the kernel.

### A GTK 4.18 program outside a box crashes as it opens its display

KWin offers `zwp_linux_dmabuf_v1`, the Wayland interface through which a program hands it a picture
already on the graphics card, at version 6 to every client that does not carry a box's
security-context tag. At version 6 KWin does not send the `main_device` event. GTK 4.18, the version
Debian 13 and the GNOME 48 runtime ship, binds the version KWin advertises although it implements
version 5, and without that event it dereferences a null pointer at the end of the first feedback
tranche. The program dies on SIGSEGV, the signal the kernel sends a program that touches memory it
may not, before it opens a window, on any graphics card and on the software renderer alike.

A box is not affected. KWin offers a tagged client version 5
([What a box may bind](../04-programs/kwin.md#what-a-box-may-bind)), so the catalogue's GTK 4 and
libadwaita applications, which the `rt-gtk` [runtime](glossary.md#runtime) gives Debian 13's GTK
4.18, open normally. The host's own GTK 4.24 binds at most the version it implements, as does GTK
4.20 and later anywhere. What still crashes is a GTK 4.18 program that reaches KWin untagged:

- **Every GTK 4 and libadwaita application `kdos-fetch-app` installs into its default box.** A
  distrobox is not a KDOS box. It reaches KWin through the session's own Wayland socket, untagged,
  and `kdos-debian` is made from `debian:stable`, which ships GTK 4.18. `kdos-fetch-app
  gnome-mines` installs and exports the game, and its launcher then exits on SIGSEGV in
  `libgtk-4.so.1` without a window.
- An AppImage or another download that bundles GTK 4.18, run on the host.

The workaround measured for the distrobox is to start the program on Xwayland, the X server KWin
runs, where GTK does not use the interface at all:

```sh
distrobox-enter -n kdos-debian -- env GDK_BACKEND=x11 gnome-mines
```

The exported launcher in `~/.local/share/applications` takes the same change: put `env
GDK_BACKEND=x11` after the `--` of its `Exec` line. The program then draws as an X client. The
catalogue's own GTK 4 applications (`kdos app install`) run in tagged boxes and need none of this.

### A boxed Qt 5 program draws Qt's light palette

A catalogue application built with Qt 5 opens in Qt's built-in light palette under every colour
scheme, dark ones included, unless it applies the KDE colour scheme itself. That holds on the
`rt-qt` [runtime](glossary.md#runtime), and on `rt-kde`, where each Qt 5 application's own `env`
row sets `rt-qt`'s pair again. The pair is the `gtk3` platform theme and the Fusion style. A Qt 6
program takes its palette from that platform theme and follows the scheme. Qt 5's `gtk3` platform
theme gives no palette, so Fusion draws its own light one.

Under a dark scheme, the store lane of `testing/appsweep.sh` measured:

- light windows from ColMap, Luminance HDR, PulseView, Scribus and heaptrack, all Qt 5;
- a dark window from NanoVNA-Saver, a Qt 6 program through PySide6. ParaView and Vorta drew dark
  too; which Qt each links was not checked;
- a dark window from Okteta, a Qt 5 program of KDE Frameworks 5 that applies the KDE colour scheme
  itself. heaptrack is a Frameworks 5 program too, and does not.

The host's own Qt 5 programs are themed through qt5ct (see
[Applications outside KDE](../03-architecture/design-language.md#applications-outside-kde)). No
runtime of the catalogue carries qt5ct. The platform theme is an environment variable that a
runtime sets for every program on it, Qt 5 and Qt 6 alike; an application's own `env` row can set
it again for that application alone.

### A running boxed GTK program takes a new accent only at its next start

A boxed GTK program is given its theme as `GTK_THEME` when it starts. With the variable set, GTK
follows no later change of theme or of the dark preference, whatever theme name the settings
portal announces. Its colours are the `colors.css` it read at start.

`colorreload-gtk-module`, which repaints a running GTK 3 program on the host, does not help in a
box. It is not in any box's runtime, and a boxed GTK 3 program does not look for it. GDK on
Wayland answers `gtk-modules` itself from `org.gtk.Settings`, above the line kde-gtk-config writes
to `~/.config/gtk-3.0/settings.ini`. The box's bus proxy does not pass that service, so the answer
is empty. The program runs without that module and `window-decorations-gtk-module`, and prints
nothing about either.

An accent switch, or a switch between dark and light, therefore reaches a boxed GTK program when
it next starts.

### A box can be granted only the nine named groups of Wayland globals

A Wayland global is a service the compositor offers to the programs connected to it. KWin refuses
a sandboxed client the desktop-wide ones: window management, fake input, screencasting, the
clipboard at any time, layer-shell panels, output management, DPMS, the Plasma shell's placement
and the input-method globals.

A box's profile may hand back any of them with its `grant =` line in
`~/.config/kdos/boxes/<name>.conf`. The names are `window-list`, `fake-input`, `screencast`,
`data-control`, `layer-shell`, `output-management`, `dpms`, `plasma-shell` and `input-method`,
each mapping onto its global. `secrets` is the tenth name, and reaches the bus rather than KWin.

Any other global cannot be granted to a box, whatever its profile says, and a grant cannot be
narrower than its row. A running client keeps what it bound. See
[KWin](../04-programs/kwin.md#what-a-box-may-bind) and
[The security model](../03-architecture/security-model.md#what-is-not-protected) for what a grant
costs.

### A boxed application is given your location without being asked

The portal front end asks before sharing location only with an application in a sandbox it
recognises (Flatpak, Snap or Linyaps). A KDOS box is none of them, so it counts as an unsandboxed
host program. GeoClue, the location service, runs with no consent agent and an empty whitelist,
and answers any client on the system bus. See
[The session](../03-architecture/session.md#access-and-what-it-unlocks).

### Host applications and boxes reach the portals unidentified

A [portal](glossary.md#portal) dialog cannot say which application is asking.

**Why.** The portal front end names a caller from an `app-<launcher>-<id>-<n>.scope` cgroup, and
no caller is in one:

- An application Plasma starts runs in the login's own cgroup, because KIO places a child in a
  scope only through a systemd user manager.
- A store box has no scope, and neither has a pack box created outside a login the user owns.
  Their calls come from the login's cgroup or one named by the container's ID.

A pack box created in a login the user owns is the exception: its proxy is moved into a leaf
under the box's `app-kdos-<box>-<n>.scope`, and the portal reads the box's name from that.

**What you see.** Every other caller has the empty application id. KDE's ScreenCast, RemoteDesktop,
Camera and Screenshot dialogs ask on behalf of "an unidentifiable application", with "without
asking next time" ticked. An answer remembered there applies to every host application and every
box without a scope.

Nothing on the desktop shows or changes a stored answer. Each portal's answers are a file under
`~/.local/share/flatpak/db/`, and deleting that file makes it ask again.

A box without a scope also leaves System Monitor only its processes to measure (see
[Boxes are measured by their processes, and their limits hold only in a login the user
owns](#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)). See
[The session](../03-architecture/session.md#portals) and
[Containers](../03-architecture/security-model.md#containers).

### A catalogue change reaches an installed application only when it is updated

The application catalogue (see [kdos-appbox](../04-programs/kdos-appbox.md#the-catalogue-file)) is
a list of rows, each naming an image and the packages it adds. An installed application is a built
image, so editing its row changes nothing a running system can see until `kdos app update <id>`
builds it again.

Each image carries its row's digest, a fingerprint computed from the row's text, so a changed row is
seen: `kdos app list` shows the application's state as `update`, and Discover offers the update.
Nothing builds it on its own, and nothing notifies.

Some downloads follow their publisher's newest release:

- every `deb github` row, VSCodium's, Heroic's and Lutris's among them;
- every `deb url` and `bin` row with no `sha256`, Steam's among them;
- every `repo` row.

Such a download is the same row text from one release to the next, so no digest shows that a newer
release exists. `kdos app update <id>` fetches it again whenever it is run.

An application that updates itself (Telegram, Tor Browser, the JetBrains Toolbox, Steam's client)
does so inside its box, and `kdos app update` replaces that with a fresh download. A Debian-lane
`deb.<package>` box is updated from the command line only: Discover's Debian lane shows no update
for it.

### A boxed game draws through the box's Mesa, in a sandbox that cannot mount its own /proc

Two things limit a game in a box.

**Graphics.** The `gaming` group's launchers reach the graphics card through `rt-gaming`'s own
Mesa, from trixie-backports. None of the host's graphics libraries is in a box, so a game in a box
drives the card only as far as that Mesa does.

**Nested sandboxes.** Steam's games run in Valve's container runtime, pressure-vessel, nested
inside the rootless box. A sandbox nested there gets a user namespace of its own and can bind the
box's `/proc`. It cannot mount a new `/proc` for a process namespace of its own, because podman
masks parts of the box's `/proc`. In a box, bubblewrap's `--bind /proc /proc` runs and
`--unshare-pid --proc /proc` is refused with `Can't mount proc`. A game whose runtime asks for a
process namespace of its own fails at that step.

### A boxed Chromium or Electron tray icon shows only from a box's tray pids

Chromium's tray icon, and so every Electron application's, registers under the bus name
`org.freedesktop.StatusNotifierItem-<pid>-<n>`, which holds its own pid, and the box's bus proxy
owns only names spelled out in full. A box with a pid namespace of its own starts each application
at one of its four *tray pids*, whose names its proxy may own (see
[The tray pids](../04-programs/kdos-appbox.md#the-tray-pids)). Such an icon does not show in these
cases:

- **A box that shares the host's pid namespace:** a development box, which shares it by default,
  and a pack or store box whose profile says `processes = shared`. Its application starts wherever
  the session's count of processes stands.
- **Every tray pid taken:** four applications running at once in one box hold all four, and a
  fifth starts at an ordinary pid. A thread or process of the box that the namespace's count of
  pids happened to place on a tray pid holds it the same way. The launch prints that the icon may
  not show.
- **A fifth icon in one process**, or an icon made by a process other than the one the launch
  starts, such as an application a script starts without `exec`.
- **Two boxes whose names hash to the same first tray pid** and that both show a pid-named icon at
  once: the box that registers second is refused its name on the session bus. Any two boxes share
  their tray pids with a chance of one in 7936.

A tray icon registered under its connection's own unique name shows from any box: Qt 6's
`QSystemTrayIcon`'s does, measured with Vorta, and libayatana-appindicator's, measured with
LocalSend. LocalSend's item is drawn blank in the panel, though its menu works; why is not
measured.

### A live session cannot create a persistent box

In a live session, the one you get by booting the [medium](glossary.md#medium) without
installing, the home directory is on the boot overlay. The kernel refuses to stack a box's
writable layer on an overlay. When `kdos-packd` composes a box there, the layer falls back to a
tmpfs, a filesystem held in memory, under `/run/user/<uid>/kdos/boxes/`. Whatever a box writes
outside the shared home directory therefore ends with the session. `kdos doctor` lists this as a
skip, with a line saying the home directory is on overlayfs, not as a warning or a failure.

`kdos-box create <name> base=pack:<id>` asks podman for a container on top of that composition.
When podman refuses on a live session, the command says that a persistent box needs an installed
system and takes the composition down. It leaves the profile it wrote, which
`kdos-box remove <name>` deletes.

### A live session cannot build VSCodium or another large boxed application

A boxed application's first install builds the catalogue's base image, its runtime and the
application in the container store under the home directory. On a live session that store is on
the boot overlay, which holds half the machine's memory: 2 GB on a 4 GB machine.

The store's room check counts each unbuilt row twice. It refuses the install before anything
downloads when the overlay cannot hold it, which VSCodium (about 1.2 GB built, over a 550 MB base)
exceeds on any machine under 8 GB.

Install the system, or give the live medium a persistent store first
([`kdos persist create`](../04-programs/kdos-command.md#kdos-persist)).

### A box's snapshot does not keep the directories it replaced

`kdos-box snapshot`, `kdos-box rollback` and `kdos-box clone` copy a pack box's writable layer
inside the box's user namespace, where the files its root wrote can be read. The marker overlayfs
puts on a directory the box deleted and made again, which hides the packs' files under it, is a
`trusted.*` attribute that no user namespace can read or write. The copy therefore carries that
directory as an ordinary one, and after a rollback, or in the clone, the packs' files under it
show through beside the box's own. Deleted files keep their markers, which are plain device files,
and stay deleted. Nothing else in the layer depends on such an attribute: `kdos-packd` mounts a
box with overlayfs's `index` and `metacopy` off and `redirect_dir` only followed, so a changed
mode or owner and a renamed directory are whole copies in the layer.

### Logging out with a boxed window open can wait out Plasma's timeout

Once, logging out with PDF Arranger's boxed window open stopped at Plasma's notice that a program
did not close and that the logout would go ahead in two minutes; the logout then finished. Whether
the boxed program is not asked to close or does not answer has not been determined. Closing boxed
windows before logging out avoids the wait.

### Boxed applications installed in the live session reach the disk only under the name `kdos`

The installer's **Install the alien app library** copies the boxed applications a live session
installed only when the account keeps the live account's name, `kdos`. Every box in the store was
made for `/home/kdos`: bound at that path, with that home and user given it when it was created.
Podman also records the store's paths in its database and refuses to open a store whose paths are
not the home it is opened from. Under any other name the store therefore stays on the medium, and
the installer's Summary says `left out: the account is not kdos`; an OEM install, which makes no
account, leaves it out as well (`left out: OEM, no account yet`). Install the applications again
after the first login. Moving a store to a renamed home would mean rewriting Podman's database and
recreating every container, which nothing does.

### A boxed X11 window finds its launcher only when its class is known

A boxed program that has no Wayland path draws through Xwayland, so its window carries no box tag.
The Task Manager matches such a window to its launcher by its `WM_CLASS`, the class name an X11
window carries, against the launcher's `StartupWMClass`.

`kdos-appbox genlaunchers` writes the class from its `WMCLASS` table (ImageJ, Jmol, PyMOL, Surf),
or else upstream's own `StartupWMClass`, or else the launcher id. A Java, Tk or Xt program that is
in neither source gets a generic icon, and its pin never lights. It has no box colour either; see
[Xwayland](../../kfs/16-wiki/xwayland-and-x11-apps.md).

### A catalogue application's size is apt's, not its built layer's

The size recorded for a catalogue application can be smaller than what it takes on disk once
built.

The `meta` bytes of `app` and `data` rows come from `testing/catsizes.py`, which sums each
package's `Installed-Size` at the catalogue's snapshot. That sum leaves out what maintainer scripts
write when a box is built (byte-compiled Python, a JVM's class archive, caches the layer copies up
whole). A built layer can therefore be up to twice the figure, a Java or Python application's most
of all. The store's room check adds 128 MiB per row to make up for it.

Two kinds of row have a figure that is off for a reason of their own:

- A row whose package comes from its publisher (a `deb` or `repo` row, 23 of them) follows the
  publisher's newest release. Its figure is right only for the release that was measured until
  the script is run again.
- Discord's package is a launcher that downloads the client into the home directory at its first
  start, so its figure leaves the client out altogether.

### Launching a boxed program from Discover says nothing when it exits at once

Discover starts a boxed application through KIO's launcher job, which ends as soon as the program
has started. A program that exits straight away opens no window and leaves no message.

To see why the program stopped, run its launcher's command in a terminal:
`kdos-appbox -b <box> run <program>`.

### A data row installed with `kdos app install` without its pack reaches no program

A data row of the catalogue is a dataset that a program uses, such as KiCad's 3D models or
Tesseract's languages. `kdos-appbox install data.<id>` builds the row into an image, and nothing
grafts it. The data arrives only through a [data pack](glossary.md#data-pack), which kdos-packd
[grafts](glossary.md#graft), that is, places where the program looks.

Discover offers a data row only while its pack is in the pack store or on the medium. To get the
data, export the row as a pack and import it (`kdos-appbox export`, then `kdos-appbox import`).

### A Tesseract language pack exported under v0.2 reaches boxes and not the host's `tesseract`

A data pack carries its graft rows in its own signed metadata, and kdos-packd lands what the pack
says, at its import and again at every start of a root that lacks the links. The
`data.tesseract-langs` pack that v0.2 exported grafts its whole language directory to
`/usr/share/tesseract-ocr/5/tessdata`. The host's `tesseract` reads `/usr/share/tessdata`, so on a
machine that imported that pack, `tesseract --list-langs` lists only `eng` and `osd`, under v0.2
and after the update alike. A box still reads all seven languages, through the pack's `boxgraft`
row.

A pack exported from 0.3's catalogue links each language file into `/usr/share/tessdata`. Build
the row, export it again and import the result, which supersedes the v0.2 pack:

```sh
kdos-appbox install data.tesseract-langs
kdos-appbox export tesseract.ktar data.tesseract-langs
kdos-appbox import tesseract.ktar
```

### Discover cannot tell a cancelled password from a refused account

Discover runs an install through pkexec, which asks polkit, the service that decides who may
change the system. pkexec ends with the same 127 and "Not authorized" line when KDE's polkit agent
is cancelled and when polkit refuses the account outright. Discover ends both installs Cancelled
and shows one passive message naming both causes.

If no password dialog appeared, the account is not allowed to change the system: an administrator
must be in the `wheel` group.

### The *Containers* menu entries have not been opened on a built image

`podman-tui` and `lazydocker` are terminal programs for managing containers, and
`kdos-podman-api` starts `podman system service` for them. What is measured is its start, lock and
idle-restart logic against a stand-in engine, not either tool connecting to a real service.

Pods and `--init` rely on `catatonit`, which is measured to build statically and run a command,
not to start a pod.

### The applications from their publishers have been opened, not used

The catalogue has 31 rows whose package comes from its publisher: twelve `deb`, eleven `repo`
and eight `bin` rows, fourteen of them proprietary. Each one's source is checked from a
development host by `testing/catcheck.py`. Each `github` row's pattern matches an asset of a
current release, each URL returns its file, each `repo` row's repository serves its release file,
and its key file holds every fingerprint the row pins.

Each of the 31 has also been installed with `kdos app install` and started with `kdos app launch`
by the store lane of `testing/appsweep.sh`, on a virtual machine. That machine renders in
software (llvmpipe) and logs in automatically, so it has no wallet: the first Secret Service
request opens ksecretd's wizard to create a wallet named "Default keyring". What each one did:

| Row | Kind | In its box |
|---|---|---|
| 1Password | `repo` | Draws its welcome window |
| Anki | `bin` | Draws its language chooser |
| Bitwarden | `deb` | Draws its log-in window |
| Brave | `repo` | Draws its welcome page, in its own colours, with no bar about an unsupported argument |
| Bruno | `deb` | Maps no window within 45 seconds, with or without its `--disable-gpu` and `--password-store` arguments. The cause is not found |
| Discord | `deb` | Draws its log-in window |
| Microsoft Edge | `repo` | Draws its first-run page, in its own colours |
| Element | `repo` | Maps no window within 120 seconds, in three boots. It logs "Opening main window" and puts its icon in the system tray, and no wallet dialog opens; its log carries Chromium's `drmGetDeviceFromDevId() returned an error`, which programs that do map also log. The cause is not found. Started with `--password-store=basic`, it opens on "System unsupported" |
| Google Chrome | `repo` | Draws Google's additional terms of service, a window with no app id |
| Heroic | `deb` | Draws its library |
| JetBrains Toolbox | `bin` | Draws its welcome window |
| Joplin | `deb` | Draws its notebook, started with no browser-engine arguments |
| LocalSend | `deb` | Draws its window |
| Logseq | `bin` | Maps no window on Wayland. Started with `--ozone-platform=x11`, it draws its window. The cause is not found |
| Lutris | `deb` | Draws its library |
| Obsidian | `deb` | Draws its vault chooser |
| Opera | `repo` | Draws its first-run page, in its own colours |
| Postman | `bin` | Draws its sign-in window |
| Prism Launcher | `bin` | Draws its first-run setup |
| Signal | `repo` | Maps no window: it waits for the Secret Service while the wallet asks to be created |
| Slack | `repo` | Maps no window while the wallet asks to be created. With the wizard cancelled, it draws its sign-in page |
| Spotify | `repo` | Draws its window |
| Steam | `deb` | Unpacks its client and starts its first download, with no window within 45 seconds |
| Sublime Text | `repo` | Draws its window |
| Telegram | `bin` | Draws its welcome window |
| Tor Browser | `bin` | Draws "Connect to Tor" |
| Vesktop | `deb` | Draws its setup window |
| Visual Studio Code | `repo` | Draws its editor |
| VSCodium | `deb` | Maps its window, and the wallet's dialog asking to be created opens over it |
| Zoom | `deb` | Draws its sign-in page, in its own colours |
| Zotero | `bin` | Draws its library |

No row has been used past its first window: nothing is signed in to, synced, downloaded or played.
No row has run on a graphics card. A login with a password, which opens the wallet as it starts,
is not measured, so whether Element, Signal and VSCodium then start without the wallet's dialog
is not shown.

The browser-engine arguments are measured in a box on a KDOS machine. Brave and Joplin start with
no sandbox flag. Brave's renderers, and Joplin's sandboxed zygote and one of its four renderers,
run in user and PID namespaces of their own: the namespace sandbox. A KDOS kernel or podman that
refused a box's user a nested user namespace would leave Chromium only its setuid helper, which is
not setuid in a box. That case is not measured.

Bitwarden's `releases/latest` is its command-line client, so its row takes the newest
`desktop-v` tag in the repository's release feed, `releases.atom`. The feed lists the 10 newest
releases of every product the repository ships (3 of 10 were `desktop-v` on 10 Dec 2026), and it
lists pre-releases too. When 10 command-line, web and browser releases follow the last desktop
one, the row stops with its `no release tagged desktop-v` sentence; a desktop pre-release, when
one is newest, is the one installed. When Bitwarden names its desktop asset other than
`oss-Bitwarden-<version>-amd64.deb`, the download fails.

### Three publishers' repository keys expire before July 2027

A `repo` row of the catalogue trusts its publisher's apt repository through the keys the row pins
(see [kdos-appbox](../04-programs/kdos-appbox.md#row-details)). On 15 Dec 2026, three of those
keys expire before 1 July 2027:

| Row | Key that signs the repository | Expires |
|---|---|---|
| Spotify | its only key, `E1096BCBFF6D418796DE78515384CE82BA52C83A` | 14 Feb 2027 |
| Element | the signing subkey `75741890063E5E9A46135D01C2850B265AC085BD`; the primary key the row pins runs to 2033 | 15 Mar 2027 |
| Opera | its primary key, `6C86BE214648376680CA957B11EE8C00B693A745`, made in May 2025 for two years | 19 May 2027 |

Until each date, every one of the three repositories' release files verifies under the check
Debian trixie's apt makes. The application already installed keeps running after the date. What
the date can break is the next `kdos app install` or `kdos app update` of the row, which fetches
the key again from the row's key URL:

- When the publisher extends the same key, or adds a new subkey under the primary key the row
  pins, the next build takes it, as Element's row would.
- When the publisher signs with a new key, the key that signs is not one the row pins. The build
  then stops, and the row needs the new fingerprint in a catalogue change of a point release. Spotify's key URL names the key, and Opera's key is replaced whole, so these
  two rows are the ones expected to need it.

What apt prints on the expired key has not been measured.

### A box is not a security boundary against you

A [box](glossary.md#box) limits what an application is offered by the *desktop*, not what it can
do to your data. By default it shares your home directory in full, the USB sticks and second
disks mounted under `/run/media` (those mounted after the box started included), your network,
`/dev`, `/sys` and `/tmp`. A pack box and a store box have a process namespace of their own, and a
development box shares your process table. A profile's `home = private` gives one box a home of its
own, and takes `/run/media` away from a pack box or a store box. A development box keeps
`/run/media` whatever its home, because distrobox binds it in at every start.

What a box sees of the session depends on its kind:

- A pack box and a store box each see a private runtime directory holding only their tagged
  Wayland socket, a filtered session bus and the audio sockets.
- Only a development box that distrobox creates over somebody else's image
  (`kdos-box create <name> base=image:<ref>`) shares the session's own runtime directory. It can
  reach the session bus and connect to KWin untagged through `wayland-1`, and
  `kdos-appbox status` marks it `tagged` rather than `confined`.

See [The security model](../03-architecture/security-model.md#what-is-not-protected).

### Eleven applications run on Qt 5, which has no 2026 security fixes

Qt 5.15.19 is the last Qt 5 the tree can build, and no public patch for a 2026 Qt 5 vulnerability
exists. Candle, GNU Radio, LibreCAD, LMMS, Mumble, QSSTV, Quassel, SMPlayer, DB Browser for
SQLite, VLC and WSJT-X still link it, because no release of any of them builds with Qt 6. Each
moves when one does. The reason for each is in [the ports catalogue](ports-catalogue.md#qt5).

Their TLS goes through QtNetwork, and Mumble's certificates and Quassel's channel encryption
through their own OpenSSL calls, to the OpenSSL 3.5 long-term release in the `openssl3` slot, which
does still receive fixes.

### A PyQt5 program that also uses Python's `ssl` or `hashlib` can crash

The cause is two versions of OpenSSL in one process. `python3-pyqt5`'s QtNetwork, QtQml, QtQuick,
QtQuickWidgets, QtMultimedia, QtMultimediaWidgets and QtWebSockets modules load `libQt5Network`,
which links OpenSSL 3. Python's own `_ssl` and `_hashlib` link OpenSSL 4.
[musl](glossary.md#musl)'s loader has one symbol namespace, so a process that loads both resolves
each library's calls into the other, and the first such call can fail or crash.

A PyQt5 program is affected only when it loads one of those seven modules and also imports `ssl`
or `hashlib`, directly or through a library. `from PyQt5 import Qt`, which GNU Radio's gr-qtgui
runs, loads all seven. A Python program that needs both uses PyQt6, whose Qt links OpenSSL 4.

### No KDE Matrix client is a port

NeoChat and Nheko are not ports. Both reach Matrix's end-to-end encryption through libolm, which
its maintainers have declared unsupported and which carries three advisories that will never be
fixed (CVE-2024-45191, CVE-2024-45192 and CVE-2024-45193). libQuotient, the library under NeoChat,
has no build without libolm, and its release on vodozemac, the maintained implementation, is still
a beta.

Three clients are available instead:

- Fractal is a native port (`sudo kdos update install fractal`), a GTK 4 program whose encryption is
  vodozemac. It has no voice or video calls.
- Element runs as a box app from its publisher's repository (`kdos app install app.element`).
- `iamb` is a terminal client whose encryption is vodozemac.

Itinerary is built without its action that shares a trip into a Matrix room, for the same reason.

### Copying from `iamb` or `atuin` has not been confirmed to reach the clipboard manager

Text you copy in either should appear in Klipper's history, and this has not been observed on a
built image. It is expected to work: both programs copy through the Wayland data-control protocol,
compiled into the binary itself, and KWin provides that protocol to programs that are not boxed.
If a copy from either goes missing, that is a bug worth reporting.

### KOrganizer opened after another PIM program shows its calendars unticked

Akonadi, the service that stores mail, contacts and calendars for the KDE PIM programs, makes the
default calendar and the birthdays calendar the first time any KDE PIM program starts it.
KOrganizer ticks a calendar that appears while it runs. It saves no choice for one that was
already there at its own first start, and shows it unticked.

So when Merkuro, KAddressBook or KMail is opened before KOrganizer, its first window lists
Personal Calendar and Birthdays unticked, and a new event is reported as created in a calendar
that is filtered out. Tick them in the calendar list once; KOrganizer keeps the choice.

No setting changes this, and the collection ids it would have to name are assigned only when
Akonadi runs.

### A video call has never been placed

`baresip` is the SIP phone here, and its interface is a terminal menu. The far end's picture goes
in an `sdl.so` window. Sending your own means enabling `v4l2.so`, which the generated
configuration leaves commented out because which camera to send is your choice.

The rig (the QEMU harness that boots a KDOS image and photographs it; see
[Testing](../05-developer/testing.md#the-qemu-rig)) has no second endpoint and no camera, so what
is measured is that the modules load.

GStreamer's `webrtcbin` is in the same state: it is built, with `libnice`'s `nicesrc` and
`nicesink` and `libsrtp`, and no pipeline has negotiated with a peer.

### `mbsync` has XOAUTH2 but not OAUTHBEARER, and no synchroniser has met a server

XOAUTH2 and OAUTHBEARER are two ways a mail program signs in with a token instead of a password.
`mbsync` copies a mail account into a local Maildir, a folder of mail files, and it gets its
sign-in mechanisms from `cyrus-sasl`. `cyrus-sasl` is the mechanism loader and ships no XOAUTH2 of
its own, so the mechanism comes from `cyrus-sasl-xoauth2` beside it, and that plugin implements
only the one.

A mail server offering only OAUTHBEARER therefore cannot be mirrored into a local Maildir, and
with it goes `notmuch`'s index and offline search for that account. `aerc` reads such an account
and `msmtp` sends through it. Measured on the image, `msmtp --version` reports
`Authentication library: built-in` and lists `oauthbearer` and `xoauth2`, and `aerc` carries
`imaps+oauthbearer`, `smtps+oauthbearer` and its own `xoauth2Client`.

Neither mail-and-calendar synchroniser has run against a server. The rig has no account, no
network and no IMAP or CalDAV server. What is measured of `mbsync` and `vdirsyncer` is that each
runs, reports its version, does nothing and exits cleanly with nothing configured. That a password
account synchronises is unproven here and can only be proven against a real account.

For XOAUTH2, what can be measured on the image is that `libxoauth2.so` is in `/usr/lib/sasl2` and
that `mbsync` links `libsasl2`. That a provider accepts the token `pizauth` mints cannot.

### The list of Windows shares on the network is whatever answered a broadcast

Samba here is built without winbind and without a domain controller, so there is no browse master
to ask. Dolphin's `smb:/` lists the machines that answered a NetBIOS broadcast, mDNS or a
WS-Discovery probe. A machine that is asleep, on another subnet, or behind a router that does not
forward broadcasts is missing from it. It can still be reached by typing `smb://host`.

GTK programs' `network://` view lists less: `gvfs` is built without its WS-Discovery (`wsdd`)
backend, because `wsdd` is not a port, so it lists only the hosts Avahi finds.

### `.local` names resolve only through NetworkManager's dnsmasq

A `<host>.local` name is how machines on one network find each other without a DNS server; the
protocol is mDNS, and Avahi is the service that speaks it. NSS is the plug-in mechanism through
which glibc, another C library, hands name lookups to a module. [musl](glossary.md#musl), the C
library KDOS uses, has no NSS, so no `nss-mdns` module can answer a `<host>.local` name for
`getaddrinfo()`, the C library's name-lookup call.

KDOS answers it in DNS instead. NetworkManager's dnsmasq, the resolver `/etc/resolv.conf` names,
forwards the `local` domain to [kdos-mdnsd](../04-programs/daemons.md#kdos-mdnsd), which asks
Avahi. So `ping`, `ssh`, `curl`, a browser and `getent hosts` resolve one.

A machine whose network is run by `30_network`'s dhcpcd instead of NetworkManager has a resolver
that knows nothing of `.local`. There a name is resolved in three ways:

- with `avahi-resolve-host-name -4 <host>.local`;
- by programs that ask Avahi themselves (Dolphin's `smb://` and `sftp://`);
- by libcups, whose lookup asks Avahi when the C library cannot, so printing still reaches a
  printer by its `.local` name.

Each lookup returns one address per family, the one Avahi resolved first, and only the address.
A host's IPv6 link-local address is not answered, because a DNS record cannot carry the interface
it belongs to. A name nothing answers takes three seconds to fail.
See [Avahi and mDNS](../../kfs/16-wiki/avahi-and-mdns.md#resolving-a-local-name).

### A job for a busy network printer waits in five-second steps

A printer that `cups-browsed` adds from the network is a local queue with an `implicitclass://`
device. `cups-browsed` runs with upstream's `LoadBalancing QueueOnClient`: a job is sent on only
while the printer reports itself idle.

When the job starts while the printer is still printing the one before it, the backend exits with
status 7 and CUPS starts it again. The job therefore reaches the printer up to five seconds after
the printer goes idle, and nothing is lost. With `cupsctl --debug-logging`,
`/var/log/cups/error_log` shows each wait as `No free destination host
found by cups-browsed, retrying in 5 sec.`

KDOS ships `/etc/cups/cups-browsed.conf` as upstream does. `LoadBalancing QueueOnServers` there
hands every job to the printer at once and lets the printer queue it, at the cost of losing jobs
still queued on a printer that leaves the network.

### An NFSv3 mount needs `-o nolock`

NFSv4 mounts and the v4-only server (`72_nfsd`) work. NFS version 3 is the gap: there is no
`rpcbind` port, so `rpc.statd` cannot register, and a `vers=3` mount that wants locking is
refused. Mounting with `-o nolock` works and keeps locks local to this machine.

### Kerberos is built and has never been given a ticket

Kerberos is a network sign-in system in which a server, the KDC, hands out tickets that prove who
you are. The client side is on the image: `kinit`, `cifs.upcall` and the `request-key` rule that
joins them, so a share can be mounted with `mount -t cifs -o sec=krb5`. There is no KDC here and
no realm to join, since the server half of krb5 is not installed. No share has been mounted with a
ticket on this image.

`cifs.idmap` is not built either: it needs winbind's client library.

### The graphical passphrase prompt has not been exercised

`pinentry` is the program `gpg` uses to ask for a passphrase. Here it is `pinentry-qt`, which
draws a Qt dialog when the request from `gpg` carries `WAYLAND_DISPLAY` or `DISPLAY`, and
otherwise asks in the terminal `GPG_TTY` names. A program started from a launcher should therefore
get the dialog. No signature or decryption has been made through it on this image, so neither the
dialog under KWin nor its placement over the window that asked has been seen.

### `rga` does not search `.htm` files

`rga` hands some file types to an adapter that turns them into text. Its `pandoc` adapter, which
reads `.docx`, `.odt`, `.epub`, `.fb2`, `.ipynb` and `.html` into text, claims `.htm` too and
passes the extension as the input format. pandoc has no reader named `htm`, so each such file is
reported as *Unknown input format 'htm'* and yields no match.

`rga --rga-adapters=-pandoc` drops the adapter, and the file is then searched as plain text. The
other formats, `.html` included, are searched through pandoc.

### Transcription has been read back from synthesised speech only

Transcription turns recorded speech into text, here with whisper.cpp's `whisper-cli` and a model
file. Neither is on the image: `sudo kdos update install whisper.cpp` brings the program, and
`sudo kdos update install whisper-model-base-en` or `kdos speech get` a model.

**What has been done.** On an installed machine with whisper.cpp, Piper and the `tiny.en-q5_1`
model, `kdos speech say` spoke *the quick brown fox jumps over the lazy dog* into a WAV file and
`kdos speech transcribe` wrote that sentence back, word for word, into the `.txt` beside it. A
second run wrote a new `.txt` and left the first. Dolphin's *Transcribe* runs the same
`kdos speech transcribe`.

**What has not.** No recording of a human voice, and no file through Dolphin's menu, has been
transcribed.

### Live transcription is a terminal program, not a desktop action

`whisper-stream` is part of the `whisper.cpp` package and transcribes a microphone, and nothing on
the desktop starts it. Dolphin's *Transcribe* runs `kdos speech transcribe` over a file you already
have. Both need a model, installed the same way.

### Calligra Sheets draws cell text black on a dark colour scheme

Calligra Sheets paints its grid in the colour scheme's view background, dark under every dark
accent, and draws the text of a cell that names no font colour in black, so that text is all but
invisible. The cell style's font colour reads as black when nothing sets it
(`Style::fontColor()` in `sheets/core/Style.cpp`), so the code that would fall back to the
scheme's text colour for an unset colour never runs. A colour a document does name, black
included, is drawn as named, on the same dark grid.

KDOS carries no patch for it. Pick a light accent with `kdos theme` while working in Sheets, or
open the file in LibreOffice Calc or Gnumeric instead.

### The native applications have been opened, not used

The browsers, office suites, editors, games and the rest of the graphical applications are recipes
under `ports/core`, named in the lists of the userland phases, `40_lang` to `44_apps`, each with
its sources pinned by hash.

**What has been done.** Every application with a row in Kickoff has been started from its desktop
entry on the ISO, the way Kickoff starts it. Nearly every one maps a window, on KWin's Wayland or,
for one with no Wayland path, through Xwayland. The few that map none are:

- terminal programs that exit without a terminal;
- tray or background programs with no window of their own;
- a handful that opened no window in that launch for a reason of their own.

**What has not.** Using them is not measured: opening a document, playing media, saving or
printing in any of them has not been done on an image. What is written here and in
[the ports catalogue](ports-catalogue.md) about how any of them behaves beyond starting therefore
describes its recipe. No harness in the tree repeats that launch, so it is not part of a check.

Their build times, measured on one machine, and the snapshot sizes that have not been measured are
under [Build times and snapshot sizes are measured for part of the
build only](#build-times-and-snapshot-sizes-are-measured-for-part-of-the-build-only).

### Discover cannot install a native group

Discover shows every group of `/ports/groups`, such as `office`, `graphics` and `internet`, as a
page under Groups with its ports and the same group's boxed applications. Only a group's boxed
half has a resource that installs it in one step, its set.

A native group is installed with `sudo kdos update install <group>`, on Welcome Center's Make It
Yours page or in the installer
([Native groups](../02-user-guide/applications.md#native-groups)). Discover installs each port
from its own page.

### A Debian application's summary can be in another language

Discover shows a Debian application's text in the session's language when the DEP-11 catalogue
has it, and otherwise the catalogue's untagged `C` text, which is not always English.

One example is MystiQ Video Converter. Its `C` summary in the trixie catalogue is "Convertir entre
formatos de archivos multimedia": its upstream desktop entry's untagged `Comment=` is Spanish, and
the catalogue has no English summary to prefer, though its description has one. Debian's
20.03.23-4 (sid and forky) replaces that desktop entry with an English one, so the summary turns
English when the `debian-dep11` port moves to a catalogue built from that package.

Guessing a summary's language, or keeping a table of corrected summaries, would be wrong for other
applications, so the backend shows the catalogue's text as it is.

### Krita's welcome page says "DEV BUILD"

The DEV BUILD label on Krita's welcome page, and the beta mark on its splash, are upstream's.
Krita counts every Qt 6 build as a development build, and no build switch removes the label. The
port is Krita's release.

### Five applications have no port

The reason differs for each:

- **Anki** needs a cargo and a yarn vendor bundle in one recipe, a musl build of a native rollup
  addon, and about seventeen Python ports that do not exist.
- **Ghidra** builds with Gradle, and Gradle's own build needs a Gradle seed and several hundred
  Maven artifacts that `ports/fetch` has no mode to bundle. Its decompiler is a port, as
  `rz-ghidra`, a plug-in of `rizin` and Cutter.
- **LanguageTool** pulls in well over a hundred Java libraries, each of which would have to be
  compiled from its sources, since upstream's prebuilt jars are not accepted.
- **Weasis** needs a Maven build and its own fork of OpenCV's Java binding, whose DICOM codecs have
  no public source. `dcmtk` is the DICOM toolkit on the host.
- **YAAC** ships 58 prebuilt jars, some carrying glibc native libraries, and they fit no class of
  [what is not built from source](../01-philosophy/why-kdos.md#what-is-not-built-from-source).

### Chromium checks no spelling and reaches no Google service

Chromium reads only its own `.bdic` dictionaries, which it downloads, so it cannot use the
Hunspell dictionaries on the host, and its spelling service is off by policy. It is configured
with no Google API keys, so sync, sign-in, Safe Browsing, translation and location services do
nothing.

### GoldenDict-ng ships with no dictionary

A fresh install of GoldenDict-ng finds nothing for any word. No port installs dictionary data, and
the `goldendict-ng` port starts a new profile with its online sources (dict.org, Wikipedia and
Wiktionary) turned off.

To give it something to search:

- Put StarDict, DSL, MDict, Babylon or ZIM files in `/usr/share/stardict/dic`, which a new
  profile already lists as a source. They are found at the next rescan.
- Add a folder anywhere else under *Edit > Dictionaries > Sources > Files*.
- Tick an online source in the same dialog.

### Quassel shows no link previews

The previews need Qt 5's WebEngine, which is not a port, so `quassel` is configured with
`WITH_WEBENGINE=OFF`.

### A Quassel core cannot sign users in through LDAP

`quasselcore` keeps its accounts in its own database only. Quassel is a Qt 5 program, so it links
OpenSSL 3 through QtNetwork, and `libldap` links OpenSSL 4. One process cannot load both, so
`quassel` is configured with `WITH_LDAP=OFF`. It returns when a Quassel release builds with Qt 6.

### An Android screen cannot be mirrored

`scrcpy`, the program that mirrors an Android screen, is not a port. Its device-side server is a
jar that cannot be built here, and shipping upstream's prebuilt one was declined. `adb` and
`fastboot` from `android-tools` are on the host.

### A phone driving the pointer or keyboard through KDE Connect has not been tried

KDE Connect's remote input, the phone as a touchpad and keyboard, asks the RemoteDesktop portal
for the input, which `xdg-desktop-portal-kde` serves on Plasma. No phone has been paired with an
image. That path, and the plugins that do not use the portal (notifications, the clipboard, file
transfer), are therefore built and unexercised.

### OBS Studio's virtual camera has not been used

The `v4l2loopback` module is built into the `linux` package, and OBS Studio offers its virtual
camera once `modinfo v4l2loopback` finds the module. Starting the camera loads the module through
`pkexec modprobe`, which asks for an administrator's password. Neither that step nor a program
reading the virtual camera has been tried on an image, and the module has not been loaded on Linux
7.3 here.

### The local model and translation programs ship without models or pages

- **`llama-server`** serves its OpenAI-compatible API and no web page. The page is a Svelte
  application that is either built with npm or downloaded, and the offline build does neither. A
  page placed in a directory is served with `--path`.
- **Translate Locally** ships no Bergamot language model. Its model list is fetched from the
  network only when asked, and a model downloaded elsewhere is imported from the disk.

### Hatari ships no TOS

Hatari, the Atari ST emulator, needs a TOS or EmuTOS image, an operating system for the Atari.
Building EmuTOS needs an m68k cross toolchain that is not a port, so the user supplies the image.

### Cantor has no Sage or Scilab backend

Cantor's Sage and Scilab backends are built and drive the program of that name, and neither is a
port. A worksheet offers them and cannot start one. Python, R, Octave, Maxima, Lua, Qalculate and
KAlgebra work.

### A game exported from Godot runs on musl only

The export templates the `godot` port carries are built here, so a game exported for Linux with
them runs on KDOS and on another musl system. It does not start on a distribution built on glibc.
Exporting for those, and for Windows, the web or Android, needs upstream's own templates, which
Godot's *Manage Export Templates* window downloads. The port is built without C# and without
AccessKit, so a screen reader reads nothing in the editor.

### Any program of the user at the desk can create a keyboard

KDE Connect, which is in the base, installs a udev rule that gives the user at the desk write
access to `/dev/uinput`, so that a tablet's pen can draw on this machine. Whatever runs as that user
can open the device as well, create a keyboard, and type into any window, a password prompt
included. Solaar's rules that press a key, click or scroll use the same access. To take it away,
and those two uses with it, mask the rule and restart:

```sh
sudo ln -s /dev/null /etc/udev/rules.d/40-kdeconnect-uinput.rules
```

### Qt Creator and KDevelop show no Qt documentation

No port installs Qt's or KDE's API documentation as `.qch` files: QDoc, which generates them, is
not built in `qt6-qttools`, and there is no `qt6-qtdoc` port. As a result:

- The Help mode of Qt Creator and the Qt documentation of KDevelop are empty.
- The examples Qt Creator's Welcome page lists come from that documentation, so none is listed.

A `.qch` file downloaded elsewhere is added in Qt Creator's
*Preferences > Help > Documentation*.

### Warzone 2100's campaign has no videos

The campaign briefing videos are upstream's separate `sequences.wz`, several hundred megabytes,
which the port does not ship. The game says on its Campaign screen that they are missing, and the
campaigns play without them. See the port's notes in *KDOS from Scratch*.

### SolveSpace takes no 3D mouse

`spacenavd` serves a 3D mouse to every `libspnav` client, FreeCAD and OpenSCAD among them.
`solvespace-qt` has no 3D-mouse support at all; upstream has it only in its GTK and Windows
interfaces.

### Audacity reports a recording error on a machine with no microphone

Audacity 4 starts monitoring the input when a project opens. On a machine with no capture device,
a desktop with no microphone or a virtual machine, PortAudio cannot open one. Audacity then shows
"Error opening recording device. Error code: -9997 Invalid sample rate" as a modal dialog each
time a project or an audio file opens.

Dismissing it is harmless: playback, editing and export work, and recording works once a capture
device is present. No build switch or system default turns the monitoring off.

### Every program speaks English

There is no non-English interface anywhere on the system. Every package is made without its
translations: message catalogs, Qt translations, translated KDE handbooks and translated manual
pages are removed as the package is built. Setting `LANG` or `LC_MESSAGES` to another language
therefore changes no program's text, because there is nothing for it to load.

KDE's catalogues go too, and four KDE Frameworks keep the English plural forms of their messages
only in a catalogue, so a few counts read "(s)" where an English plural belongs.

Text in any language can still be typed, shown and edited. The base's fonts draw Latin, Greek,
Cyrillic, Arabic, Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao, Khmer,
Myanmar and Ethiopic, and every keyboard layout ships. Chinese, Japanese and Korean are not on the
base ([below](#chinese-japanese-and-korean-text-needs-a-font-that-is-not-on-the-base)). The rule
is in [Writing ports](../05-developer/writing-ports.md#size-and-language-policy).

### A command-line program's dates follow seventeen regions, and its numbers none

System Settings → Region & Language offers every region Qt's locale data knows, and KDE programs
format dates, numbers and currency by it.

A program that formats through the C library instead, such as `date` or `ls -l`, reads musl's
locale:

- It names days and months in a region's language only for the seventeen regions musl-locales
  defines (`locale -a` lists them, `cs_CZ` to `sv_SE`), and in English for every other.
- musl writes every number and amount the C way, with a decimal point and no currency symbol,
  whatever `LC_NUMERIC` or `LC_MONETARY` says.

See [Language](../02-user-guide/administration.md#language).

### Chinese, Japanese and Korean text needs a font that is not on the base

The base image has no Chinese, Japanese or Korean face. Their text shows as boxes holding the
character's hex code, in documents, file names and web pages alike (the Chinese line of
`https://example.com` among them).

Two commands install the faces. Both need `sudo`, because they install packages on the system:

- `sudo kdos update install noto-cjk` installs the faces alone (Noto Sans CJK, one collection for
  all three). With them alone every Han character takes its Korean form, which is wrong for
  Chinese and Japanese text.
- `sudo kdos update install lang-zh`, `lang-ja` or `lang-ko` installs the faces with that
  language's fcitx5 input method and its glyph forms (`noto-cjk-prefer-zh`, `-ja` or `-ko` alone
  gives the forms without the input method); see
  [Input methods](../02-user-guide/administration.md#input-methods).

A program started afterwards draws the text. The base's fonts and what they cover are in
[Administration](../02-user-guide/administration.md#language).

### `texdoc` finds no manuals, and HTML and PDF manuals are not installed

**TeX manuals.** The manuals of the TeX packages are the `texlive-doc` port, which the image does
not carry, so `texdoc` has nothing local to open; read them on CTAN. Installing the package from
the [binhost](glossary.md#binhost) does not change that as the tree stands: the package-time prune
removes its PDF and HTML manuals, and it holds the examples and sources alone.

**Every other port.** Its HTML and PDF manuals are removed as its package is made, and its manual
pages and info pages ship instead.

**What stays.** HTML a program opens itself stays:

- mednafen's manual, which upstream writes only in HTML;
- R's help index;
- the manuals behind the Help menus of geany, gimagereader, texstudio, WSJT-X, Wireshark and
  hatari;
- the pages FreeCAD's and SMPlayer's About dialogs show;
- this book under `/usr/share/doc/kdos`.

## Hardware and platform

These gaps are about the machines KDOS runs on: the processor it is built for, the firmware that
starts it, the devices it drives and the virtual machines it has been tried in. Many entries are
features that are built but have never met the hardware they are for.

### x86-64 only

KDOS is built for 64-bit Intel and AMD processors and nothing else. There is no other build
target: the cross toolchain targets `x86_64-kdos-linux-musl`, and every later
[phase](glossary.md#phase) of the build builds with it. A cross toolchain is a compiler that runs
on one system and builds programs for another.

### Blender needs a processor with SSE4.2

Packages are built for the x86-64 baseline, which every 64-bit Intel and AMD processor has.
Blender is built at upstream's floor instead, `x86-64-v2`, which adds SSE4.2 and `POPCNT`.
Processors without them cannot run it: Intel's before Nehalem (2008), AMD's before Bulldozer
(2011), and the `qemu64` virtual processor QEMU gives a machine started without `-cpu`.
Blender's own start-up check of the processor is not built (`-DWITH_CPU_CHECK=OFF`), so on such a
machine it does not say why; no such machine has run it. translateLocally needs SSE4.1, for the
same reason (see [Writing ports](../05-developer/writing-ports.md#every-port)).

### Secure Boot is not supported

Secure Boot is a firmware feature that refuses to start a boot program unless it is signed with a
key the firmware trusts. KDOS's boot loader is Limine. Limine's EFI binary is unsigned and KDOS
enrols no keys, so a machine with Secure Boot enabled refuses to load it. The firmware rejects the
[medium](glossary.md#medium) itself, with a message such as `Access Denied`, `Secure Boot
Violation` or `Invalid signature`, and nothing of KDOS appears.

Turning Secure Boot off in firmware setup is the only way.

The installer has a `Secure Boot on` line. It is for a firmware that started KDOS anyway, past a
boot manager that skips verification such as Ventoy's secure-boot mode. There the installed
machine still does not start.

### The boot menu is small on a 4K screen

The Limine menu draws Limine's 8x16 font doubled in height only (`term_font_scale: 1x2`; see
[the menu's look](../03-architecture/boot-and-init.md#the-margin-ceiling)), and names no
`interface_resolution`, so Limine picks the graphics mode itself. Where it comes up in a true
3840x2160 mode, each character is 8 pixels wide and 32 tall, about 1.5% of the screen's height,
and the menu is a small, narrow block in the middle of the screen.

That was measured with the ISO's own Limine files on a test EFI partition with
`interface_resolution: 3840x2160` added, in a virtual machine. The virtual machine's firmware
(OVMF) hands over 1280x800 whatever the screen, so neither the shipped menu on a 4K screen nor a
physical 4K firmware has been photographed.

### 32-bit UEFI is built and has never been booted

Some machines have a 64-bit processor but 32-bit UEFI firmware, and need a 32-bit boot program,
`BOOTIA32.EFI`. KDOS puts that file in three places:

- on the ISO's [EFI system partition](glossary.md#esp) tree;
- on an installed machine's;
- in the El Torito UEFI record, the part of a disc image that firmware boots from.

The installer also writes a firmware boot entry naming it where
`/sys/firmware/efi/fw_platform_size` says 32.

The machine that needs it is an early Atom tablet, and nothing here has one. What is verified is
that the binary is built and placed. BIOS and 64-bit UEFI are the two that have been booted.

### Hibernation needs a disk swap as large as memory

Hibernation saves the contents of memory to disk and powers the machine off, so a session survives
without power. KDOS offers it only where the next start can wake the session; everywhere else
Sleep, which keeps memory powered, is the only choice, and no Hibernate button is shown.

- **The installer's default swap is too small for most machines.** It is 4096 MiB, and the swap must
  hold all of memory. Choose a larger swap on the Disk page when you install. An installed
  machine's swap volume is not enlarged by any KDOS tool.
- **A machine updated in place from a release without hibernation is offered none** until its
  initramfs is renewed, which an update that writes a whole slot does.
- **Not offered** with software RAID, an LVM RAID or mirror volume, thin pool, cache or snapshot, or
  a virtio-gpu display.
- **Suspend-then-hibernate and hybrid sleep are off.** The first needs the machine to wake itself by
  the clock, which has been measured on no machine.
- **No waking has been tried on a physical machine.** It has been tested in QEMU only.
- **Another system started in between is not noticed.** One that writes to KDOS's filesystems while
  a session is saved leaves them damaged when the session wakes. Only the installer's Repair drops
  the saved session first.

`sudo kdos-bootctl hibernate` says what this machine lacks. See
[Hibernation](../03-architecture/boot-and-init.md#hibernation) for how a session is saved, woken
and refused.

### Broad hardware support is not a goal

The firmware tree ships everything an x86 driver can load, which covers a great deal. Firmware
here means the files a driver loads into a device to make it work. Nothing here is tested against
a wide range of devices, though.

### `linux-firmware` leaves out what an x86 kernel cannot load

`linux-firmware` is the upstream collection of firmware files for Linux drivers. About 370 MiB of
upstream's tree is not installed, by an explicit list in the recipe:

- the Qualcomm SoC firmware under `qcom/` (Adreno GPU, Venus and Iris video, and the DSP images of
  the arm64 laptop and phone SoCs);
- every `mlxsw_spectrum*.mfa2` except the three revisions the `mlxsw` driver names;
- Marvell Prestera v2.0 and v3.0.

What stays under `qcom/` is what x86 drivers request:

- `aic100` and `aic200` (`qaic`);
- `qdu100`, the `sdx*` modems and the `prog_firehose_*` loaders (`mhi_pci_generic`).

A kernel whose `mlxsw` asks for a newer Spectrum revision than the recipe keeps finds no file. It
leaves the switch on the firmware in its flash.

### The installation medium leaves RTX 50 and the less common firmware out

Some devices do not work, or work only in part, in a live session until you fetch their firmware,
because the medium carries only part of it.

**On the medium:**

- Intel's, AMD's, MediaTek's and Realtek's firmware, and SOF;
- the Marvell and Texas Instruments Wi-Fi and Bluetooth firmware, and the small network cards',
  which are in `firmware-mediatek`;
- Qualcomm's and Atheros' Wi-Fi and Bluetooth firmware, `ath10k`, `ath11k` and `ath12k` among it
  (`firmware-qualcomm`);
- Broadcom's and Cypress' Wi-Fi and Bluetooth firmware (`firmware-broadcom`);
- the part of NVIDIA's that the medium has room for (`firmware-nvidia-live`): the GeForce GTX 950
  to 1080, GTX 16, RTX 20, RTX 30 and RTX 40. The RTX 30 and 40 get the older of the two GSP
  images `nouveau` accepts, which is half the size. (GSP is the processor inside those cards that
  runs NVIDIA's own firmware.)

**Not on the medium.** These are prebuilt packages in the release's binary host (the
[binhost](glossary.md#binhost)):

- the whole of NVIDIA's (`firmware-nvidia`), which adds the RTX 50;
- the rest (`firmware-misc`), the Cirrus Logic and TI speaker amplifiers' among it.

`sudo kdos firmware sync` installs the packages the machine's devices need. It needs `sudo`
because it installs packages on the system. Until it has run, a live session on hardware that
needs one of those packages has:

- software rendering on an RTX 50;
- silent laptop speakers behind a Cirrus Logic or TI amplifier, though headphones work;
- no use of the device on the less common hardware, such as a server network card or a TV tuner.

No NVIDIA card has been run on the medium's part of the firmware.

The command needs a network to fetch the packages: Ethernet, a USB-tethered phone, or a supported
Wi-Fi card. The live session's notice names the port. `nouveau` lists the files of every card it
drives, so on any NVIDIA card the notice names `firmware-nvidia`, also where the medium's part is
enough. The installer runs the command into the new disk when it has a network.

**How the command decides.** `kdos firmware sync` reads two things:

- Each device's driver's `firmware:` list, so a driver stands for its whole vendor port.
- The kernel log, which `kernel.dmesg_restrict` keeps from a user.

The session's notice runs the dry run as the person logged in, so it sees only the drivers' lists.
Some chips have a driver that declares no firmware, and only the kernel log records their load
failure (a Bluetooth adapter behind `btusb`). Such a chip is found by
`sudo kdos firmware sync --dry-run` and not by the notice.

Neither has been run on hardware. The fixture under `testing/fixtures/firmware` and one x86
desktop are what it has been measured on.

### `btop`'s GPU panel is empty on Intel graphics unless btop runs as root

`btop` is a terminal system monitor. Run as an ordinary user on Intel graphics, its GPU panel
shows nothing. `sudo btop` shows the panel.

The cause is a kernel permission. btop reads the i915 performance counters with
`perf_event_open`. That is a system-wide event, and the kernel's default `perf_event_paranoid` of
2 refuses it to a process without `CAP_PERFMON`, the kernel capability (a single root privilege
that can be granted on its own) for performance monitoring. Nothing grants that capability to the
binary or lowers the setting.

System Monitor's Intel GPU busy sensors are empty for the same reason: their helper would need
`CAP_PERFMON`, and a file capability does not survive kpkg's archive.

### LVM volume groups are activated only at boot

LVM, the Logical Volume Manager, groups disks into a volume group and divides the group into
logical volumes that are used like partitions. A volume group has to be activated before its
volumes appear.

KDOS activates them at boot: the initramfs does on a disk boot, then the `03_lvm` init script
does. A disk carrying LVM that is plugged in later shows no logical volumes until you run
`sudo vgchange -aay`.

lvm2's own hotplug activation runs through `systemd-run`, so it is built off and its udev rule is
not installed.

### A root filesystem on LVM has been booted only in a virtual machine

The root filesystem can live on LVM. Every arrangement below has been booted in a virtual machine,
and none on physical hardware.

**What has booted**, each in a virtual machine:

- An unattended install onto plain LVM, on UEFI firmware. Slot A's volume `kdos/root_a` was
  mounted by the initramfs, and a slot B made as an LVM snapshot of it booted as
  `/dev/mapper/kdos-root_b`. (A [root slot](glossary.md#root-slot) is one of the two root
  filesystems, A and B.)
- An erase install of the two-slot layout, with no swap volume, on UEFI firmware. It has booted
  slot A and then slot B.
- The same erase install with the volume group inside a LUKS2 container, on UEFI and on BIOS
  firmware. It has booted slot A and then slot B; see
  [An encrypted root has been booted only on the two-slot layout in a virtual machine](#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine).
- That erase install, on UEFI firmware, with its volume group extended over a second disk, slot
  A's volume turned into a cached volume (`dm-cache`, writethrough) and slot B's into a thin
  volume in a thin pool, both pools on the second disk, and a second volume group on a USB stick
  mounted from `fstab`. Slot A and then slot B reached the login screen on their own root
  volumes, and the second group's filesystem was mounted in each.

**What has not booted:**

- The erase install of the two-slot layout, plain or encrypted, on physical hardware.
- A root on an LVM RAID volume, or on a software RAID array that `mdadm` assembles.

The installer lays out only one shape: a volume group of one physical volume on the target disk.
On a disk large enough for two slots it holds `root_a`, `root_b`, swap and `home`. On a smaller
one it holds `root_a` alone. A thin, cached or multi-disk arrangement is made afterwards with the
LVM tools.

See [Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups).

### `lsblk` shows a filesystem's type, label and UUID to root only

`lsblk` lists disks and partitions. Run as an ordinary user it does not show a filesystem's type,
label or UUID. `sudo lsblk -f`, or `blkid` as root, answers.

util-linux, the package `lsblk` comes from, is built without libudev, because eudev needs
util-linux's libblkid first. lsblk can therefore learn those values only by probing the device,
which it does only as root.

### Mobile broadband, PPPoE and tethering have not been connected on hardware

These connections are built and none has been made with a real device:

- a built-in WWAN card, or a USB modem, through ModemManager and NetworkManager;
- a USB mobile-broadband stick that first shows up as a small read-only disk. `usb_modeswitch`
  switches it into a modem when it is plugged in, for the models `usb-modeswitch-data` lists. A
  stick it does not list stays a disk;
- PPPoE;
- a phone's Bluetooth tethering;
- a phone's USB tethering, from Android and from an iPhone.

### Broadcom's BCM4360, BCM4352 and BCM43142 run on a closed driver of 2015

These three families of Wi-Fi chip, found in many MacBooks from 2013 on and in some Dell, HP and
Lenovo laptops, have no working driver in the kernel. KDOS drives them with `wl`, Broadcom's own.
What that means:

- Part of it is a binary object without source. Broadcom's last release is of 2015, and nobody
  fixes a fault in that part.
- It has loaded in this kernel, in a virtual machine without such a chip, and has not joined a
  network on a real laptop.
- The kernel's defences against speculative-execution attacks do not cover the binary object. The
  kernel logs a warning with a call trace, `Unpatched return thunk in use`, once when the driver
  loads.
- It offers no WPA3. A network that accepts only WPA3 cannot be joined.
- It does not load on a processor that enforces indirect branch tracking, a defence of Intel's
  11th generation and later, because the binary object would crash the kernel there. The laptops
  that shipped with these chips are older; the case is a card moved into a newer machine. The
  kernel log then says `wl: not loaded`. Adding `ibt=off` to the kernel command line lets it load,
  and turns that defence off for the whole kernel. This has not been tried on such a processor.

It loads only on a machine with one of those chips (see
[linux's note](../../../ports/core/boot/linux/kfs.md)). An empty
`/etc/udev/rules.d/70-kdos-broadcom-wl.rules` keeps it from loading there too.

### Broadcom's older PCI Wi-Fi cards have no firmware

The `b43` and `b43legacy` drivers run Broadcom's PCI Wi-Fi cards from before the BCM4360, such as
the BCM4311, BCM4322 and BCM4331. They need firmware files under `b43/` that upstream's
`linux-firmware` does not hold and no KDOS port ships, so such a card finds no network. The
BCM4313, BCM43224 and BCM43225 are not among them: `brcmsmac` drives those, with firmware the
medium carries.

### A UEFI firmware (capsule) update has not been applied

A capsule is the package a UEFI firmware update is delivered in. `fwupd` is the program that
stages one, and the firmware applies it on the next boot. No capsule has been staged and booted:
the [rig](glossary.md#rig)'s firmware publishes no ESRT, the table that lists what can be updated,
so it has no device to update.

What is verified is this:

- `fwupd-efi` builds its loader with the NX flag and a KDOS SBAT line.
- The EFI-partition probe the `fwupd` recipe patches in reads the right partition number, offset,
  UUID and type from a mounted EFI partition.

### A phone has not been reached over MTP

MTP, the Media Transfer Protocol, is how a phone shares its files over USB. There are three ways
in:

- Dolphin opens a phone's storage through KIO's MTP worker.
- `aft-mtp-mount ~/Phone` mounts the phone's storage at `~/Phone`.
- The Android File Transfer window.

No phone has been reached through any of them on this system.

### Smart cards, drawing tablets and software radios have not met hardware

Each of these is built and never tried against the hardware:

- `opensc` has not been used with a card in a reader.
- `libwacom` has not been paired with a tablet.
- The SoapySDR modules have not been used with a radio.

The SDR (software-defined radio) applications (GNU Radio, SDR++, SDRangel, Gqrx, URH) are built
and have not been run.

Three kinds of radio hardware are missing or cut down:

- **SDRplay receivers** have a udev permission rule and no driver. SDRplay's API is published only
  as a closed library, so SoapySDRPlay3, SDRangel's SDRplay input and SDR++'s SDRplay source are
  all off.
- **XTRX** is not supported at all. It needs the out-of-tree `xtrx_linux_pcie_drv` kernel module,
  and its libraries are unmaintained.
- **SDRangel's four remote plugins** (remote input, output, sink and source) are not built on
  x86-64. They need SSE3 at compile time, which the x86-64 baseline the tree compiles for does not
  define, and `cm256cc`, the library they use, needs a processor with SSSE3 there. An aarch64
  build, where NEON stands in, builds all four against the `cm256cc` port.

### Packet radio has no kernel network interface

Packet radio is amateur radio's way of carrying data, and AX.25 is its link protocol. Linux 7.3
carries no AX.25, NET/ROM or ROSE stack and none of the hamradio device drivers. So there is no
`ax0` interface, no `kissattach` and no connected-mode AX.25 socket.

Packet radio runs in userspace instead:

- `direwolf` is the modem.
- Pat reaches it through its AGW port with the `ax25+agwpe` transport.
- Xastir reaches it through a KISS serial or network interface.

A program that needs the kernel's AX.25 sockets has nothing to talk to. Examples are the
`ax25-tools` and `ax25-apps` suites, a NET/ROM node or LinFBB.

### Intel Quick Sync reaches GStreamer alone

Quick Sync is Intel's hardware video decoding and encoding, and oneVPL is one of the libraries
that reach it. Two of its parts are ports:

- `vpl-gpu-rt`, Intel's oneVPL GPU runtime, which drives the hardware;
- `libvpl`, the oneVPL dispatcher, which finds and loads the runtime.

GStreamer's `qsv` elements load the runtime through the dispatcher that gst-plugins-bad compiles
in. No other program uses it:

- ffmpeg is built without `--enable-libvpl`;
- OBS Studio is built with `ENABLE_QSV11=OFF`;
- HandBrake is built with `--disable-qsv`;
- VLC is built with `--disable-vpl`.

ffmpeg, OBS Studio and VLC reach the same encoders and decoders through VA-API and
`intel-media-driver`, and HandBrake encodes on the processor. Turning Quick Sync on in any of the
four takes its flag, `libvpl` in its `depends`, and a rebuild of that port.

Neither the runtime nor `intel-media-driver` is on the installation medium. The runtime has not
been run on Intel graphics here, because the rig's virtual GPU has no media engine.

### Encrypted Blu-ray discs do not play

**Blu-ray.** An AACS-encrypted Blu-ray needs `libaacs`, which is not a port. So `mpv`, `ffmpeg`
and GStreamer open only an unencrypted Blu-ray or a backup.

**Blu-ray menus.** A Blu-ray's BD-J menus do not run either. They are Java, and `libbluray` is
built without its jar (`-Dbdj_jar=disabled`), because the jar is built with Apache Ant, which is
not a port. A disc plays its titles without them.

**DVD.** A CSS-encrypted DVD is opened through `libdvdcss`, which `libdvdread` is configured to
link.

**Audio CD.** An audio CD lists as numbered tracks. The CDDB lookup `cmus` and `libcdio` can make
needs `libcddb`, which is left out: its one job is a lookup over the network.

None of the optical paths has read a disc here, because the rig has no drive.

### A disk behind a network storage adapter or a firmware-loading SCSI card installs and never boots

The installer writes to any disk the live kernel sees, and the installed root is found only
through the drivers the [initramfs](glossary.md#initramfs) carries. It carries every local-disk
controller driver the kernel builds (see
[the kernel modules it carries](../03-architecture/boot-and-init.md#the-kernel-modules-it-carries)),
but not these:

- the Fibre Channel, FCoE and iSCSI adapters (`lpfc`, `qla2xxx`, `qla4xxx`, `bfa`, `csiostor`,
  `be2iscsi`, `qedf`, `qedi`, `fnic`, `snic`, `efct`, `mptfc`), whose disks are on a storage
  network;
- four old SCSI cards whose drivers load firmware the initramfs does not hold: AdvanSys
  (`advansys`), Adaptec AIC-94xx (`aic94xx`), QLogic ISP1x80/1x160 (`qla1280`) and Western Digital
  WD7193/7197/7296 (`wd719x`).

The installer does not check the target disk's controller, so it installs to such a disk and the
installed machine stops in the initramfs's rescue shell, its root not found. Install to a disk on
another controller.

The AMD Am53C974 (`am53c974`, QEMU's `-device am53c974`, the Tekram DC-390 and other PCscsi
cards) is not driven at all. This kernel's `esp_scsi` takes a NULL pointer in `esp_reset_cleanup`
while probing QEMU's controller ("Unexpected event 0, resetting"), and the panic stops a SeaBIOS
boot of the live ISO; one UEFI boot did not panic, so it depends on timing. The initramfs does not
carry the module and `/etc/modprobe.d/kdos-am53c974.conf` blacklists it, so the machine boots and
the disk behind the controller is not seen. Driving it again needs a kernel whose `esp_scsi`
survives that probe; whether upstream has fixed it is not checked. A disk on any other controller
works, and a `modprobe am53c974` by hand loads the driver and risks the panic.

### Hyper-V's and I2C laptop keyboards have not typed a disk passphrase

The initramfs carries the drivers for Hyper-V's synthetic keyboard (`hyperv-keyboard`) and for a
laptop's internal I2C-HID keyboard (`i2c-hid-acpi`, Intel LPSS and the Intel pinctrl drivers), so
the [encrypted root](#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine)'s
passphrase prompt can be typed on them. Neither has: every passphrase on the rig was typed on a
PS/2 or USB keyboard. A USB keyboard works at the prompt on any machine.

### The console keymap `es` is the OLPC laptop's

kbd ships two tables named `es`: the Spanish PC keyboard's (`qwerty/es`) and the OLPC XO laptop's
(`olpc/es`), and `loadkeys` loads the first of its alphabetical walk, the laptop's. A Spanish PC
keyboard on that table types `* + < > [ \ ] { } ~`, `ç`, `Ç` and `·` on other keys or on none.
The graphical installer and the session's layout give the Spanish layout `es-cp850`, which types
every ASCII character but `^` and `` ` `` where the keyboard shows it; the text installer's keymap
list and `/etc/keymap` written by hand still offer `es`. The laptop's tables stay installed,
because a machine whose `/etc/keymap` names `es` or `pt` typed its disk passphrase on them (see
[kbd's note](../../../ports/core/base/kbd/kfs.md)).

### Move from Windows leaves passwords and Wi-Fi keys behind

Windows encrypts the passwords saved in Chrome, Edge and Brave, and the keys of its Wi-Fi networks,
to the Windows account, and only a running Windows opens them. Move from Windows says so, and names
the Wi-Fi networks so that you can type each key once. In the old browser, passwords can be
exported to a file or synchronised to an account before the move. Firefox keeps its passwords in its
profile, which does come across, except where a primary password is set: Firefox then asks for it.
A file OneDrive keeps online only, and a file Windows encrypted with EFS, are listed and not copied.

It has been tested on NTFS and BitLocker volumes in a virtual machine. No volume a real Windows
wrote has been opened with it.

### A web app plays nothing protected by DRM

Web apps open in Firefox, which KDOS builds without DRM playback, so Netflix, Disney+ and Spotify's
web player do not play in one. Web Apps does not suggest them. Spotify and Google Chrome are in the
[application catalogue](../02-user-guide/applications.md#what-the-catalogue-carries).

### A USB stick Windows left in use opens only after `ntfsfix`

An NTFS volume that Windows did not shut down cleanly is marked dirty: Windows' fast startup
leaves it so at every shutdown, and so does a stick pulled out without being ejected. The kernel's
`ntfs3` driver refuses to mount a dirty volume for writing (`volume is dirty and "force" flag is
not set!` in the kernel log), and KDOS ships no udisks setting that forces it. udisks mounts
read-write and moves on to its next NTFS driver, `ntfs`, only when the kernel lacks the first, so
the mount fails and the stick does not open at all, read-only included. A read-only mount from a
terminal, `sudo mount -o ro /dev/sdb1 /mnt`, does open it, and so does
[Move from Windows](../04-programs/plasma-shell.md#move-from-windows), to copy a person's folders
from it.

Shut Windows down fully, with fast startup off or by holding Shift while choosing Shut Down, and
eject the stick there. Without Windows at hand, clear the mark from a terminal, where `sdb1` is the
stick's partition and the stick is not mounted:

```sh
sudo ntfsfix -d /dev/sdb1
```

`ntfsfix` comes from `ntfs-3g`, which ships. It fixes only simple inconsistencies; a volume that
needs more is a job for Windows' `chkdsk`.

### Burning a disc and writing an image are unproved on hardware

K3b burns discs through `cdrdao`, `cdrskin` and `growisofs`, and ISO Image Writer writes an image
to a stick. Neither has been proved on real hardware:

- The rig has no optical drive, so K3b has burnt nothing and no disc has been read back.
- ISO Image Writer has written only to an emulated USB stick, never to a real one.

### A Ventoy stick boots in normal mode only, and holds no persistence store

Ventoy is a tool that makes a USB stick start ISO files copied onto it. KDOS starts from one in
Ventoy's normal mode, with the limits below.

**What works.** Ventoy 1.1.18's normal mode starts KDOS to the desktop under UEFI and BIOS on
virtual firmware. An install from the UEFI session finishes and the installed machine boots from
its own disk. An install from the BIOS session has not been run.

**How the medium is mounted.** Under either firmware the live session mounts its medium from one
of two places, whichever the medium scan reaches first:

- Ventoy's `/dev/mapper/ventoy` mapping;
- the stick's second-partition node, which Ventoy's hook points at the same mapping (device
  253:0).

On both, the udev rule sets `UDISKS_IGNORE=1` on the mapping and on that node, so neither is
listed as a removable drive. The installer marks the stick `BOOT MEDIA` and refuses it.

**What does not work.** Its grub2 and memdisk modes stop before the desktop:

- grub2 mode finds no boot file;
- memdisk mode leaves the ISO in memory where the initramfs's medium scan does not look.

Ventoy's Secure Boot mode has not been tried, and the installed machine would not start under
Secure Boot in any case (see [Secure Boot is not supported](#secure-boot-is-not-supported)).

**No persistence.** A Ventoy stick's KDOS is a file inside Ventoy's own partition, so it takes no
persistence store, and every live session from it starts fresh. Under both firmwares
`kdos persist` prints
`The boot medium /dev/mapper/ventoy is a Ventoy stick, which cannot take a KDOS store`, and
`kdos persist create` refuses the medium and the stick under it.

### Two copies of one medium cannot be told apart

This matters when two copies of one build are attached at once, such as a `dd` stick and the same
image on a second disk. The initramfs mounts whichever answers first, not necessarily the one the
firmware started. Both carry one medium id, and nothing on either tells them apart.

The installer refuses both: the mounted one as the boot medium, and the other as a copy of it. So
neither can be chosen to install on while the other is attached.

### A virtio-gpu machine is offered no suspend

virtio-gpu is a graphics device made for virtual machines. On a machine that has one, KDOS offers
no Sleep, because a suspend there can leave the machine stuck until it is reset.

**What goes wrong.** A virtio-gpu driver with no freeze or restore hook does not survive a system
suspend:

1. On a suspend `virtio_pci` resets the device, and nothing recreates its queues, so after a
   resume the host never sees another command.
2. The screen stays on QEMU's *Display output is not active* frame.
3. KWin's next commit waits for ever on a fence.
4. The next blocking console mode set, from a switch to a text console or a session ending, then
   stalls in `drm_atomic_helper_swap_state` holding the console lock.
5. init's reboot and power-off wait on that lock until the machine is reset.

This was measured on QEMU with `virtio-vga` and S3 (`deep`); s2idle runs the same driver hooks.
Linux 7.3.9's driver has both hooks (`virtgpu_freeze` and `virtgpu_restore` in `virtgpu_drv.c`),
and no resume has been measured on it, so the refusal below stays until one is.

**What KDOS does.** `40_elogind.sh` writes `AllowSuspend=no` to
`/run/elogind/sleep.conf.d/60-kdos-virtio-gpu.conf` whenever a virtio-gpu device is bound. Such a
machine has no Sleep in Plasma, at the login screen or in PowerDevil's idle and lid actions.

**What is tested.** Every rig display is virtio-gpu, so `testing/flows/05-suspend-resume.sh`
asserts that refusal, and the resume path (the flow probe's `suspend` check) is not run anywhere.
Whether other display devices resume has not been measured.

See [Power management](../../kfs/16-wiki/power-management.md#elogind).

### VirtualBox's VBoxVGA and VBoxSVGA adapters reach no desktop

VirtualBox lets you choose the graphics adapter a virtual machine has. With VBoxVGA or VBoxSVGA
at 16 MB or 4 MB of video memory the KDOS desktop does not appear. VMSVGA, VirtualBox's default
for its Linux types, works.

The cause is how much video memory the chosen screen mode needs:

- On those two adapters vboxvideo names its one output `VGA-1`.
- KWin 6.8 skips the preferred mode of any output whose name contains `VGA` and takes the largest
  mode at 50 Hz or more: 1920x1080 at 16 MB of video memory, 800x600 at 4 MB.
- That mode's scanout buffers do not fit beside the console's, and every atomic commit fails with
  `Out of memory`.
- KWin never falls back to a smaller mode. The screen stays on KSplash's last frame or black, with
  the session running behind it.

At 128 MB the desktop appears, at 2560x1600.

See [Running KDOS on VirtualBox](../../kfs/16-wiki/virtual-machines.md#running-kdos-on-virtualbox).

### A QXL guest does not follow its window

The SPICE session agent, `spice-vdagent`, sets a new size through X11, which in a Plasma session
reaches Xwayland and not KWin's outputs, so on QXL the guest's resolution stays where it is when the
viewer's window changes size. Set it in System Settings → Display Configuration, or with
`kscreen-doctor output.<name>.mode.1920x1080@60` (`kscreen-doctor -o` names the output). QEMU's
virtio GPU follows the window.

### A copy in a SPICE guest reaches the host only from an X11 window

The SPICE session agent, `spice-vdagent`, is an X11 program: it reads and sets the clipboard
through Xwayland. KWin hands the Wayland clipboard to Xwayland only while an X11 window has the
focus. Measured on the live medium in QEMU with a SPICE viewer (`remote-viewer`):

- Text copied on the host pastes into a Wayland program in the guest.
- Text copied in a Wayland program, Kate or `wl-copy`, never reaches the host.
- The same copy reaches the host at once while an X11 window has the focus (Firefox ESR started
  with `GDK_BACKEND=x11`).

The guest follows the viewer's window size on QEMU's virtio GPU either way.

### A VirtualBox guest has no drag and drop or seamless mode

`VBoxClient` is the session half of VirtualBox's Guest Additions. It serves drag and drop and
seamless mode only to an X11 session, and a KDOS session is Wayland. So the guest starts the shared
clipboard alone, and VirtualBox's *Drag and Drop* and *Seamless Mode* do nothing.

None of the guest tools has been run in a VirtualBox guest. `VBoxService`, `VBoxClient` and
`VBoxDRMClient` are built to set the clock, mount the shared folders, share the clipboard and make
the screen follow the window, and none of that has been measured on KDOS.

### `-cpu host` has been soaked on one AMD processor only

The QEMU command in [Getting started](../02-user-guide/getting-started.md#try-it-in-a-virtual-machine-first)
and on the download page passes `-cpu host`, which gives the guest the host's own processor with
every feature KVM can pass on. It has been soaked on one host only, an AMD Ryzen 7 5700G (Zen 3).
There the live session ran a desktop load with no crash and no hang, with 4 GB of memory, UEFI
firmware and `virtio-vga`:

| `-cpu` | `-smp` | Boots | Load per boot | Programs started and closed | Programs that died | Shell or KWin restarts |
|---|---|---|---|---|---|---|
| `host` | 4 | 3 | 25 minutes | 480 | 0 | 0 |
| `host` | 4 | 1 | 60 minutes | 384 | 0 | 0 |
| `host,-svm` | 4 | 3 | 25 minutes | 480 | 0 | 0 |
| `host` | 8 | 2 | 20 minutes | 256 | 0 | 0 |
| `host`, with an HDA sound card | 16 | 2 | 20 minutes | 256 | 0 | 0 |

Each round of the load opened and closed Dolphin, Kate, Konsole, System Settings, Okular,
Gwenview, KCalc and Elisa. Then it opened Firefox ESR on kdos.dev and on a page playing an H.264
and a VP9 video beside a canvas animation and a script loop, then Haruna, mpv and VLC playing those
videos, then four programs at once. Each program's start and exit was checked except in the
four-at-once step, 464 of the 1,856. The guest's kernel logged no fault, oops, lockup or stall, and
the host's kernel logged nothing from KVM.

Under `-cpu host` on this processor the guest's kernel prints one warning at boot, with or without
`svm`:

```text
x86 CPU feature dependency check failure: CPU0 has '18*32+31' enabled but '18*32+26' disabled. Kernel might be fine, but no guarantees.
```

The processor KVM describes offers speculative store bypass control (`SPEC_CTRL_SSBD`) without
the speculation control (`SPEC_CTRL`) the kernel expects beside it. Under `-cpu EPYC-v4` the
warning is absent. With the warning, `spec_store_bypass` in
`/sys/devices/system/cpu/vulnerabilities/` reads
`Mitigation: Speculative Store Bypass disabled via prctl`, the kernel's default, and none of the
boots above logged anything further about it.

Not measured:

- an Intel host, whose `-cpu host` also passes on AVX-512 and AMX where the processor has them;
- the 3D device, `virtio-vga-gl`, which `make run-hw` and `vnc-shot.py --gl` pair with `-cpu host`;
- an installed system;
- a virtual machine inside the guest, because the live medium carries no QEMU;
- a session longer than an hour.

A guest that crashes under `-cpu host` and not under a named model such as `-cpu EPYC-v4` points at
a processor feature. The medium's kernel also writes its console to the first serial port, so
adding `-serial file:kdos-serial.log` to the command keeps a panic's message in that file.

### A machine under the memory minimum has been measured only in a virtual machine

KDOS needs 4 GB of memory. When the kernel reports less than 2.75 GiB (`MemTotal` in
`/proc/meminfo`), the boot splash shows a failed `MEMORY <N> MIB, NEEDS 4 GB` stage and the boot
carries on, and both installers' Welcome pages say the machine is under the 4 GB KDOS needs. A
2 GB machine reports about 1.9 GiB, so it gets both.

`kdos-oomd`, the out-of-memory daemon, is meant to keep such a machine answering. Once the zram
swap is nearly full (2% or less free) it ends a process while a quarter of memory is still
reported available, rather than waiting for the tenth it uses otherwise.

What was measured, in a virtual machine (KVM, virtio-gpu, KWin on llvmpipe). Plasma reached a
settled session at every size. The load was the browser open on a web page with Dolphin, Kate,
Konsole and System Settings beside it, read after a minute:

| Memory | Available under the load | zram used | Out-of-memory kill |
|---|---|---|---|
| 3 GB, live | 1085 MiB | 75 MiB | none |
| 3 GB, installed | 1147 MiB | 0 | none |
| 2 GB, live | 674 MiB | 798 of 971 MiB | none |
| 2 GB, installed, plain or with an encrypted root | 662 to 679 MiB | 475 to 487 MiB | none |
| 1.5 GB, live, with the browser, Dolphin and Kate only | — | — | `kdos-oomd` ended the browser, with 317 MiB available |

An encrypted container made by the installer on a 6 GB machine also opened at 2 GB.

Not measured:

- running the installer under 4 GB: every installed disk above was installed on a 6 GB machine;
- a machine with 1 GB or less;
- physical hardware, whose graphics driver takes memory that llvmpipe does not.

## Boot and updates

These gaps are in how an installed machine starts and how it is updated: disk encryption, sharing
a disk with another system, and the two [root slots](glossary.md#root-slot). A root slot is one of
the two root filesystems, A and B, on an installed disk; an update is written into the one that is
not running and tried on the next boot.

### An encrypted root has been booted only on the two-slot layout in a virtual machine

The installer offers `Encrypt the root filesystem (LUKS2)` on the erase plan. LUKS2 is Linux's
disk-encryption format.

**What has booted**, in a virtual machine, on UEFI firmware and on BIOS firmware (SeaBIOS): an
unattended erase install of the two-slot layout, with the volume group inside one LUKS2 container
(`testing/install-to-disk.sh` with `INSTALL_LUKS=1`). On each:

- the splash asked `DISK PASSPHRASE (attempt 1 of 3)`, the passphrase typed on the keyboard opened
  the container, and slot A reached the login screen and a Plasma session;
- `kdos-bootctl try b` booted slot B from the same container, through `BootNext` on UEFI and
  through the menu on BIOS, and the Plasma session confirmed it;
- `kpkg check --all` found nothing missing or changed.

The container the installer made on a 6 GB machine also opened on a 2 GB one.

**What has not booted:**

- an encrypted install on the one-root layout (`lvm = 0`, or a disk too small for two slots);
- an encrypted install on physical hardware;
- a trial of slot B that was not confirmed. Rolling back from slot B to A is asserted on the build
  host only, where it hands back A's container.

On hardware, keep the live medium at hand the first time an encrypted install boots. See
[Encrypting the root](../02-user-guide/installation.md#encrypting-the-root).

### The disk passphrase prompt is silent

An encrypted root asks for its passphrase in the initramfs, before the root is open, as text on
the splash (`DISK PASSPHRASE (attempt 1 of 3)`) or on `tty1`. No speech and no braille run there:
Orca, Speech Dispatcher and BRLTTY live on the root. A person installing by ear gets a login screen
and a session that speak (see
[Installing with speech](../02-user-guide/accessibility.md#installing-with-speech)), but nothing
says when the prompt is waiting. Type the passphrase and press Enter once the machine has had time
to start; a wrong one is asked again up to three times.

### A disk-encryption key is typed, not sealed in the TPM

A TPM is a security chip that can hold a key and release it only when the machine starts in a
known state, which lets an encrypted disk unlock without a typed passphrase. KDOS does not use it
that way.

`tpm2-tss` and the `tpm2_*` tools ship, so a key *can* be sealed to the chip by hand. Nothing in
the boot path unseals one: `unlock_root` reads a passphrase from `tty1` and has no other route.

Adding one means a sealed blob on the EFI partition, a PCR policy, and an answer for what happens
when a firmware update changes the measurements. A PCR is a register in the chip that records a
measurement of the software the machine started, and the policy names the values the key is
released for. None of that is decided.

### The installer never shrinks another system's partition

The installer adds KDOS in space no partition uses, and neither it nor `kinstall` makes that space.
Windows shrinks its own partition in Disk Management; another Linux is shrunk with its own tools or
in Partition Manager. It uses the largest free space only, and refuses a dos (MBR) disk, a hybrid
one and a machine started in legacy BIOS mode, where the reuse plan and partitions made by hand
remain. See [Installation](../02-user-guide/installation.md#beside-another-system).

It has been tested in a virtual machine, on a disk partitioned as Windows partitions one with NTFS
filesystems made on Linux: the install changed no sector outside its own partitions but the
partition table's, and started. No copy of Windows itself has been on the disk.

Starting the other system afterwards depends on the firmware.

**On UEFI.** The Limine menu starts another system only on UEFI, and only through a loader the
[search](../03-architecture/boot-and-init.md#other-systems-loaders) knows: Windows Boot Manager,
or a shim, GRUB, systemd-boot or rEFInd in its vendor directory, on an
[ESP](glossary.md#esp) of a GPT disk. These get no entry:

- an ESP on a dos (MBR) disk;
- a loader under another name;
- the firmware's fallback `EFI/BOOT` of another disk.

The entries change only at these times:

- when the installer runs;
- when `kdos-bootctl loaders` runs;
- once at the first confirmed boot of each root, which includes each slot an update writes (see
  [Other systems' loaders](../03-architecture/boot-and-init.md#other-systems-loaders)).

A system installed or removed between those times leaves the menu as it was.

**On legacy BIOS.** Limine replaces the disk's boot code, and the other system does not start from
that disk at all: no BIOS chainload entry is written.

### Beside Windows, the clock is off by the time zone until network time sets it

KDOS reads the hardware clock, the battery-backed clock that keeps time while the machine is off,
as UTC (see [Where each setting is kept](../04-programs/daemons.md#where-each-setting-is-kept)).
Windows keeps it in local time unless told otherwise, and KDOS has no setting to read it that way:
Windows is told, with [one registry
value](../02-user-guide/installation.md#beside-another-system). Until it is, this happens.
East of UTC, KDOS therefore starts ahead by the zone's offset after Windows has run, and stays so
until chrony steps the clock back, which needs the network. KDOS then writes UTC back, and Windows
starts behind by the same offset.

An update's trial boot is still confirmed across the step: its timing is on the boot clock, not
the wall clock (see [The graphical mark](../03-architecture/boot-and-init.md#the-graphical-mark)).

The way out is to have Windows keep UTC too, with the `DWORD` value `RealTimeIsUniversal` set to
`1` under `HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\TimeZoneInformation`.

### Only an LVM erase install gets a second root slot

A/B updates need two root slots. The installer lays a disk out for them only in one case: when it
erases the disk onto LVM and the disk holds two slots, the swap and a home of their own. It then
makes `root_a` and `root_b`, copies the finished system into slot B, and records both. The disk
must hold:

- two slots, each the largest of 1.5 times the installed system, 30% of the space left after the
  swap, and 11 GiB;
- the swap;
- a home of 4 GiB plus the box store, which the copy puts in the home rather than in a slot.

For the base system that is about 30.5 GiB with the default 4 GiB swap and 26.5 GiB with none:
two 11 GiB slots, the swap, the 4 GiB home, the box store and a few megabytes of volume metadata.
The 11 GiB floor holds the next release with the largest native group, `office`, and about 2 GiB
more.

Two figures for the system's size appear, and they differ:

- The installed system's size used here is the `payload` line of `kinstall --dump probe`, about
  5.2 GB, less the box store that line names in brackets (`appbox`). The payload counts a
  hard-linked file once for each of its names.
- The installer's Welcome page and the copy's progress line show what the copy actually writes,
  about 4.4 GiB (the probe's `copies` line).

A disk too small for two slots, and every manual layout, get slot A only. A second slot there is
made, filled and recorded by hand with `kdos-bootctl set-slot b <uuid> [<luks-uuid>]`; the steps
are in [Installation](../02-user-guide/installation.md#ab-root-slots).

On an encrypted erase install both slots are in one container, and slot B has booted from it in
a virtual machine. A second slot in a LUKS container of its own, recorded by hand with
`set-slot`, has never been booted. What is measured for it is on the build host: rolling back from
slot B to A hands back A's container and not B's, which is the failure the mechanism exists to
prevent.

### A v0.2 machine with small slots may have no room for the update after 0.3

v0.2's installer made slots of at least 8 GiB, and of 8 or 9 GiB on a disk under about 30.5 GiB
with no swap, or 34.5 GiB with the default 4 GiB swap; `df -h /` shows a size under 9.5G on such a
slot. 0.3 fits it: the update was measured on 21025 MiB, the smallest two-slot disk v0.2 laid out,
whose slot A held 0.2 and the `office` group, and slot B ended 99% full, 7.2 GiB of its 7.8 GiB
filesystem used. The release after 0.3, a sixth larger if it grows as 0.3 did, does not fit an
8 GiB slot and may not fit a 9 GiB one, and its update into the slot is then refused for room.
0.3's installer makes each slot at least 11 GiB, so a fresh install of 0.3 does not meet this; an
update does not resize v0.2's slots.

On such a machine, before the update after 0.3:

- make the update smaller: it writes the new system and every program installed into the other
  slot, so remove the programs not used (`sudo kdos update remove <port>`; `kdos update
  removable` lists what can go), and empty the package cache with `sudo kdos update prune`;
- or reinstall 0.3 on the same disk. Under 26.5 GiB (30.5 GiB with the default swap) its
  installer gives it one root of the whole disk, which updates in place from then on
  (`sudo kdos update fetch`, then `sudo kdos update apply`), with no rollback. Copy the home
  folder somewhere safe first.

### A one-slot v0.2 machine's update leaves out the dependencies a package gained

A machine with one root slot updates in place, package by package (see
[Taking a path from another package](../03-architecture/packaging.md#taking-a-path-from-another-package)).
The client that runs that update is the one the machine already has. v0.2's installs the newer
version of each package the machine holds and each package of its world set it lacks, and no
dependency a package gained. Measured against the v0.3 release, these packages
gained one that a v0.2 machine holding them may lack:

| Package | Gained | On a machine that holds it, after the update |
|---|---|---|
| `elisa` | `dragon-media-backend` | Elisa does not start. It is on the v0.2 image, so this is every one-slot v0.2 machine |
| `plasma-nm` | `networkmanager-openconnect`, `networkmanager-vpnc` | The OpenConnect and vpnc connection types are missing |
| `yt-dlp` | `python3-yt-dlp-ejs`, `quickjs-ng` | YouTube lists no playable format |
| `gst-plugins-base` | `cdparanoia` | GStreamer cannot read an audio CD |
| `audacity` | `libid3tag`, `libsbsms`, `rapidjson`, `soundtouch`, `suil` | Audacity does not start |
| `calibre` | `onnxruntime` | One of calibre's plug-ins does not load |
| `ifcopenshell` | `python3-pyparsing` | Its Python module does not import |
| `krdc` | `spice-gtk` | KRDC starts without its SPICE plug-in |
| `pdf4qt` | `clipper2` | PDF4QT does not start |
| `qemu` | `virglrenderer` | The `qemu-system-*` programs do not start |
| `swayimg` | `minizip-ng` | swayimg does not start |
| `wxwidgets` | `libayatana-appindicator` | No wxWidgets program starts |

The first four rows are on every v0.2 image. Measured on a one-slot v0.2 machine updated to the
candidate: it boots to the login screen and Plasma with its firmware in place and nothing left
behind, and of the programs it had, only Elisa fails. On the rows below them the failures were
measured on the machine and its programs' links.

The repair, after the update, installs the missing packages and adds each to the world set.
`kdos update install` takes one port or group a command, v0.2's and v0.3's alike, so a list of
several names is a usage error (exit 2) and the repair is one command per name:

```sh
for p in dragon-media-backend networkmanager-openconnect networkmanager-vpnc \
         python3-yt-dlp-ejs quickjs-ng cdparanoia; do
    sudo kdos update install "$p"
done
```

On the v0.2 image that is 8 packages with their dependencies, 1.2 MiB to download. A machine that
holds a program from the lower rows adds the names beside it to the list. yt-dlp also reads the
JavaScript engine from `/etc/yt-dlp/config`, which such a machine does not get (see the next
entry), so it needs that file's one line, in a directory the machine does not have:

```sh
sudo mkdir -p /etc/yt-dlp
echo '--js-runtimes quickjs' | sudo tee /etc/yt-dlp/config
```

A machine with two slots takes the release's slot image instead, and its world step installs each
world package the image lacks with every dependency the slot lacks. v0.3's own client installs a
gained dependency with the package.

### A one-slot v0.2 machine keeps v0.2's build of 33 ports

The same in-place update takes a package only when its version or release moved. Every port
whose 0.3 package installs or does something 0.2's does not has a raised `release`: all of
KDOS's own under `src/`, and those of `ports/core` whose 0.3 build changed what they ship or that
bind a private API of a library that moved (Qt, OCaml). The 33 ports `ports/kept-v0.3` names are
at 0.2's version and release with a recipe 0.3 changed, and a one-slot machine keeps 0.2's build
of each. The file gives each one's reason: a version-checker key, a patch description, debug
information, or a flag that lets the newer toolchain build the same code. A new install or a
machine with two slots has 0.3's builds.

### An update with --root compiles against the running system

`kdos update apply --root DIR` installs an update into the directory `DIR` rather than into the
running system. It does so by pointing `KPKG_ROOT` at `DIR`, which moves the installs and the
package database and nothing else. Every package is still built on the running root, with its
compiler, headers and libraries.

The trouble comes when one run upgrades a library and a package that links it. The package is
compiled against the running root's older copy, not the one just installed into `DIR`.

An A/B apply does not have this problem, because it builds inside a
[chroot](glossary.md#chroot) of the slot. See
[Updating a machine](../03-architecture/packaging.md#updating-a-machine).

### A source install from Discover shows only `kpkg`'s lines as progress

A port built on the machine, with every dependency `build-deps = source` builds alongside it, can
compile for hours. Discover's progress for it is the lines [kpkg](glossary.md#kpkg), the package
manager, prints. There is no estimate of the time left and no count of the packages still to
build, so a long build and a stuck one look the same until it ends.

### An update already in the cache shows its size as Unknown

When every file an update offers is already in `/var/lib/kdos/binhost`, `kdos update check`
records a size of 0 in the update document. Discover's Updates list and its total then show the
size as Unknown, not as nothing to download. Discover's `UpdateModel` shows Unknown for any size
of 0 whatever the backend, and `kdos-sysupdated` writes no artifact size for it, since 0 is also
what Discover reads from an artifact with no size. Showing it needs a second patch to Discover,
offered upstream with the [size patch](../04-programs/discover.md#the-kdos-backend), to tell a
known 0 from none. The update itself installs normally; the release text on More Info leaves out
the amount to fetch.

### A Discover opened during an update shows the update on every page but Updates

[Discover](../04-programs/discover.md#system-updates) takes up an update
another Discover started. It lists the running job as "System update" in the Tasks footer of its
side panel. The Updates page is the exception. There the footer is hidden whenever there is exactly
one transaction (Discover's `DiscoverDrawer.qml`), and the page counts only a transaction it
started itself as progress (`ResourcesUpdatesModel`). So the Updates page offers Update All with no
sign of the running job. Pressing it fails with "an update is already running".

Measured on the live medium in QEMU: start Update All, close Discover, start
`plasma-discover --mode update`. The job runs on to its end either way, and any other page shows
it with its bar.

### KDOS 0.2's Discover reports a failed update when the second password prompt stays open

[kdos-sysupdated](../04-programs/daemons.md#kdos-sysupdated) answers `Acquire` and `Install`
only once polkit has the administrator's password. polkit keeps a password for a few minutes, and
an acquire that takes longer asks for it again at `Install`. The Discover of KDOS 0.2 waits 25
seconds, D-Bus's default, for each answer. When that second prompt stays open longer, it shows
"Update Issue" with "Did not receive a reply" under its details and ends the update as failed. The
daemon carries on all the same: the install ends with status 0, the slot is armed, and the
"Restart is required" notification and the banner "A pending update will be installed when
restarting" follow. A restart from either starts the update as usual.

Discover belongs to the running release, so this is the update from 0.2 to 0.3. Measured on an
installed 0.2 machine updated to the 0.3 candidate, with the second prompt left open about 70
seconds. The Discover of 0.3 waits for these answers with no time limit (see
[System updates](../04-programs/discover.md#system-updates)).

### `Acquire` on a slot left incomplete can answer after D-Bus's default timeout

`kdos-sysupdated` answers `Acquire` only once `kdos update apply` has said `verified`, so that
every refusal reaches the caller as the call's error. A slot an earlier update left incomplete is
first checked with `kpkg check`, because the packages the check finds damaged are part of what
the binhost must cover, and that check reads every file of the slot. It took 33 seconds on a
virtual machine, past the 25 seconds a D-Bus caller waits by default. A caller using that default,
`busctl call` among them, reports "Operation timed out" while the job runs on and succeeds;
Discover waits with no time limit and is not affected. Call with a longer timeout
(`busctl --timeout=300`), or wait for the job's `JobRemoved` signal.

### Data under /var/lib stays in the slot it was written in

An update into the other slot carries the configuration under `/etc` and a fixed list of machine
state (see
[What the arm carries into the slot](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot)).
Everything else under `/var/lib` is on the slot's root and stays there. That includes:

- the disks and firmware variables of virtual machines on libvirt's system connection, in
  `/var/lib/libvirt/images` and `/var/lib/libvirt/qemu/nvram`;
- Samba's accounts in `/var/lib/samba/private` and the folders shared from Dolphin in
  `/var/lib/samba/usershares`;
- the containers and images Podman keeps for root in `/var/lib/containers`;
- the stores of PostgreSQL (`/var/lib/postgres/data`), Radicale, maddy, Prosody, Mosquitto,
  Mumble's server, Tor, Kolibri and GNU Health, each under `/var/lib/<name>`.

After the update, each of these starts in the new slot with nothing. A virtual machine is still
listed, because its definition is under `/etc/libvirt`, but it does not start without its disk.
The data stays in the old slot, and starting the old version again from the boot menu or System
Versions finds it there. Only `/home` is shared between the slots, so what is copied into a home
folder before the update is in both.

A `carry = /var/lib/<name>` line in `/etc/kdos/update.conf` (see
[its keys](configuration.md#etckdosupdateconf)) makes every later arm copy that tree into the slot
as it is at the arm. The tree must fit in the slot, which is sized for the system and its next
version (see [The A/B layout](../04-programs/kinstall.md#the-ab-layout)). A copy that does not fit
fails the arm, and the slot is not armed. Virtual machine disks rarely fit. A carry suits an update
that keeps the data's format. A PostgreSQL cluster
opens only under the major version that made it, so across a major version, such as 18 in KDOS 0.2
to 19 in 0.3, the data moves through a dump in a home folder, the steps the release notes give. An
update in place, on a machine with one slot, keeps every server's data where it is.

<a id="the-update-path-has-not-been-run-against-a-published-tree"></a>

### No published release's update has been applied to an installed machine

`kdos update fetch` downloads what an update needs. It takes the signed ports tree and the signed
release index from the latest release, and the binhost index and
[slot image](glossary.md#slot-image) manifest through that index (see
[Publishing a release](../03-architecture/packaging.md#publishing-a-release)). A slot image is a
whole root slot published as one signed release.

**What has run.** Against the published v0.2 release these have run over the internet:

- the tree's fetch and its signature check;
- the binhost index with the binhost named;
- prebuilt installs from it.

**What has not.** v0.2's index names no slot image, so no published image exists to fetch. An
image update has been applied on an installed A/B virtual machine from a signed local stick image
and not from a release. So `kdos update apply` has not written a slot from a published release,
and how long that takes is not measured.

**Without a key.** An image built without a release key has an empty `/etc/kdos/keys/tree`, and on
it `fetch` stops before the network and reports `no-key`. With no key in `/etc/kdos/keys` the
binhost and image lanes stop the same way.

**Discover.** A Discover opened again while an update runs takes the job up through `ListJobs`
([Discover](../04-programs/discover.md#system-updates)). That path is proved against a fake daemon
in `systemjobtest`, not yet in a booted session.

### What's New does not list the /etc files an update kept

A slot that KDOS 0.2 armed holds 0.2's copy of every `/etc` file no package installed, and its
initramfs puts the new copies in place with `kdos-bootctl settle` (see
[Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)). A file
the machine changed keeps its copy, with the new default beside it as `.kdos-new`.
`kdos update notes` prints those files. The What's New page shows the release notes and not that
list.

### A one-slot v0.2 machine's update does not bring the files KDOS ships from fs/

The files KDOS ships from `fs/` (the boot scripts, `/etc/os-release`, the polkit rules) reach a
root updated in place in the `kdos-base-files` package, and `kpkg` in `kdos-kpkg` (see
[Files KDOS ships from `fs/`](../03-architecture/packaging.md#files-kdos-ships-from-fs)). Both come
in as dependencies of `kdos-tools`. v0.2's client installs no dependency a package gained, so its
in-place update leaves those files and `kpkg` at 0.2's. After the update,
`sudo kdos update install kdos-base-files` brings both in. v0.3's client installs them with
`kdos-tools`, and a machine with two slots gets them in its image.

The packages new to a release's base image are not installed by any in-place update, which takes
only what the machine holds, what those packages need and its world set. Each one is a
`sudo kdos update install` away.

### Without automatic login, a desktop that breaks only after a login is not rolled back

After an update the machine makes a [trial boot](glossary.md#trial-boot) of the new slot, and
keeps the slot only if the boot proves itself. A trial slot is kept once its boot scripts finish
and a Plasma session runs for a minute.

On a machine SDDM does not log in automatically, the login screen staying up for a minute keeps
it instead. So a release whose desktop fails only once somebody logs in is confirmed and stays.

The way back is by hand, from System Versions or `sudo kdos-bootctl try <slot>`. See
[A/B root slots](../02-user-guide/installation.md#ab-root-slots).

### The SSH server stays off after a 0.3 machine's update when its slots are separate containers

An update keeps a service you switched on switched on (see
[Services switched on](../03-architecture/boot-and-init.md#services-switched-on)). 0.3's update
client does not do this itself, so the new slot reads the old one on its first boot. When each slot
is in a LUKS container of its own, only the running one is open then, and the old slot cannot be
read. The SSH server is off on the new version, and the boot log says that the other slot cannot be
read. `sudo service enable sshd` and `sudo service start sshd` turn it back on. Updates after that
one keep it, because the client that arms them carries the choice itself.

### Why a wired card once missed its cable is not known

NetworkManager takes a wired card out of *unavailable* when the kernel tells it that a cable is
connected. Once, on the trial boot of an updated 0.3 slot in a virtual machine, it never acted on
that message: `nmcli device status` showed the card `unavailable` for the whole boot while
`ip -br link` showed `LOWER_UP`, the kernel's sign of a connected cable.

NetworkManager now asks the kernel again six seconds after it brings a card up, so a card that
missed the message connects then. A boot on which that happened has the line
`carrier: the kernel has a link that no event reported` in `/var/log/messages`. When the message
is lost on purpose (`testing/netcheck.sh`), the card connects within ten seconds, and without the
second look it never does.

What lost the message on that one boot stays unknown. It did not come back in 240 boots of a
virtual machine with the same kernel and network card, and whether a physical card can hit it is not
known. A message lost at another moment, such as when a cable is plugged in later, is not covered:
unplug the cable and plug it in again, or run `sudo service restart networkmanager`.

### Encrypted DNS does not work with a clock that is years wrong

The [encrypted DNS](../02-user-guide/administration.md#encrypted-dns) services prove who they are
with certificates, which are valid between two dates. A machine whose clock battery is dead can
start with a date years too early, when no certificate is valid. chrony cannot repair the clock, because it
finds its time servers by name. Set the clock on System Settings' Date & Time page, or turn
encrypted DNS off until chrony has set it.

### `/var`, `/opt`, `/srv` and `/usr/local` stay in the slot they were made in

The arm carries a fixed list of machine state under `/var` (see
[What the arm carries into the slot](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot))
and the paths of `carry =` lines in `/etc/kdos/update.conf`. Everything else on the slot's
filesystem stays behind: virtual machine disks under `/var/lib/libvirt/images`, a database under
`/var/lib`, Thunderbolt and fingerprint enrolments, and whatever was put in `/opt`, `/srv` or
`/usr/local`. The new version starts without them. They are still in the previous slot, and the
next update written from a release image into that slot erases them. A `carry =` line per path,
or a separate filesystem mounted there, keeps them.

### Going back does not roll back the home folder or the accounts

`/home` is shared by both slots and is never rolled back. A program on the previous version opens
what its newer release wrote: Firefox and LibreWolf refuse a profile a newer major version last
opened, and offer only to quit or to make a new profile, unless started with `--allow-downgrade`.
Firefox ESR and Thunderbird are the same major version in 0.2 and 0.3, and LibreWolf is not.

Accounts and passwords live in each slot's `/etc`, so a password changed on one version is not
the password on the other, and an account made on one is missing from the other while its home
folder is there. See
[Going back to the other slot](../02-user-guide/installation.md#going-back-to-the-other-slot).

### Per-slot kernels have been booted on virtual firmware only

Each root slot has its own kernel, and a new one is tried with a trial boot before it is
confirmed. This has been run in virtual machines and on no physical machine.

**On UEFI, in a virtual machine.** On an installed virtual machine with UEFI firmware (OVMF):

- `kdos-bootctl deploy` put slot B's kernel on the EFI partition, `try b` booted it once through
  `BootNext` and the `KDOS update trial` entry, and the boot confirmed it.
- A trial led by the menu, with `efivarfs` unmounted, booted and confirmed the same way.
- A trial boot that hung in `rcS` was reset and came back on the confirmed slot with the trial
  cleared.

**On physical firmware.** No physical firmware has run a trial. So a firmware that ignores
`BootNext`, or deletes a `Boot####` entry that is not in `BootOrder`, has not been met. By the
code it rolls every candidate back unbooted rather than looping.

**On BIOS, in a virtual machine (SeaBIOS).** Both slots boot when picked from the menu. On an
encrypted install of the two-slot layout, `kdos-bootctl try b` set a trial led by the menu: the
menu led with `Try this version (slot B…)`, slot B booted with two attempts left, and the Plasma
session confirmed it. Not run there:

- a trial that fails and falls back to the confirmed slot;
- the `linux` postinstall's appended initramfs, as no newer `linux` package exists to install.

On BIOS, a candidate kernel that dies before its initramfs runs spends no attempt, because Limine
counts nothing. The menu keeps leading with it until you pick the confirmed slot's
`/KDOS <version> (slot <X>)` entry by hand.

See [One boot through BootNext](../03-architecture/boot-and-init.md#one-boot-through-bootnext).

**Without a module list.** A root that has no `/boot/initramfs.modules` builds a new kernel's
initramfs from the module set its own initramfs carries, rather than from a list. That path has
been exercised on test archives only. See
[A new kernel](../03-architecture/boot-and-init.md#a-new-kernel).

### `kdos restarts` tells replaced code from removed code by its path

`kdos restarts` lists running processes that still use code an upgrade has replaced or removed.
It can misread one case. If an update moves a program's files to a new path, for example a new
Python's `/usr/bin/python3.13` next to a running `python3.12`, the old process reads as removed
(`"replaced": false`). `kdos-notice` then raises no restart notice for it, and it does not count
toward the command's exit status.

A library whose versioned file changes keeps working, because its soname link is checked too.

### A package built here is not counted against the root before its build

Before an install, KDOS checks that the packages will fit. `kpkg index` writes each package's
installed size as an `I:` line, and `kdos update install` refuses an install whose prebuilt
packages would not fit on the root.

A package built on the machine has no such line until it is built, so its room is checked only by
the build-space estimate. The development files restored to a package already installed are
counted only as downloads.

### The binary host cache is emptied only when asked

Downloaded packages are kept in `/var/lib/kdos/binhost`, which is on the root slot, so they take
room there. Only part of the cache clears itself:

- Each binhost index `fetch` removes the files the new index does not name.
- Every package an install or an A/B apply downloaded stays until the next release's index, as a
  [delta](glossary.md#delta) base. After an apply from the binhost that is the whole world set.

`sudo kdos update prune` removes the ones this root has installed
([The kdos command](../04-programs/kdos-command.md#kdos-update)). Nothing runs it on its own.

### The installer's copy time left strays on an A/B install, and its overall bar weighs Slot B by the live system

The installer shows an overall bar for the whole install, beside each step's own progress. During
the copies of an A/B install the time left can mislead, and during the Slot B step the bar can
too.

Each copy's byte line is right. Its time left is fitted on the copy's pace so far, and a pace that
changes partway through the copy throws it out. On a recorded A/B install of 0.3 onto a virtual
disk:

- the root copy took 74 seconds. After a few seconds of small files it reached a run of large
  ones, and the estimate charged the files left at the small files' cost, so at 25 seconds the
  line said about 62 seconds left with 49 to go;
- Slot B's copy took 45 seconds. Its first files and its large files went at up to 400 MB/s, and
  from 15 to 29 seconds it copied half a gigabyte. The line said about 17 seconds left with 40 to
  go, and stood at `about 0:00:01 left` from 21 seconds to the end.

The selftest replays eight recorded installs within its bounds: from a fifth of the copy on, a
quarter above the real time and 0.6 below it, and `0:00:01` for 4 seconds at most. This install
falls outside them at every value of each of the estimate's constants in `kinstall-core.h`, varied
alone. Its trace,
`copy.trace` from the run's `KINSTALL_COPY_TRACE`, is the evidence for a change to how the
estimate is made.

The step's share of the whole bar is set before the install, from the live tree. So with native
groups the bar spends longer in Slot B than its share says.

## Security

This section is a short list of what KDOS does not protect against. The full statement is
[What is not protected](../03-architecture/security-model.md#what-is-not-protected). In brief:

- There is no mandatory access control, no verified boot and no measured boot. Mandatory access
  control is a kernel policy that limits what even a privileged program may touch. Verified and
  measured boot check or record each piece of software as the machine starts.
- Kernel modules are signed but the signature is not enforced: root loads an unsigned module and
  the kernel only marks itself tainted.
- The live image's serial console logs `root` in without asking for a password (`agetty
  --autologin root`). An installed system's asks for a login.
- On the live image, `root` and `kdos` both have the password `kdos`. Opening `ssh` in the
  firewall starts `sshd` with those accounts as they are. Until then the image's
  `/etc/service.disabled/sshd` keeps it stopped.
- The live image logs in as `kdos` automatically. An installed system does so only when the
  installer or System Settings' Login Screen page set it.
- Disk encryption protects data at rest only, that is, while the machine is off.
- A [box](glossary.md#box) shares your home directory by default, and can therefore edit its own
  profile and widen its own compositor grant.
- A box granted `input-method` receives every keystroke on the seat.
- Membership of `wheel`, the administrators' group, is effectively root.
- An OCI base image pulled from a registry is unsigned content.
- An unsigned [pack](glossary.md#pack) mounts unless `KDOS_REQUIRE_SIG` is set, while a pack whose
  signature fails does not.
- Nothing downloads or installs updates on its own. A nightly timer
  (`/etc/kdos/timers.d/10-update-check.timer`) runs `kdos update check` over what the last fetch
  left. `kdos update fetch` and `apply`, or Discover, run only when you ask.
- `kdos-oomd`'s choice between several large processes is tested only against recorded process
  tables.

## Ports built without a feature

A [port](glossary.md#port) is one piece of software as this repository describes it: the recipe
that builds it into a package. Some ports are built with part of the upstream program switched
off or left out. This section lists them, so that a missing option or tool can be told from a
bug.

Each port, its shelf and the phase that builds it, and the recipes that are not installed at all
are in [The ports catalogue](ports-catalogue.md).

### Go has no race detector and no BoringCrypto

The race detector finds two parts of a program touching the same data at once, and BoringCrypto
is an alternative cryptography module. Both are objects upstream compiles and ships inside the
source tarball. The `go` port does not install them, so `go build -race`, `go test -race` and
`GOEXPERIMENT=boringcrypto` fail to link.

The `testdata` directories of the standard library's source are not installed either (33 MB,
including foreign ELF fixtures), so `go test std` fails. A module's own tests are unaffected.

Every other Go build is unaffected.

### GHC has no profiling libraries

GHC is the Haskell compiler. Its profiling libraries are copies of the standard libraries built
to measure where a program spends its time and memory.

The `ghc` port builds Hadrian's `release` flavour without its profiled variants, so `ghc -prof`
and `cabal --enable-profiling` fail to find the profiled `base`.

Of GHC's documentation only the `ghc(1)` manual page is installed. The User's Guide and the
Haddock pages of the shipped libraries are not. So `cabal haddock` writes pages whose references
into `base` and the other GHC libraries are plain text rather than links.

### SpatiaLite cannot load a WFS layer from a URL

SpatiaLite adds geographic data to SQLite, and WFS is a web service that serves map features.
SpatiaLite's WFS functions (`load_from_wfs`, the `ImportWFS()` SQL function and the
GetCapabilities helpers) read a local file and fail on an `http://` address.

The reason is in libxml2, the XML library they fetch through. libxml2 2.15 has no HTTP client,
and the `libxml2` port builds none of its stand-in stubs. The `libspatialite` port compiles its
proxy reset only where libxml2 has one.

Fetch the document first, for example with `curl -o layer.xml '<GetFeature URL>'`, which saves
it as `layer.xml`, and load the file.

### nmap has no `jdwp-exec` and no `jdwp-info` script

nmap is a network scanner that runs scripts against the hosts it finds. These two scripts inject
Java classes that upstream compiles and ships inside the source tarball. The `nmap` port installs
neither the classes nor the two scripts, so `--script jdwp-info` names nothing and the `default`
category runs without it.

`jdwp-inject`, which injects a class you supply, and `jdwp-version` are unaffected.

### qemu carries firmware only for its three targets' default machines

qemu emulates whole machines, and an emulated machine needs firmware to start. The `qemu` port
carries firmware for the x86_64 PC machines, aarch64 and riscv64 `virt`, and microvm, each through
its defaults and its firmware descriptors.

What that leaves out:

- The Nuvoton and ASPEED BMC boards inside `qemu-system-aarch64` stop at startup with *Could not
  find ROM image* unless `-bios` names one.
- There is no 32-bit Arm UEFI, no 32-bit x86 OVMF and no OVMF build for microvm.

The riscv64 `virt` UEFI image is upstream's rather than compiled here; see [what is not built from
source](../01-philosophy/why-kdos.md#what-is-not-built-from-source).

### A qemu guest cannot join a host bridge as an ordinary user

A bridge joins a virtual machine to the host's network as if it were another machine on it.
qemu's `-netdev bridge` option runs `qemu-bridge-helper` to set that up. The helper is installed
without its setuid bit and with no `/etc/qemu/bridge.conf`. The setuid bit is the file permission
that makes a program run as its owner, here root, whoever starts it. Without it the helper serves
only root, and only once root writes an `allow <bridge>` line in that file.

Making it setuid would add a root program to the
[setuid list](../03-architecture/security-model.md), and that is not decided.

User-mode networking through `passt` needs no privilege.

### PROJ has no transformation grids, and no port carries them

PROJ converts map coordinates from one reference system to another. Some conversions need a
grid, a data file of local corrections. A transformation that needs a grid (NAD27 to NAD83,
OSGB36, a national geoid) falls back to a ballpark one or fails, naming the grid it wanted.

proj is built with `ENABLE_CURL=OFF`, so grids are never fetched on demand either. The
transformations that need no grid are the ones the bundled `proj.db` answers exactly.

### presenterm's seven stock syntax themes are not compiled here

presenterm shows slides in a terminal and colours the code on them with syntax themes.
`base16-ocean.dark`, `InspiredGitHub`, the Solarized pair and the rest come from the serialized
`default.themedump` inside the vendored `syntect` crate, so they are not built from source in
this tree.

Their `.tmTheme` sources are in syntect's repository and not in the crate, and the only way to
swap in a rebuilt dump is a patch to presenterm's theme loading.

Its grammars, and bat's themes, are compiled here by the `bat` port.

### `ping` and `tracepath` take no internationalised host name

An internationalised host name is one with characters outside ASCII, and IDN is the scheme that
encodes it. A host name is looked up as written, so a non-ASCII name must be given in its `xn--`
form.

`iputils`, the package both tools come from, is built with `-DUSE_IDN=false`. With IDN on, both
pass glibc's `AI_IDN` to `getaddrinfo`, which [musl](glossary.md#musl), KDOS's C library,
rejects, and every lookup fails.

### Strawberry has no tag fetcher

Strawberry is a music player. Its tag fetcher fills in a song's title and artist by sending the
song's fingerprint to AcoustID and MusicBrainz, so `strawberry` is configured with
`ENABLE_TAGFETCHER=OFF`.

Its fingerprints are still taken, locally, so a moved or renamed file keeps its play counts and
ratings.

### LinuxCNC is the simulator only

LinuxCNC controls machine tools. The recipe removes the setuid bit upstream sets on `rtapi_app`
and `linuxcnc_module_helper`. LinuxCNC therefore runs its threads without realtime priority and
cannot drive a machine.

The latency histogram draws with BLT, which has no Tcl 9 support and is not a port, so it has no
menu entry.

### GTK 4 converts half-float pixels without F16C

F16C is a set of processor instructions that convert between 16-bit and 32-bit floating-point
numbers quickly. GTK 4 on KDOS does not use them. Rendering is the same; a high-bit-depth or HDR
texture costs more CPU to convert.

The cause is in the C library:

- GTK 4's F16C path is chosen at run time through a GNU indirect function (`ifunc`), and its
  configure probe needs the compiler to accept one. An indirect function is one whose
  implementation is picked when the program is loaded, to suit the processor it runs on.
- musl's dynamic loader resolves no `ifunc`, so the probe fails and `gtk4` is built without
  `HAVE_F16C`.
- Every conversion between 16-bit float and 32-bit float pixels, in GDK's memory-format
  conversions and in the GL renderer, takes the portable C loop.

No port can change this short of a C library with `ifunc` support.

### A SPICE viewer redirects only the USB devices you can already open

SPICE is a protocol for viewing a virtual machine's screen, and it can pass a USB device plugged
into your machine through to the guest. `spice-gtk` is configured without
`spice-client-glib-usb-acl-helper`, the setuid helper that opens a device node for an
unprivileged client. USB redirection from virt-manager therefore reaches only the devices whose
nodes a udev rule already gives you.

Folder sharing (phodav) and smart card passthrough (libcacard) are enabled.

### Some helper scripts import a module their package does not carry

`testing/pyimports.py` names Python helper programs that stop at their first import on a machine
without a module their recipe does not depend on. Each is a side tool, not the package's main
program:

| Port | Program | Needs |
|---|---|---|
| `bcftools` | `plot-vcfstats`, `guess-ploidy.py` | matplotlib |
| `bcftools` | `gff2gff.py` | gffutils, which is not a port |
| `libinput` | `libinput analyze`, `libinput measure`, `libinput replay` | python-libevdev, which is not a port, and python3-yaml |
| `libvirt` | `virt-qemu-qmp-proxy`, `virt-qemu-sev-validate` | python3-libvirt (which depends on libvirt itself), python3-cryptography |
| `llvm` | `opt-viewer`, `opt-diff`, `opt-stats` | python3-pygments, python3-yaml |
| `texlive` | Asymptote's `xasy` editor | python3-pyside6, numpy, and cson, which is not a port |
| `gettext` | `spit` | python3-requests |

Installing the named port by hand makes the program run, apart from the ones that need a module
that is not a port.

Two of `texlive`'s programs, `convbkmk` and `match_parens`, are Ruby scripts, and `texlive` does
not depend on `ruby`, so `kpkg needs --resolve texlive` reports `exe /usr/bin/ruby (nothing)` and
neither program starts. Installing the `ruby` port by hand (`sudo kdos update install ruby`) makes
both run.

### Features whose library has no port

The ports below are built with a feature switched off because the library or program behind it is
not in the tree. The table at the end of this entry names each port, what is off, what is missing
and why.

A missing library becomes a port when it adds something a person on this desktop would see.
OpenImageDenoise with ispc, Embree, meshoptimizer, libsrt and librist are ports for that reason.
Each one below was weighed the same way and left out, for the reason in its row. The reasons in
the table's last column mean:

- **one feature**: it serves one optional feature of one or two programs, and the program is whole
  without it;
- **hardware**: it drives devices or buses the image has no other support for;
- **vendor**: it is a closed SDK or runtime, which is not built from source (see
  [what is not built from source](../01-philosophy/why-kdos.md#what-is-not-built-from-source));
- **superseded**: upstream has stopped maintaining it, or a port in the tree does the same work;
- **service**: it talks only to a network service or an account this desktop does not run;
- **large**: it is a stack of its own, with a build system and dependencies larger than the
  feature it adds;
- **X11**: it works only on an X11 session, and the session here is Wayland;
- **rule**: it belongs to something KDOS excludes, such as systemd or SELinux (see
  [Principles](../01-philosophy/principles.md)).

Two commands, run from the repository, list what the tree itself says:

- `python3 testing/optdeps.py --claims` lists every `kfs.md` line that says a dependency is not a
  port. A `kfs.md` is the note beside a recipe that explains its flags and patches.
- `python3 testing/optdeps.py` lists every switch that turns off a feature a port does provide.

See [Testing](../05-developer/testing.md).

| Port | What is off | Missing | Why |
|---|---|---|---|
| `aalib` | The console mouse | gpm | one feature |
| `abiword` | Grammar check, thesaurus, MathML, summaries, the database, Psion and WMF importers; calendar, address-book, RDF and map fields | link-grammar, aiksaurus, gtkmathview, ots, libgda, psiconv, libwmf, Evolution Data Server, Redland, libchamplain | one feature each |
| `aircrack-ng` | The ESSID regular-expression filter | PCRE 1 | superseded |
| `alsa-utils`, `pipewire` | FireWire audio interfaces | libffado | hardware |
| `anthy-unicode` | The Emacs front end | emacs | one feature |
| `ark` | RAR, ARJ and `unar` formats beyond what libarchive reads | unrar, arj, unar | vendor (unrar's licence), one feature |
| `aubio`, `openimageio` | Manual pages | txt2man | one feature |
| `audex` | The AAC encoding profile | faac | one feature |
| `avidemux` | AV1, FAAC, Aften, DCA, Xvid and AMR encoders, VapourSynth input | aom, faac, aften, dcaenc, libdca, xvidcore, opencore-amr, VapourSynth | one feature each; dav1d decodes AV1 in every player |
| `avogadrolibs` | Space groups, symmetry and spectra plots | Spglib, libmsym, JKQTPlotter | one feature each |
| `baresip` | AMR, G.722, G.722.1 and packet-loss concealment codecs; ZRTP | opencore-amr, libg722, spandsp, gzrtp | one feature each |
| `blender` | VR, USD, MaterialX and Hydra; OSL shaders and OpenPGL path guiding in Cycles; KTX2 textures in glTF; OpenTimelineIO in the Video Sequencer | OpenXR, USD, MaterialX, OSL, OpenPGL, KTX-Software, an OpenTimelineIO release Blender 5.3 builds against | large; no OpenXR runtime exists on this image |
| `boost` | The `stacktrace_backtrace` variant | libbacktrace | one feature |
| `brltty` | The Libbraille driver | libbraille | hardware |
| `btrfs-progs` | Converting a ReiserFS volume | reiserfsprogs | superseded: the kernel has no ReiserFS |
| `calligra` | EPS import, the Matlab/Octave formula tool, `slidecompare` | pstoedit, Cauchy's M2MML, the OpenOffice SDK | one feature each |
| `cantor` | The Julia back end | julia | large |
| `ceres-solver` | METIS ordering for the sparse solvers | METIS | one feature |
| `clamav` | The mail milter | libmilter | service: no mail transfer agent runs here |
| `codec2` | The FreeDV 2020 mode | LPCNet | one feature |
| `coin` | VRML JavaScript and image textures through simage | SpiderMonkey, simage | one feature; no consumer here uses them |
| `crun` | Container checkpoint and restore | CRIU | one feature |
| `cura` | The MakerBot writer | pyDulcificum | one feature |
| `darktable` | G'MIC and Unity launcher progress | G'MIC, libunity | one feature each |
| `dasher`, `gparted` | The GNOME help | yelp-tools | one feature |
| `deja-dup` | Restoring a Duplicity backup | duplicity | superseded: new backups use restic |
| `discover`, `dolphin`, `plasma-desktop`, `kdenetwork-filesharing` | Installing software through PackageKit | PackageKit | superseded: `kpkg` and Discover's KDOS backend install software |
| `dnsmasq`, `iptables` | Connection-tracking marks and labels | libnetfilter_conntrack, libnfnetlink | one feature; nftables is the firewall |
| `dolphin-plugins` | The Subversion, Mercurial, Bazaar and Dropbox plugins | Subversion, Mercurial, Bazaar, the Dropbox client | one feature each, vendor |
| `elisa` | UPnP browsing | UPnPQt | superseded: marked broken upstream |
| `enchant` | The nuspell, Hspell and Voikko providers | nuspell, hspell, libvoikko | one feature each; Hunspell and Aspell are the providers |
| `falkon` | The GNOME keyring password plugin | libgnome-keyring | superseded: KWallet keeps the passwords |
| `fastfetch` | The VDPAU, EET, RPM, ImageMagick 6 and QuickJS probes | libvdpau, efl, rpm, ImageMagick 6, quickjs | one feature each |
| `ffmpeg` | VDPAU, sndio, CUDA, NVENC and AMF | libvdpau, sndio, the NVIDIA and AMD SDKs | X11, vendor |
| `fluidsynth` | The MidiShare driver | MidiShare | superseded |
| `freecad` | Point clouds | PCL | large |
| `freedoom` | The PDF manuals | asciidoctor-pdf | one feature |
| `gcc-arm-none-eabi`, `gcc-avr`, `gcc-riscv64-unknown-elf` | Graphite loop optimisations | isl | one feature |
| `gdb` | CTF traces, source highlighting through GNU source-highlight, Intel Processor Trace, AMD GPU debugging, debuginfod | babeltrace, source-highlight, libipt, amd-dbgapi; elfutils is built without debuginfod | one feature each, vendor; Pygments colours the source |
| `ghostwriter` | The MultiMarkdown exporter | MultiMarkdown | one feature; cmark and pandoc export |
| `gimp` | MNG, WMF and ILBM files; JavaScript and Lua plug-ins; full dashboard backtraces | libmng, libwmf, libilbm, gjs, lua-lgi, libbacktrace | one feature each |
| `git` | `git svn` and `git cvsserver`, which are removed from the package | Subversion's Perl bindings (SVN::Core); DBI with DBD::SQLite | one feature each |
| `glabels` | GNU Barcode and IEC 16022 symbologies; the Evolution address book | GNU Barcode, libiec16022, Evolution Data Server | one feature each; QR comes from qrencode |
| `gmsh` | CGNS, Mmg remeshing and PETSc solvers | CGNS, Mmg, PETSc | large |
| `gnucash` | The SQL back ends, online banking and online price quotes | libdbi, AqBanking, Finance::Quote and its Perl modules (JSON, LWP, HTML::TreeBuilder, DateTime) | one feature each; XML books are built |
| `gnumeric` | Psion and Paradox import, the database plug-in | psiconv, pxlib, libgda | one feature each |
| `goldendict-ng` | EPWING dictionaries | libeb | one feature |
| `gthumb`, `darktable`, `gtk3`, `gtk4` | The display profile in the image viewers; printer colour profiles in GTK's print dialog | colord | one feature: KWin applies a display's ICC profile itself |
| `gvfs` | Approving a WebDAV server's untrusted certificate; Windows network discovery | gcr, wsdd | one feature each; `network://` lists what Avahi finds |
| `ifcopenshell` | COLLADA and USD output, the RocksDB cache | OpenCOLLADA, USD, RocksDB | large |
| `imagemagick` | Liquid rescale, Ultra HDR, MagickCache; the PostScript base-35 font names (`Helvetica`, `Times-Roman`, …) | liblqr, libultrahdr, MagickCache, URW base-35 fonts | one feature each; the Liberation fonts are metric-compatible under their own names |
| `iperf3` | SCTP tests | lksctp-tools | one feature |
| `itinerary` | The vector map of a trip | maplibre-native-qt | one feature |
| `k3b`, `scummvm`, `vlc` | Musepack audio | libmpcdec | one feature |
| `kate`, `dolphin`, `discover`, `plasma-workspace`, `plasma-welcome`, `kmail`, `akregator`, `pim-sieve-editor` | The telemetry settings and usage reports | KUserFeedback | service |
| `kcrash` | The crash dialog | DrKonqi | one feature; a crashed program is restarted |
| `kdeconnect` | Remote input from the phone on X11 | libfakekey | X11 |
| `kdepim-runtime` | The EteSync resource | libetebase | service |
| `kdesdk-kio` | The `perldoc:/` worker | Pod::Parser | one feature |
| `kdev-python` | Style checking | pycodestyle | one feature |
| `kfilemetadata` | AppImage metadata | libappimage | one feature |
| `kget` | The MMS stream plugin | libmms | superseded: no release since 2014 |
| `kimageformats` | JPEG XR | jxrlib | one feature |
| `kinfocenter` | The X Server and GLX pages | `xdpyinfo`, `glxinfo` | X11 |
| `konsole` | The Kapsule container profiles | Kapsule | one feature |
| `kosmindoormap` | Routing inside a building | recastnavigation | one feature |
| `kpty` | A login record for each terminal | libutempter | one feature |
| `ktexteditor` | `.editorconfig` files | EditorConfig | one feature |
| `kstars` | A close view of a planet and its moons ("View in XPlanet") | xplanet | one feature |
| `kstars`, `libindi` | PixInsight's XISF picture format | libXISF | one feature; pictures are written as FITS |
| `kup` | Versioned backups with `bup` | bup | one feature; restic keeps versions |
| `ldns` | A default DNSSEC trust anchor: `drill -S` needs `-k` | `/etc/unbound/root.key` (unbound, dns-root-data) | one feature |
| `libbluray` | AACS-encrypted discs; BD-J menus | libaacs, Apache Ant | vendor (keys), large (a JDK under ffmpeg) |
| `libcap-ng` | `cap-audit` | libaudit | one feature; no audit daemon runs here |
| `libgpod` | The SCSI path for older iPods | sg3_utils | hardware |
| `libheif` | The rav1e, kvazaar, uvg266, VVC and OpenJPH codecs | rav1e, kvazaar, uvg266, vvdec, vvenc, OpenJPH | one feature each |
| `libiscsi` | iSER transport | rdma-core | hardware |
| `libisofs`, `libisoburn` | Jigdo templates | libjte | one feature |
| `libmysofa` | `mysofa2json` and the tests | CUnit | one feature |
| `libnice` | UPnP port mapping | gupnp-igd | one feature |
| `libsigrok` | VISA, GPIB and IEEE 1284 instruments | librevisa, libgpib, libieee1284 | hardware |
| `libtiff` | LERC compression | lerc | one feature |
| `libvips` | GIF save through cgif, Ultra HDR, NIfTI, OpenSlide and quantizr | cgif, libuhdr, niftilib, OpenSlide, quantizr | one feature each |
| `libvirt` | The `iscsiadm` storage back end | open-iscsi | one feature; `iscsi-direct` is built |
| `libwacom` | `libwacom-show-stylus` | pyudev, python-libevdev | one feature |
| `libxfce4ui` | Startup notification and the system information pane | startup-notification, libgtop | one feature each |
| `linuxcnc` | The latency histogram | BLT | one feature |
| `lmms` | Carla and sndio | Carla, sndio | one feature each |
| `lokalize` | Translating an ODF document | translate-toolkit | one feature |
| `ltrace`, `lvm2`, `gettext`, `nbdkit` | SELinux and Smack labels | libselinux, Smack | rule |
| `luanti` | The Redis map database | Redis | one feature; SQLite stores the worlds |
| `mbpoll` | GPIO RTS control | libpiduino | hardware |
| `mpv` | Colour ASCII output, VapourSynth, JavaScript scripts, CUDA | libcaca, VapourSynth, mujs, CUDA | one feature each, large, vendor; Lua scripts run |
| `mumble` | Remote control over Ice | ZeroC Ice | one feature |
| `nbdkit` | The libblkio, libguestfs and VDDK plug-ins; USDT probes | libblkio, libguestfs, VMware VDDK, systemtap | large, vendor |
| `net-snmp` | The process-table regular-expression match | PCRE 1 | superseded |
| `netgen` | Python type stubs | pybind11-stubgen | one feature |
| `ntfs-3g` | Boot geometry from `libhd` | hwinfo | one feature |
| `obs-studio` | The browser source and What's New panel, `obs-websocket`, WebRTC output, AJA, DeckLink, NVENC, sndio | CEF, websocketpp, libdatachannel, the AJA, Blackmagic and NVIDIA SDKs, sndio | large, one feature each, vendor |
| `opencascade` | Image export through FreeImage | FreeImage | one feature |
| `openimageio` | Ptex, Ultra HDR, OpenJPH, RED R3D and Nuke | Ptex, libuhdr, OpenJPH, the R3D SDK, the Nuke SDK | one feature each, vendor |
| `opensc` | The German eID's PACE channel and `npa-tool` | OpenPACE | one feature |
| `opensubdiv` | The Ptex, CUDA and OpenCL back ends | Ptex, CUDA | one feature, vendor |
| `orca` | Mouse review | libwnck | X11 |
| `perf` | libpfm4 event names, CTF output from `perf data`, USDT probes | libpfm4, babeltrace2, systemtap | one feature each |
| `picard` | Installing plug-ins from git | pygit2 | service |
| `pipewire` | ROC streaming, LC3plus, LDAC decoding, spandsp | roc-toolkit, lc3plus, an LDAC decoder, spandsp | one feature each |
| `plasma-keyboard` | Haptic feedback | feedbackd | hardware |
| `powerman` | Genders node lists and TCP wrappers | genders, tcp_wrappers | one feature, superseded |
| `printrun` | `pronterface` and `plater`, the wx front ends | pyglet, puremagic | one feature; `printcore` and `pronsole` run |
| `profanity` | OTR encryption | libotr | superseded: OMEMO is built |
| `python3-meshtastic` | `mesh-analysis`, the web dashboard over a node's log | dash, dash-bootstrap-components, plotly, pyarrow | large; the `meshtastic` command is whole without it |
| `python3-nbconvert` | The web-PDF exporter | Playwright | large; the LaTeX PDF exporter runs |
| `python3-pyqt5` | The QtBluetooth, QtNfc, QtLocation, QtPositioning, QtSensors, QtWebChannel, QtRemoteObjects, QtTextToSpeech, QtXmlPatterns, QtQuick3D and QtWebKit bindings | those Qt 5 modules | one feature each |
| `qemu` | The manual pages, and rutabaga's gfxstream 3D | sphinx_rtd_theme, rutabaga_gfx | one feature each; virgl 3D (`virtio-vga-gl`, Venus) is built |
| `qgis` | GRASS, Oracle and SAP HANA | GRASS GIS, the Oracle and SAP client libraries | large, vendor |
| `qt6-qtquick3d` | Timeline animations in `balsam` imports | Qt Quick Timeline | one feature |
| `qt6-qtspeech`, `webkitgtk`, `webkitgtk6` | The Flite engine and Spiel; gamepads in WebKit | Flite, Spiel, libmanette | one feature each; speech-dispatcher is the engine |
| `qutebrowser` | The Brave ad-block engine | python-adblock, tldextract | one feature; the host-list blocker works |
| `recoll` | CHM files | libchm | one feature |
| `rmpc` | The visualiser pane | cava | one feature |
| `samba` | Snapper snapshots, GlusterFS, CephFS, FAM, DMAPI, LTTng, `winexe` | snapper, GlusterFS, Ceph, FAM, DMAPI, LTTng, a mingw cross-compiler | large, service |
| `satdump`, `sdrangel`, `urh` | SDRplay, Aaronia and XTRX radios | the SDRplay API, the Aaronia RTSA SDK, libxtrx | vendor, hardware |
| `skopeo` | Sequoia signatures | podman-sequoia | one feature; GnuPG signing is built |
| `slang` | The PCRE module | PCRE 1 | superseded |
| `smplayer` | The MPlayer back end | MPlayer | superseded: mpv is the player |
| `solid` | Naming a music player as one | media-player-info | one feature |
| `sonnet` | The Hebrew and Finnish spelling engines | Hspell, Voikko | one feature each |
| `subtitlecomposer` | Speech recognition | PocketSphinx | one feature |
| `texlive` | `xindy` | clisp | large |
| `texstudio` | The embedded terminal | QTermWidget | one feature |
| `thunderbird` | The RLBox WebAssembly sandbox | wasi-sdk | large |
| `timg` | OpenSlide images | OpenSlide | one feature |
| `tor` | Encrypting a relay's offline master key with scrypt (`tor --keygen`), and opening one encrypted that way | libscrypt | one feature |
| `viking` | Map rendering through Mapnik | Mapnik | large |
| `vlc` | RTSP through live555, FireWire capture, SMB shares, Icecast output, teletext, ARIB subtitles, Kate and Tiger subtitles, the visualisations, UPnP and mDNS discovery, CDDB, AV1 encoding, the shine, DCA, Tremor, Daala, OpenAPV, BPG, x262 and FluidLite codecs | live555, libdc1394, libraw1394, linsys, libdsm, libsmb2, libshout, zvbi, aribb24, aribb25, libkate, libtiger, goom, projectM, vsxu, libupnp, microdns, libcddb, aom, shine, libdca, tremor, daala, openapv, libbpg, x262, FluidLite | one feature each, hardware |
| `vorbis-tools` | Kate streams | libkate | one feature |
| `w3m` | X-Face headers | compface | one feature |
| `wcslib` | PGPLOT plotting | PGPLOT | one feature |
| `weechat` | PHP and JavaScript scripts | PHP's embed library, V8 | large |
| `wireshark` | cpuinfo, and the AMR, G.729, iLBC and spandsp RTP decoders | cpuinfo, opencore-amr, bcg729, libilbc, spandsp | one feature each |
| `wv` | Embedded Windows Metafile pictures | libwmf | one feature |
| `xastir` | Speech | festival | one feature |
| `xournalpp` | A stack trace in the crash log | cpptrace | one feature |
| `yosys` | `show` without `-viewer` | xdot | one feature |
| `zint` | The GS1 Syntax Engine | libgs1encoders | one feature; zint checks GS1 data with its own rules |

## Building

These gaps concern people who build KDOS from its source: what the build proves about its own
result, what has been measured, and where the build's shortcuts stop.

### The base's run-time needs are proved only for packages installed since they were recorded

A package's run-time needs are the other things that must be installed for its programs to run.
The base image is trimmed to a chosen set of packages, and these records are what proves that
nothing a kept package needs was trimmed away. This entry says how far that proof reaches today.
The mechanism is described in [Run-time needs](../03-architecture/packaging.md#run-time-needs).

When `kpkgadd` installs a package, it records what the package's files need at run time:

- sonames, the names its programs ask for shared libraries by;
- `#!` interpreters, the programs its scripts name on their first line;
- QML and Python imports;
- the recipe's `runtime =` line.

Each recorded need is called an edge. During the image build, `087_gates.sh` runs
`imageset.py --verify`. That check, the gate, fails the image when a kept package's edge is met
only by a package the trim dropped.

A package installed before the records existed has none. The gate counts such a package as
unmeasured, not as failed. The gate therefore proves nothing about a build tree until its packages
have been installed again. In the build tree measured for this page, every package is still
unmeasured.

Scanning that tree with `kpkg needs --scan` instead finds the base's Python imports all met inside
the base. Its QML imports are met inside the base apart from modules no package installs, which
the gate counts and does not fail, and which `kpkg needs --resolve` prints as `(nothing)`, exiting
1:

- modules a program registers in its own process: KWin's `org.kde.kwin` (in `kwin`,
  `kdeplasma-addons`, `krohnkite` and KDOS's KWin effects and scripts), plasma-keyboard's
  `org.kde.plasma.keyboard` and plasma-setup's `org.kde.plasmasetup`;
- Qt Design Studio's `HelperWidgets` and `StudioTheme`, imported by the `designer/` files of
  `qt6-qtdeclarative`, `qt6-qtgraphs` and `qt6-qtquick3d`, and Qt Quick 3D's lightmap viewer's
  `LightmapFile`;
- `org.kde.newstuff.core`, which `knewstuff`'s `QuestionAsker.qml` imports and no `qmldir`
  declares;
- `QtSystemInfo`, which `qt6-qtmultimedia`'s `Video.qml` names only inside a `/* */`
  documentation comment: the scan reads every line that begins with `import` and does not skip
  comments, so `kpkg needs --resolve qt6-qtmultimedia` prints `qml QtSystemInfo (nothing)`.

Two edges are not met inside the base:

- `libisoburn`'s `xorriso-tcltk` runs `#!/usr/bin/wish`, and Tk is not in the base (linkcheck,
  the check of what each program in a built tree reaches for, fails the same script).
- Mesa links `libclang-cpp`. That Mesa is a package built from an older recipe. The current
  recipe links no `libclang-cpp`.

`kdeplasma-addons` in that tree also links two Qt WebEngine libraries, which its current recipe
does not. Those edges are met, because Qt WebEngine is in the base as a dependency of `skanpage`.

Some needs leave nothing in a package's files for the records to find. The records cannot see:

- QML compiled into a program's resources, which is most of an application's QML;
- a library opened with `dlopen()`, the call a running program uses to load a library by name, or
  a plugin found by searching a directory, that no recipe names in `runtime =`;
- a Python import inside a submodule, behind `try:`, through a `.pth` directory, or of a module
  installed after the program that imports it;
- a module a host program registers in its own process, such as KWin's `org.kde.kwin`, which the
  gate counts as met by nothing rather than failing.

A port under `ports/buildonly` that such an import needs reaches a prebuilt install only when the
importing recipe names it in `runtime =`. `testing/pyimports.py` lists every import in a built
tree that would miss it. The imports a program reaches when it starts, or through a documented
feature, are already named in their recipes' `runtime =` (gnuradio, uhd, spyder, toot, matplotlib,
deluge, calibre, ocrmypdf, picard, python3-lsp-server, scikit-build-core).

### No boot is timed per codec

The base ISO, the image you download and boot, is compressed, and the compression method (the
codec) decides both how large the image is and how fast it unpacks at boot. The size side has
been measured. The boot-time side has not.

`110_iso.sh` fails a base ISO over 2,040 MiB. That limit is the gate. A base ISO with Orca,
BRLTTY, plocate, ISO Image Writer and Adwaita measures about 1,700 MiB (1,699 MiB measured) in the
default zstd:19 (see [The codec](../05-developer/build-system.md#the-codec)). That is about
340 MiB under the gate. The figure counts the noto-fonts-extra that `ports/base` also names
(Indic and Southeast Asian scripts, 13 MB unpacked, 2.9 MB as an xz package).

The build gives three handles on the size:

- The ledger `088_ledger.sh` writes names the largest packages and why each is there.
- `KDOS_ISO_COMP=xz-bcj` is about 100 MiB smaller.
- `KDOS_ISO_GATE=0` builds the same image as a developer one, which may exceed the limit.

The codec was chosen from decompression measured on one core, not from a boot to Plasma timed
under QEMU. Whether xz-bcj boots within 10% of zstd is therefore not known.

### An image update has not installed a whole package into a slot

A [facet](../03-architecture/packaging.md#facets) is one class of a package's files: what it
needs to run, what is needed to build against it, or its documentation. `017_stage.sh` strips
every package of the base to its run-time facet. The v0.2 ISO was built and booted that way, with
`FACETS=run`.

A machine can keep a package whole, with all its facets. An image update then installs that
package whole again in the [slot](glossary.md#root-slot) it writes. It does so after the world
step, the part of an image update that installs what the new image lacks from the machine's world
set (`/var/lib/kdos/world`, the packages installed on purpose). That path has been planned by the
dry run of the self-test (`testing/selftest.sh`) only. No image update has yet run it into a slot.

One consequence of stripping is known. A program that `dlopen()`s an unversioned `lib<x>.so`
finds nothing once the development link is gone. No program in the base links one by `DT_NEEDED`,
the entry in a program that names a library it must be loaded with.

### Build times and snapshot sizes are measured for part of the build only

The build runs in phases, and it can save a snapshot of the tree after a phase so that a later run
restores it instead of building it again. This entry says which of the build's costs have been
measured.

The thirteen phases under `script/phases/` and the ports tree filed on
[shelves](glossary.md#shelf) pass [preflight](glossary.md#preflight), `testing/phaseclosure.py`
and the self-test (see the ports tree under
[Host and packaging](status.md#host-and-packaging) in Status). A phase's progress is the names in
its lists (`packages.d/*.txt`, or `packages.txt`) that `ls build/fs/var/lib/kpkg/db` also shows.

Build times are measured. `build/snapshots/timings.json` is the only record of how long a port
took to build. It holds step times for every phase from `00_cross` to `70_image`, and every port
in the package phases has a figure; see [Build times](../../kfs/17-appendices/sbu.md). They were
all measured on one build machine, so they show what each port costs relative to the others, not
how long it will take on yours.

Snapshot sizes are not. How much disk a complete set of snapshots takes has not been measured.
Layered snapshots have been measured only on a synthetic ten-phase tree, where they came to 23%
of full ones.

A run writes snapshots only when given `--snapshot` or the `S` of the picker, the menu a build
opens before it runs anything. Every phase up to `50_desktop` then takes one, the first of each
path whole and the rest as layers. `60_kernel` and `70_image` leave `KDOS_SNAPSHOT_PATHS` empty in
their `phase.env`, so they are re-run instead of restored.

### Some command-line programs build after Qt

A port builds in the phase its whole dependency closure allows. The closure is everything the
port depends on, plus everything those ports depend on in turn. Some closures reach further than
the program does, so a program that only ever runs in a terminal can wait for a graphical toolkit
to build first.

Each of these builds in `43_toolkits`, after GTK and Qt, for its own reason:

- `podman`, and `distrobox` with it, because `podman` depends on `gpgme`, `gpgme` on `gnupg`,
  `gnupg` on `pinentry`, and `pinentry` on `qt6-qtbase` and two KDE Frameworks for its dialog. A
  terminal-only `pinentry` would cut that chain.
- `qemu`, and `libvirt` with it, because `qemu` depends on `gtk3` and `vte3` for its display
  window. Only a `qemu` built without that display could build earlier.
- `sane-backends`, because it depends on `poppler`, which depends on `qt6-qtbase` and on `gpgmepp`.
  Cutting that chain takes a `poppler` without its Qt binding and its signature support.

`kdos-tools` builds in `42_graphics` because `kbd` depends on `libxkbcommon`, which the graphics
stack provides. A build that stops before those phases has none of them.

### The bootstrap installer is compiled once per tree

`kinstall`, the installer, is built in two places, and only one of them notices when its source
changes.

The `kinstall` on the image and on the binhost is the `kdos-installer` package. `41_system` builds
it, and rebuilds it whenever its [recipe hash](glossary.md#recipe-hash) moves, an edit to
`kinstall-core` or `catalogue.c` included.

`10_bootstrap`'s `130_kinstall.sh` compiles the same program for the trees before `41_system`, and
the package adopts the file it installs. That step is skipped whenever
`build/mark/bootstrap/kinstall` exists, whatever changed. Those early trees therefore keep the
installer they were built with until one of two things happens:

- the mark is removed;
- `--steps 10_bootstrap:130_kinstall.sh` names the step, which sets `KDOS_REPLAY=1` for it.

### The package store keys only what a port declares

The package store saves built packages so that a later build can install one instead of compiling
it again. With `KDOS_PKG_STORE=1` a port is installed from `build/pkgstore` when its key matches
(see [The package store](../03-architecture/packaging.md#the-package-store)). A package is reused
wrongly when something it was built from changes and the key does not.

The key covers the recipe, the environment, the bootstrap phases and the exact bytes of every
declared dependency and of the base toolchain. A stored package's entry also holds an `X:` line
for each package its ELF files (its compiled programs and libraries) link without the recipe
declaring it. A lookup re-checks each of those against the package installed. The key does not
cover:

- **A dependency the build detected by itself and did not link.** A configure script that switches
  a feature on because it found a header, a `pkg-config` file or a tool, a plugin opened with
  `dlopen`, or a static library leaves no `DT_NEEDED` entry. A change to that port therefore
  reuses a package built against the old one.
- **Files under `fs/`.** The overlay reaches the tree through `10_bootstrap` and later syncs. Only
  `fs/etc/passwd`, `group` and `ld-musl-x86_64.path` are in the salt, the term of the key hashed
  from the bootstrap phases' scripts and the recipes of the ports they name.
- **Side effects outside `$PKG`.** A `postinstall.sh` runs on a store hit as on a build. Anything
  a `build.sh` writes into the live tree rather than the package is not in the stored package, and
  does not happen on a hit.
- **Caches under `$HOME`.** A build that reads `.cargo`, `.cache` or a similar directory under the
  build's `HOME` (`/var/tmp/kdos-home`) depends on what an earlier build left there, which no key
  names.

A release build uses `KDOS_PKG_STORE=0` or `check`. `check` rebuilds every hit and reports a
difference in `build/logs/pkgstore-check.log`.

### Built packages still carry debug information

No port is to ship DWARF, the debugging information a compiler writes when it is given `-g` (see
[Debug information](../05-developer/writing-ports.md#debug-information)), and
`testing/debuginfo.py` measures what a built tree carries. The recipes of `gcc`, `go`, the three
bare-metal compilers, `libexif`, `lirc`, `sysklogd` and `psmisc` remove theirs. Measured with
`make debuginfo` over the full v0.3 build tree, the rest is:

- **About 2.3 MB in 41 base packages**, among them `mpfr`, `btrfs-progs`, `coreutils`, `musl` and
  `python3`. None of it is their own code's: it is the DWARF of the `libgcc.a` pieces they link,
  the CPU feature probe and the soft-float and unwinder routines. A package built against a
  `libgcc.a` that carries DWARF keeps it until it is rebuilt against the one `gcc`'s port strips.
  A build from empty never has it, because `10_bootstrap` strips its own `libgcc` as well.
- **About 15.4 MB in 105 packages outside the base.** `rust` carries 4.2 MB in `rustc` and
  `rustdoc`, `guile` 1.5 MB in its compiled Scheme objects (`.go` files) and `lrzsz` 1.2 MB; no
  other package carries more than 0.8 MB, and many carry only the same `libgcc` pieces.

Because of them, `70_image`'s `087_gates.sh` prints `debuginfo.py`'s table as a report and does not
stop the image, and `make debuginfo` exits 1 on a full tree.

### The kernel package differs between two builds of the same tree

Every package but three is byte-identical when rebuilt (see
[Reproducible packages](../03-architecture/packaging.md#reproducible-packages)). The kernel
package, `linux`, is one of the three;
[`python3`](#python3-differs-between-two-builds-of-the-same-tree) and
[`libcamera`](#libcamera-differs-between-two-builds-of-the-same-tree) are the other two.

`linux` pins its version string, its build user and host and its module-signing key. It signs each
module with ECDSA, a signature scheme that draws a fresh random number for every signature. Every
module's appended signature therefore differs between two builds, and `kpkg verify --repro linux`
reports them. Whether anything else in the package differs has not been measured.

### `python3` differs between two builds of the same tree

`python3` is built with profile-guided optimisation (`--enable-optimizations`): an instrumented
interpreter runs a training workload from CPython's own test suite, `-m test --pgo`, and the
interpreter is compiled again from the execution counts that run leaves. GCC decides from those
counts which code it optimises for speed and which for size, how it lays out branches and what it
inlines, and the counts are not the same from one run to the next, so two builds of the same
recipe in the same tree give a different `libpython3.14.so.1.0` and `libpython3.14.a` and
different extension modules under `lib-dynload`. What moves the counts:

- Python's string hash seed, drawn at random in every process;
- address-space layout randomisation, which moves every object and with it the collisions in
  every table keyed by an object's identity;
- the counts the build's own programs add before the training run (`Programs/_freeze_module` and
  `_bootstrap_python` freezing modules, the `sysconfig`, `platform` and build-details steps),
  which `make` runs in parallel with each other and with the compiler;
- the test cases that start a thread, spawn a subprocess, give a temporary file a random name, or
  read the clock or the load average.

The counters themselves do not race: configure compiles the instrumented build with
`-fprofile-update=atomic`. `python.o` and the objects in `libpython3.14.a` differ for one more
reason, GCC's random names for the `.gnu.lto_*` sections of a fat LTO object, since the recipe
passes no `-frandom-seed`.

Pinning these five (`PYTHONHASHSEED=0`, `setarch -R`, the counts deleted between the instrumented
build and the training run, those test cases left out of the training run, `-frandom-seed`)
narrowed the difference between two measured builds to `libpython3.14.so.1.0` and
`libpython3.14.a`, whose counts in float formatting and parsing (`Python/dtoa.c`) and in
dictionary and set lookups still moved; `python.o` and the extension modules came out the same.
The recipe pins none of them.

Two things follow. `kpkg verify --repro python3` fails, and a build with `KDOS_PKG_STORE=check`
logs `python3` whenever it rebuilds it over a stored entry. And under `KDOS_PKG_STORE=1` a build
that rebuilds `python3` misses the [package store](../03-architecture/packaging.md#the-package-store)
for every port whose `depends` closure reaches it, because each of their keys names `python3`'s
package hash; through `ninja`, `meson`, `cmake` and the `python3-*` ports, that is most of the
tree. The other way to a reproducible package, not tried, is to build without
`--enable-optimizations` and with `-frandom-seed`, for a slower interpreter.

### `libcamera` differs between two builds of the same tree

`libcamera` signs its IPA modules, the image-processing plugins its camera pipelines load, with an
RSA key its build generates afresh (`utils/gen-ipa-priv-key.sh`, which runs `openssl genpkey`),
and compiles the matching public key into `libcamera.so`. Two builds of the same tree therefore
differ in the library and in every module's `.so.sign` file, and `kpkg verify --repro libcamera`
reports them. The build has no option that takes a key from outside, as `linux` takes its
module-signing key from `build/keys/`; without `openssl` it signs nothing, and libcamera then runs
every IPA module isolated in a process of its own.

### Kernel headers are not a package of their own

The kernel's user-space API headers are the files under `/usr/include` that a program is compiled
against when it talks to the kernel. They ship in the `linux` package, in its `dev` facet, beside
the kernel and its modules.

A machine's first build from source restores that facet by downloading and installing the whole
kernel package again, about 190 MiB, even for a program of a few kilobytes (see
[Building here](../03-architecture/packaging.md#building-here)). The reinstall keeps every
unchanged file in place and leaves the [ESP](glossary.md#esp) untouched, so it costs the download
and nothing else.

A `linux-headers` port would take the headers out; there is none.

## Sources and publishing

These gaps are about the upstream source files every port is built from, where they are kept, and
what may be published or pushed.

### The source archive has one public location

The [source archive](glossary.md#source-archive) holds the upstream sources the recipes name.
Those sources live only as release assets on `kunaldawn/kdos`.

If it cannot be reached, `make fetch`, the command that downloads every source, falls back to
each recipe's upstream URL. That works only while upstream still serves the exact file.

`KDOS_SOURCES_BASE` can point `make fetch` at another copy laid out the same way, and nothing
publishes such a copy. See [Developing](../05-developer/developing.md#where-sources-come-from).

### Joining the offline ISO is untested on Windows and macOS

A release gives commands to join the parts of the
[full offline ISO](../03-architecture/packaging.md#the-offline-media) on Linux, macOS and Windows.
Only the Linux ones, by hand and through `kdos-get-full.sh`, are run by KDOS's own tests. The other
two use the systems' own tools (`cat` and `shasum`; `copy /b` and `certutil`) and have not been run
on those systems.

Nothing has to be joined to install without a network: the application volumes hold the same
packages and go onto a stick as they are downloaded.

### Some packages may not go on sold media

Seven packages in the [binhost](glossary.md#binhost) are under terms that forbid commercial
distribution. An image or a medium that is sold must leave them out:

- `libretro-snes9x`: the Snes9x licence forbids commercial distribution.
- `libretro-genesis-plus-gx`: its licence forbids selling it or using it in a commercial product.
- `7zip`: its RAR decoder is under the unRAR licence, which forbids charging a fee for
  distributing it.
- `devilutionx`: the Sustainable Use License allows distribution "only if you do so free of charge
  for non-commercial purposes".
- `sideband`: under CC BY-NC-SA 4.0 and CC BY-NC-ND 4.0.
- `celestia-content`: part of its textures is under CC BY-NC-SA 3.0 and CC BY-NC 3.0 IGO.
- `sauerbraten`: three of its interface images (`guioverlay.png`, `guiskin.png`, `guislider.png`)
  are under CC BY-NC-SA.

`mafft`'s ViennaRNA-based extensions (`license.extensions`) ask that anyone including them in a
commercial product contact their authors first.

The installation medium carries the first three, since `ports/base` names them, so a copy of the
ISO that is sold must be built without them. The other four reach only a medium that also carries
the binhost, which the [offline media](../03-architecture/packaging.md#the-offline-media) do. Their
`LICENCES.txt` names all seven, from the list in `ports/noncommercial`, and there is no switch that
builds an offline medium without them. The spec sheet on kdos.dev lists every component of the ISO
whose licence limits passing it on, read from `ports/base` by `script/site/mksite.py`, which stops
on a licence of the ISO it has not classified.

### Firefox ESR and Thunderbird carry Mozilla's names without its permission

Both ports are built with `--enable-official-branding`, so the browser and the mail program carry
the Firefox and Thunderbird names and logos, with KDOS's patches applied. Mozilla's trademark
policy asks that a modified build distributed under those names have its permission, and KDOS has
none. Built without that flag, the two ports carry Mozilla's unbranded names and artwork instead.

### A clone does not check what it pushes unless you enable the hook

A git hook is a script git runs at a set moment. `script/hooks/pre-push` is one that runs before a
push and can refuse it. It runs only after `git config core.hooksPath script/hooks`, a command
that tells your clone to use the hooks in that directory. It refuses a push that:

- breaks the ports layout (a recipe not exactly one listed shelf down, a name held by two ports,
  a reserved or port-named shelf);
- adds or changes a `.patch` or `.diff` under `ports/` or `src/` that has no `Subject:` line saying
  what it changes;
- leaves either book failing `testing/docscheck.sh` or `testing/kfscheck.py`, a stale recipe stamp
  included, which `make book-stamp` or `make book-data` refreshes;
- leaves `README.md` different from what `make site` writes from `site/home.md`
  (`script/site/mksite.py --check`);
- names a source hash the archive does not hold;
- adds a line to `ports/sdk.idx` that pins an SDK its release does not hold.

Without the hook, a push can carry any of these:

- a layout no build resolves;
- a patch *KDOS from Scratch* cannot describe;
- a book or README that does not match the tree;
- a source nobody has published, after which every other clone's `make fetch` depends on upstream
  still serving that file;
- an SDK pin that names a file no release holds.

GitHub runs the tree checks on every push and pull request
([Continuous integration](../05-developer/testing.md#continuous-integration)), so the first four
of the hook's checks are marked on the commit once it is pushed. That run refuses nothing, and it
cannot check the archive or a release's files. An unpublished source or SDK is caught only by the
hook.

Turning the hook on has a cost. Setting `core.hooksPath` replaces `.git/hooks` as a whole, so
git-lfs's hooks, or any other hooks installed there, stop running in that clone.

Even with the hook on, some things get through or are refused that you might not expect:

- **The layout check reads only the commit each pushed branch or tag points at**, not every commit
  between it and the remote. A commit in the middle of a push that breaks the layout therefore
  passes when a later one repairs it. Preflight is what checks the working tree.
- **The book checks read the working copy, not the pushed commit**, so they speak for the pushed
  commit only when that commit is what is checked out.
- **A push that adds a new source hash is refused when the archive cannot be reached**, or answers
  anything but 200 or 404, because the missing source cannot then be ruled out. Such a push made
  offline needs the archive bypass below.
- **Every push is refused while `KDOS_SOURCES_BASE` is empty or names a local directory**, unless
  the archive bypass is set, since neither can confirm that a source is published.

Each check has its own bypass for one push, which leaves the others in force. Set
`KDOS_SKIP_LAYOUT_CHECK=1`, `KDOS_SKIP_PATCH_CHECK=1`, `KDOS_SKIP_BOOK_CHECK=1` or
`KDOS_SKIP_PUBLISH_CHECK=1` in front of `git push`. The book bypass covers the README check as
well, and the publish bypass covers the source and SDK checks together.

### An offline `kdos rebuild` from the medium has not been run to the end

`kdos rebuild` builds KDOS again from the sources carried on an installation medium, so that no
network is needed. Its checks and its set-up are in place. The whole build has not been run this
way.

A stick built with `KDOS_ISO_SOURCES=1` carries, under `sources/`:

- the ports tree (`/ports` without its dot-directories, so every fetched source beside its
  recipe);
- `src/`, `script/` and `fs/`;
- the top-level `Makefile` and `Dockerfile`;
- `sources/binhost` when the build wrote one.

A `sources/SOURCES` stamp records the number of ports, the size and the build time, and
`kdos rebuild` prints it before it starts.

`kdos rebuild` refuses a tree that lacks `script/kdosbuild.sh`, `ports/core`, `fs/etc` or the
orchestrator's sources under `src/devtools/kdosbuild`. The orchestrator is the program that runs
the build. `kdos rebuild` then copies the tree somewhere writable and runs the orchestrator there
with `KDOS_WORKSPACE` naming the copy. `script/env/host.env`, the environment of `00_cross` and
`10_bootstrap`, uses that in place of `/workspace`.

No rebuild from a medium has been run through every phase. See
[kdos rebuild](../04-programs/kdos-command.md#kdos-rebuild) and, for the build it runs,
[How KDOS is built](../05-developer/how-kdos-is-built.md); the copy itself is described in
[Repository layout](repository-layout.md).

## Testing

These gaps are in what the project's own tests can and cannot show.

### KDOS's Qt components are not compiled by the self-test on a bare host

A bare host is a machine used as it is, outside the development image. The Qt 6, KDE Frameworks,
Plasma and KWin libraries that KDOS's Qt components need are not there. Two things follow:

- `make plasmatest` runs only in the development image (`testing/devdeps-image.sh`);
- the self-test's D-Bus daemon blocks report as skipped on a host without sd-bus headers, the
  files a program that speaks D-Bus through the sd-bus library is compiled against.

### No test builds the distribution

The tests exercise the build tools against small made-up trees and ports, not against the real
recipes.

`testing/selftest.sh` runs the orchestrator end to end against two synthetic trees:

- a two-phase tree (forking steps, writing logs, taking and restoring snapshots);
- a three-phase one whose snapshots are layers, each restored and compared entry by entry with the
  tree it came from.

`kdosbuild --selftest` asserts its view geometry, log classifier, phase retry, jobserver and
timings merge.

`testing/selftest.sh` also builds `kpkg` and drives it against synthetic, source-less ports. That
covers reproducible packaging, shared indexes, file ownership, recipe-hash skipping, binhost
signing and package deltas.

Two limits follow. A package built twice to compare its bytes is that synthetic port, not a real
one. No test reconstructs a [pack](glossary.md#pack) from a pack delta (`kdos-pack delta`; see
[Deltas](../03-architecture/packs-and-boxes.md#deltas)).

The real recipes can only be tested by building the whole distribution, which takes a day or more
and a container; see [What a build costs](../05-developer/how-kdos-is-built.md#what-a-build-costs).

### No harness exercises the source archive end to end

Nothing publishes to an archive and fetches back from it under test. `ports/publish` accepts
`KDOS_GITHUB_API` and `KDOS_GITHUB_UPLOADS`, and `ports/fetch` accepts `KDOS_SOURCES_BASE`, so a
local stand-in could be used, but no test does so.

What `testing/preflight.sh` checks is that:

- the scripts parse and are executable;
- git tracks no recipe-hashed archive;
- the ignore rules cover every source suffix and `ports/.srccache/` and ignore no tracked fixture;
- `ports/sources.idx` holds every format-2 rule of `src_index_problems` in `ports/srclib.sh`.

### `kdos doctor` cannot check hardware a machine does not have

`kdos doctor` checks a machine for the faults known to occur on KDOS. Several of its hardware checks
report *skip*, with a reason, when the device they check for is absent, as it is in a virtual
machine:

- the wireless regulatory database, with no wireless device;
- the reachability of serial, camera and instrument device nodes, with none plugged in;
- the Intel SOF audio and NVIDIA GSP firmware checks, on a machine with neither the device nor the
  firmware.

A skip says the check could not answer, not that it passed.

### The rig cannot show a live microphone level on its own

The [rig](glossary.md#rig) is the virtual-machine harness used for testing. Its emulated sound
card gives the guest, the system running inside the virtual machine, no capture signal. A
recording level meter therefore stays flat even with the rig's `--audio` option on.

Loading the `snd-aloop` kernel module in the guest, from a root script, gives it a loopback
capture device to record from. See
[Testing](../05-developer/testing.md#a-real-capture-device-with-no-emulator-flag).

## Documentation

### Some measurements in this book are quoted rather than re-taken

Contrast ratios, launch times, freeze ratios and transport throughput figures were each measured
once, under the conditions stated beside them. They are repeated rather than measured again for
every revision. A timing or a ratio depends on the machine it was taken on, so a figure quoted
here is a record of those conditions and not a guarantee for yours.

## See also

- [Decisions](../01-philosophy/decisions.md) — what is absent on purpose, and why
- [Status](status.md) — how mature each subsystem is, and the evidence behind each verdict
- [How KDOS differs](../01-philosophy/how-kdos-differs.md) — what the design gives up next to
  other distributions
- [The ports catalogue](ports-catalogue.md) — every port, so that a missing one can be told from
  one built without a feature
- [The security model](../03-architecture/security-model.md) — the full statement of what is not
  protected

<!-- book-nav -->
---

*Part VI — Reference, chapter 43.* Previous: [42. Repository layout](repository-layout.md) · [Contents](../README.md) · Next: [44. Status](status.md)
