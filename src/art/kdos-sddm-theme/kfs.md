## About

`kdos-sddm-theme` is the KDOS login screen. SDDM is the display manager, the program that shows
the login screen and starts your session when you log in. SDDM calls the login
screen its [greeter](../../../docs/kdos/06-reference/glossary.md#greeter), and a theme decides how
the greeter looks. This one is installed as `/usr/share/sddm/themes/kdos`.

The theme is not written from scratch. The build copies the Breeze SDDM theme that
[plasma-desktop](#port-plasma-desktop) installs and applies one patch to it. Breeze is Plasma's
own look, and Plasma's lock screen uses it too. The login screen and the lock screen are therefore
drawn by the same Breeze components and share one layout.

The theme does not hold the colours, the Plasma style or the cursor. Those come from three
settings files of the `sddm` account, the account the greeter runs as: `kdeglobals`, `plasmarc` and
`kcminputrc`. They are copied from [kdos-plasma-look](#port-kdos-plasma-look)'s
`/usr/share/kdos/greeter/<accent>/` for the machine's accent, at three points:

- by the image's `050_theme.sh`, for the default accent;
- by the installer;
- by `kdos-powerd`, whenever `kdos theme` runs.

The patch names one colour only: the black of a screen with nothing on it. It removes Breeze's
`color=` line from `theme.conf`, so the background colour is the colour scheme's Window ground.
This matters when you press Clear Image on the Login Screen settings page, which writes
`type=color` to `theme.conf.user`. The greeter then shows the accent's ground rather than a colour
no KDOS palette made.

## Flags

- `cp -a /usr/share/sddm/themes/breeze/. .` — Copies the installed Breeze theme, from the
  plasma-desktop in the tree, into the build directory as the starting point. The patch is then
  applied to that copy. Because the theme derives from the installed copy, an upstream change to
  the Breeze greeter becomes a build failure here instead of a broken login screen.
- `rm -f preview.png default-logo.svg Messages.sh KeyboardButton.qml` — Deletes four Breeze files
  the KDOS theme should not carry. The first is Breeze's screenshot, which the login-screen
  settings page would show as this theme's. The second is the Plasma logo, which the patched
  `theme.conf` does not name. The third is a translation-extraction script that does nothing on an
  installed system. The fourth is Breeze's layout button, which the patched footer replaces.
- `python3 "$PORT_SRC/genpreview.py"` — Draws the theme's `preview.png`, the picture that System
  Settings → Login Screen shows for it (`Screenshot=preview.png` in the metadata). It is drawn for
  the default accent (`kdos-theme accents --default`). `genpreview.py` draws a schematic of the
  greeter with [python3-pillow](#port-python3-pillow), a Python imaging library. The schematic
  has the default accent's greeter background, cropped and blurred as the greeter shows it; the
  clock and date in the set's fixed-width face (resolved by `fc-match`, fontconfig's font lookup
  tool); the user's circle; the password field; and the credit. Every colour is read from the
  set's `kdeglobals`. The time and date are a fixed sample, so the file is the same at every
  build. The script is beside the recipe and not installed.
- `install -m644 "$PORT_SRC/sddm-theme.desktop" metadata.desktop` — Installs the theme's own
  metadata file, which gives it the name and id `kdos` in place of Breeze's. It is a whole file
  rather than a hunk of the patch because the upstream file is mostly translations of the word
  Breeze, which change every release. Beside the recipe the file is not called
  `metadata.desktop`. That name would make the port directory itself look like an installable
  theme with no `Main.qml` to every check that looks for one.

## Notes

`kdos-sddm.patch` makes the Breeze greeter the KDOS one. It is KDOS's own and not for upstream.
It changes eight things:

- **The mark and background.** `theme.conf` shows the KDOS mark (`distributor-logo-kdos` from
  [kdos-icons](#port-kdos-icons)) and takes its background from
  `/var/lib/sddm/kdos-background.png`. That file is the accent's dark wallpaper, dimmed until the
  greeter's text reads on it (see [kdos-theme](#port-kdos-theme)). It is copied with the rest of
  the accent's greeter files. The scheme's Window ground is drawn under it, so a greeter that
  finds no such file shows the accent's ground instead of an empty window.
- **The clock** is set in the fixed-width face. A new file, `MonoClock.qml`, is Breeze's clock
  with the font family changed and the time's no-break spaces made plain ones. `en_US` and other
  locales put U+202F (a narrow no-break space) before AM or PM. JetBrains Mono has no glyph for
  it, and the fallback face's taller line would push the date down.
- **The footer** carries the credit "KDOS 0.3 · Plasma by KDE", with the running release in place
  of `0.3` (explained below), and the lock screen's keyboard-layout button.
- **Meta+Alt+S starts Orca**, the screen reader, as it does in a session. The greeter's KWin,
  the compositor that puts its window on the screen, runs without global shortcuts, so the greeter
  binds the chord itself.
- **Orca starts by itself** as the greeter appears when the `sddm` account's
  `/var/lib/sddm/.config/kaccessrc` has `[ScreenReader] Enabled=true`, the key a session's
  chord writes. `kinstall` writes it on a machine installed with Orca on. The theme reads the file
  with XMLHttpRequest, as it reads the release, and the last `Enabled` line of the group decides,
  as in KConfig; a file it cannot read leaves Orca to the chord.
- **A fade through black.** The screen fades in out of black, and back to black on a login. The
  display mode set on either side of the greeter then falls inside a black frame.
- **No Hibernate button where hibernation is impossible.** Hibernation saves the contents of
  memory to disk and powers the machine off. The button is shown only where `sddm.canHibernate`
  holds; Breeze only disables it and draws it dimmed. elogind, the service that handles logins and
  power requests, answers `CanHibernate` with `no` on every machine whose next start could not wake
  the session (see [Hibernation](../../../docs/kdos/03-architecture/boot-and-init.md#hibernation)),
  and the action row there shows Sleep, Restart and Shut Down.
- **A named password field.** Qt Quick gives a field in the password-edit state no accessible
  name of its own, only the one QML sets (see [qt6-qtdeclarative](#port-qt6-qtdeclarative)), and
  Breeze's `Login.qml` sets none, so the screen reader found only its description. The patch names
  it after its placeholder, "Password". Plasma's lock screen and the polkit agent's password
  dialog set none either and stay unnamed (see
  [Known gaps](../../../docs/kdos/06-reference/known-gaps.md#the-lock-screens-and-the-polkit-dialogs-password-fields-have-no-accessible-name)).

**The footer names the release** in the same form that `kdos version`, the boot menu and the
splash give. The release comes from one of two places:

- `VERSION` from `/etc/kdos-release`. This is `0.3`, or `0.3+<BUILD_ID>` on any build but a
  release one.
- On a root with no such record, `/etc/os-release`'s `VERSION_ID`, with `+BUILD_ID` when it has
  one.

The theme is written in QML, Qt's language for describing interfaces, and QML reads these files,
and the `sddm` account's `kaccessrc` that starts Orca, with `XMLHttpRequest`. Qt refuses that for
a local file unless `QML_XHR_ALLOW_FILE_READ=1` is in the environment, so
`/etc/sddm.conf.d/00-kdos.conf` puts it in `GreeterEnvironment`; without it the greeter starts no
Orca by itself. A release file that cannot be read leaves "KDOS · Plasma by KDE". `genpreview.py` draws that release-free credit,
since the preview stands for the theme and not one image.

**The lock screen as the login.** On a machine that logs in automatically into a locked session,
the stock Breeze lock screen is the first thing shown. It is drawn from the same
`org.kde.breeze.components` as this greeter. Both show the same user box, with the circle and the
name at one place on both, over the same accent's wallpaper. (`kscreenlockerrc` names the accent's
wallpaper package, whose dark image, dimmed toward the scheme's ground, is the greeter's
background.)

The two differ where Plasma's lock screen does:

- The lock screen's clock sits higher.
- Only the greeter carries the credit.
- The password field sits 13 pixels lower on the lock screen than on the greeter. Its top edge is
  at about y 603 on the greeter and y 616 on the lock screen, at 1920 by 1080.

The patch never touches the user box's layout, so the user box stays where it is on both.

**The footer's two keyboard buttons work over the greeter's session bus.** A session bus is the
D-Bus message channel that the programs of one login use to call each other. Here it is the one
user service that turnstile's `ksvc` backend starts for the `sddm` account.

- The Virtual Keyboard button is Breeze's. It runs
  `Keyboards.KWinVirtualKeyboard.forceActivate()`, a D-Bus call to the greeter's KWin, which shows
  plasma-keyboard. KWin otherwise shows it only after touch or pen input.
- The layout button is the lock screen's (Plasma's `loginlockscreen/Footer.qml`). It is a
  `ToolButton` over `org.kde.plasma.workspace.components`' `KeyboardLayoutSwitcher`, which reads
  and switches KWin's layouts through `org.kde.keyboard`. It is shown when locale1, the D-Bus
  service that holds the system's locale and keyboard settings, names more than one layout.

The layout button replaces Breeze's `KeyboardButton.qml`. That button takes its list from SDDM's
own keyboard model, and SDDM's Wayland keyboard backend leaves the model empty, so the button
never shows on a Wayland greeter.

**The greeter always shows a dark accent.** SDDM reads no light, dark or time-of-day setting, so
for the light accent the greeter files are its dark partner's.

**This package does not choose the theme.** Which theme SDDM uses is `[Theme] Current=` in
`/etc/sddm.conf.d/00-kdos.conf`.

**The build needs plasma-desktop's Breeze theme.** The theme this port copies is installed by
plasma-desktop's `INSTALL_SDDM_THEME` option, which is on by default. A plasma-desktop built with
it off fails this port at its first line.

**How Orca speaks at the greeter.** Meta+Alt+S starts Orca, and the greeter's session bus brings
up the AT-SPI bus, the channel a screen reader uses to learn what is on the screen. Orca spawns
speech-dispatcher, the service that turns text into speech, which inherits the greeter's
environment. The `sddm` account runs no PipeWire, the sound server of a normal session. ALSA,
Linux's sound interface, uses PipeWire as its default device unless `KDOS_ALSA_DEFAULT` names
another. `/etc/sddm.conf.d/00-kdos.conf` therefore sets it to `kdos_card`, the sound card itself,
for the greeter, and Orca speaks there.

The command that starts Orca is the fixed string `orca --replace`. It is run through
Plasma5Support's executable engine. That engine's KProcess splits a string with no shell syntax
into a program and its arguments and starts it with no shell, so nothing typed at the greeter
reaches it.
