# The design language

This chapter describes how KDOS looks, and the rules that keep it that way. Read it before you add
to the look or write KDOS code that draws on the screen. To change your own colours, read
[Theming](../02-user-guide/theming.md).

The look is called **KDOS Modern**. It covers every screen from the boot menu to the lock screen:
one palette, square corners, a fixed-width face where it means something, and short motion.
**Phosphor mode**, which is optional, makes the screen look like an old monitor.

## The identity is data Plasma already loads

KDOS Modern is made of files that Plasma reads anyway: colour schemes, global themes, a Plasma
style, icons, wallpapers and sounds. The pages of System Settings show them beside KDE's own, and
you can change any of them there.

Four rules hold it together:

- **One palette.** The accents are one table, `KCOL_SCHEMES` in `src/libs/libkcolor/kcolor.h`. The
  program `kdos-theme` makes every scheme, wallpaper and console palette from it at build time.
  Never write a colour into a shipped file by hand.
- **Start from KDE's file.** Where KDOS needs a screen of its own, it patches KDE's and does not
  copy it. When KDE changes that file, the build fails, and the screen does not break on somebody's
  machine.
- **Every accent has its own name.** Plasma does nothing when it is asked to apply the scheme it
  already has, so two accents never share one.
- **Your choice is kept.** KDOS's defaults sit below your own settings. `kdos theme` changes a value
  only while it still names something of KDOS's.

These ports carry the look:

| Port | Holds |
|---|---|
| `kdos-theme` | The generator, and the editor themes |
| `kdos-plasma-look` | The colour schemes, global themes, Plasma style, desks, Konsole and Qt 5 colours, the login screen's files, `kdeglobals` |
| `kdos-icons`, `kdos-wallpapers`, `kdos-sounds` | The icon themes and marks, the wallpapers, the sound theme |
| `kdos-sddm-theme`, `kdos-splash` | The login screen, the boot splash |
| `kdos-kwin-motion`, and `kdos_crt` in `kwin` | Phosphor mode |
| `breeze`, `breeze-gtk`, `libplasma`, `qqc2-desktop-style` | KDE's own pieces, with KDOS's patches |

## Colour

There are eight [accents](../06-reference/glossary.md#accent). `<Title>` is the accent's name with a
capital letter:

| Accent | Ground | Colour scheme | Global theme |
|---|---|---|---|
| `bone`, the default | Dark | `KDOSBone` | `org.kdos.bone.desktop` |
| `phosphor`, `amber`, `ice`, `norton`, `borland`, `perfect` | Dark | `KDOS<Title>` | `org.kdos.<accent>.desktop` |
| `paper` | Light | `KDOSPaper` | `org.kdos.paper.desktop` |

The Konsole scheme is called `KDOS-<Title>`, and so are the Qt 5 palette and the wallpaper. Plasma's
light and dark switch moves between your dark accent and `paper`.

An accent is nine colours in the table. `deep` is the ground, `text` the text, and `primary` the
accent itself. `urgent` is for failures. The others are `dim`, `secondary`, `variant`, `pdark` and
`backdrop`. Green and amber, for success and warnings, are the same under every accent.

### The role mapping

Your code never reads the nine colours. It reads **roles**, the named colours of a KDE colour
scheme. Use this table to choose one:

| To draw | Read the role | In QML, `Kirigami.Theme.` | In C++, `KColorScheme::` |
|---|---|---|---|
| Text | `ForegroundNormal` | `textColor` | `NormalText` |
| Quieter text | `ForegroundInactive` | `disabledTextColor` | `InactiveText` |
| Text in the accent | `ForegroundActive` | `activeTextColor` | `ActiveText` |
| A link | `ForegroundLink` | `linkColor` | `LinkText` |
| Success, a warning, a failure | `ForegroundPositive`, `ForegroundNeutral`, `ForegroundNegative` | `positiveTextColor`, `neutralTextColor`, `negativeTextColor` | `PositiveText`, `NeutralText`, `NegativeText` |
| A line, outline, bar or swatch in the accent | `DecorationFocus` | `focusColor` | `FocusColor` |
| A fill behind text | The Selection set's background | `highlightColor` | The Selection set |

Three choices are easy to get wrong:

- **The link colour is not the accent.** In `bone` and `perfect` the accent is too close to the
  text, so links are blue there. Use `activeTextColor` for text in the accent.
- **The focus colour is for lines, not text.** It promises a contrast of 3:1, and text needs 4.5:1.
- **The selection is not the accent.** On a dark accent it is the accent darkened until ordinary
  text can be read on it, because KDE often draws ordinary text over a selection. Never use it to
  show the accent.

The success, warning and failure colours are for those meanings only.

Where the roles come from, if you change the palette or the generator:

| Role | Comes from |
|---|---|
| Backgrounds | `deep` and `variant`, moved a little towards `text` for buttons, tooltips and headers |
| `ForegroundNormal` | `text` |
| `ForegroundInactive` | The background, moved towards the text until it can be read |
| `ForegroundActive`, `DecorationFocus` | `primary` |
| `ForegroundLink` | `primary`, or a fixed blue where that is too close to the text |
| `ForegroundVisited` | `pdark` |
| `ForegroundPositive`, `ForegroundNeutral` | One green and one amber for every accent |
| `ForegroundNegative` | `urgent` |
| `DecorationHover` | The focus colour, moved towards `deep` |
| The selection | On a dark accent, `primary` darkened until `text` can be read on it. On `paper`, `primary`, with `deep` as its text |

A colour that is too weak is moved towards the text only as far as it has to be. Green, amber and
the link blue change only in lightness, so that they keep their hue.

Never set Plasma's own accent colour (`[General] AccentColor`), and leave "accent colour from
wallpaper" off. Plasma would recolour the selection and the links with colours nothing has checked.

### Contrast is measured at build time

The build measures every scheme, and fails when one is below these limits:

| What | At least |
|---|---|
| Text, on both backgrounds of its set | 4.5:1 |
| Ordinary text over a translucent selection | 4.5:1 |
| Window titles | 4.5:1 |
| Lines and outlines | 3:1 |
| Disabled text | 3:1 |

Plasma's own widgets fade a disabled label by a further quarter, which takes it below 3:1 in the
panel and its pop-ups. Applications show the scheme's colour.

Success, warning and failure must also look different from ordinary text and from each other. Run
the check yourself with `kdos theme --audit`.

Programs that run outside a session, such as the login screen, do not read the scheme. They read the
colours merged into `kdeglobals`, so KDOS puts the default accent's there.

### Colour in KDOS's own code

Take every colour from a role:

- in QML, from `Kirigami.Theme`;
- in C++, from `KColorScheme` or the palette;
- in a shader, from uniforms that the caller sets.

`testing/preflight.sh` refuses a hex colour, `Qt.rgba()`, a named colour or a `QColor` made from
numbers in `src/desktop`.

Two things are outside the scheme: the penguin's own body colours, and the plain black between two
screens at power-on.

## Type

| Use | Face |
|---|---|
| The interface, menus and window titles | Noto Sans 10 |
| The smallest text | Noto Sans 8 |
| Terminals, the editor, code | JetBrains Mono 10, and 11 in Konsole |
| The option of Phosphor mode | Terminus |

They are set in `kdeglobals`, and in every global theme. A theme needs them in its
`[kdeglobals][WM]` group as well as in `[kdeglobals][General]`, or Plasma applies none of them.

**The fixed-width face is KDOS's signature.** Use it where it means something: the terminal, the
editor, the clocks on the login and lock screens, the splash, and the graphical installer's headings
and facts. Everything else is Noto Sans.

Text is smoothed in greys, not in colours, with slight hinting. It then looks the same at every
scale. Qt Quick needs `QSG_DISTANCEFIELD_ANTIALIASING=gray` for that, which the session and the login
screen set.

A character that JetBrains Mono lacks comes from Noto Sans Mono, and then from Terminus, so that
terminal columns stay aligned. The order is in `/etc/fonts/conf.d/45-kdos-mono.conf`. The Konsole
profiles turn ligatures off, because a terminal has to show what was typed.

## The pieces of the look

A [global theme](../06-reference/glossary.md#global-theme) names all the pieces of one accent, so
that they are applied together:

| Piece | Value |
|---|---|
| Colour scheme | `KDOS<Title>` |
| Application style, window decoration | Breeze |
| Plasma style | `kdos` |
| Icons | `KDOS`, or `KDOS-Light` for `paper` |
| Cursor | `breeze_cursors` |
| Wallpaper | `KDOS-<Title>` |
| Task switcher | Thumbnail grid |
| Splash | Its own |

It also sets the desk, and gives the launcher the KDOS mark and the label "Start". They are made by
`genlook.py` in `kdos-plasma-look`.

### Square corners

KDOS draws square corners. One key decides, in `/usr/share/kdos/xdg/breezerc`:

```ini
[Common]
SquareCorners=true
```

The window decoration, the widgets of KDE and Qt 6 applications, and Plasma's own frames all read
it. The key is an addition of KDOS's patches to Breeze, `libplasma` and `qqc2-desktop-style`. To
round the widgets and title bars again, set it to `false` in `~/.config/breezerc`. A program reads
it when it starts.

Radio buttons, switches and slider handles stay round. GTK's Breeze theme is square too and does not
read the key. Applications that use libadwaita keep their own corners.

### The Plasma style

`/usr/share/plasma/desktoptheme/kdos` draws the panel, pop-ups and their headings, tooltips, buttons,
text fields, list rows, tabs, frames, menu bar items, toolbars, scroll bars, desktop widgets'
backgrounds, the pager and the task manager. They are square and opaque, with a line of one pixel in the accent.
Sliders, progress bars, switches and check marks are filled with the focus colour, which stays
visible on a dark ground.

It has no colours of its own, so it follows the scheme in force. What it does not draw comes from
Breeze. Blur and adaptive transparency are off. `testing/lnfcheck.py` checks its frames and colours.

### The window decoration

KDOS uses Breeze's decoration with the settings in `breezerc`: square corners, titles on the left,
no gradient, and an outline of one pixel in the accent around the active window. There is no border
at the sides or the bottom.

A window from a [box](../06-reference/glossary.md#box) has a glyph before its title, and its title
bar is in the colour of its box. See [Window rules KDOS writes](window-model.md#window-rules-kdos-writes). A program that draws its own title bar shows
neither.

### Icons

`KDOS` and `KDOS-Light` are small themes over Breeze. They hold the KDOS penguin under the names
Plasma uses for its launcher, and a few icons that Breeze lacks. `KDOS` also has its own status
icons, because Breeze's white glyphs vanish on the light shapes of a dark accent. Everything else
comes from Breeze, and then from Adwaita.

KDE programs draw Breeze's icons in the accent. Other programs draw them [in Breeze's blue](../06-reference/known-gaps.md#non-kde-programs-draw-breezes-icons-in-breezes-blue).

The KDOS marks are `start-here-kdos` for the launcher, `distributor-logo-kdos` and `kdos` for the
system, and `kdos-install` for the installer. They are pictures in neutral colours and do not follow
the accent.

### The cursor

There is one pointer, `breeze_cursors`, for every accent. Do not export `XCURSOR_THEME` or
`XCURSOR_SIZE` in a profile script: KWin would prefer them, and the Cursors page would stop working.

### Wallpapers

`KDOS-<Title>` holds the KDOS mark in the accent, in a dark and a light version, and Plasma chooses
between them. Plasma reads a global theme's wallpaper only once for each desktop, so `kdos theme`
changes the wallpaper itself.

On `paper`, desktop labels have a dark backing, so that their white text can be read on a light
picture.

### Sounds

The sound theme `kdos` has KDOS's own sounds for the login, messages, errors, warnings, devices and
finished work. `kdos-sfx` makes them at build time. Every other sound comes from Plasma's Ocean
theme.

### Applications outside KDE

| Made with | Takes the accent from |
|---|---|
| GTK | The Breeze GTK theme, which Plasma keeps in the scheme's colours. KDOS writes nothing under `~/.config/gtk-*`. The accent of a libadwaita program is `ForegroundActive`, or the link colour where that is under 4.5:1 |
| Chromium | The GTK theme, set for each new profile |
| Qt 5 | qt5ct, which `kdos theme` points at the accent's palette |
| Tk, FLTK | A block that `kdos theme` writes in `~/.Xdefaults` |
| KeePassXC | The scheme, because a new account starts it with the `classic` theme |
| Kate, KWrite, KDevelop | The editor theme whose background is the scheme's |
| Java (Swing, AWT) | Nothing. See [the known gap](../06-reference/known-gaps.md#java-programs-keep-their-own-colours) |
| An application in a box, a Flatpak | See [Theming applications inside boxes](../02-user-guide/theming.md#theming-applications-inside-boxes) |

**No port may ship `xrdb`.** Plasma would run it and set X resources on Xwayland, and programs would then
stop reading `~/.Xdefaults`, so Tk and FLTK would lose the accent.

## Where the defaults live

A KDE program looks for a setting in these places, and the first that has it wins:

1. `~/.config`, the account's own choice;
2. `~/.config/kdedefaults`, from the global theme;
3. `/etc/xdg`, the administrator's;
4. `/usr/share/kdos/xdg`, KDOS's defaults.

To change a default for every account, edit `/etc/xdg`. It outranks KDOS's default, and an update
does not overwrite it.

KDOS itself puts little in `/etc/xdg`. `/etc/xdg/kdeglobals` names the machine's global theme, for
programs that start outside a session. The installer writes the accent, the desk and the keyboard
layout you chose there. The files are listed in
[Configuration](../06-reference/configuration.md#plasmas-files-kdos-ships).

A virtual machine also reads `/usr/share/kdos/xdg-vm`, which turns off the timed lock, screen
blanking and idle suspend. The live medium reads `/usr/share/kdos/xdg-live`.

`/etc/skel` holds no panel layout and no Plasma defaults, because these would hide the global theme
from a new account.

## One look from power-on to the lock screen

Different programs draw the screens between the power button and the desktop. They share one ground,
one mark and one accent:

| Stage | Drawn by | Shows |
|---|---|---|
| Boot menu | Limine | The KDOS artwork, with text in the accent. `paper` uses `bone`'s colours here |
| Boot | `kdos-splash` | The mark, the name and release, the stages and a bar. Its last frame stays until the login screen |
| Login | SDDM, theme `kdos` | Breeze's layout with the KDOS mark, over the accent's wallpaper, dimmed |
| Session start | KSplash | The boot splash's last frame, with the bar moving on from where it stood |
| Desktop | Plasma | The desk, in the accent |
| Lock | Plasma's lock screen | Breeze's layout, with the clock above the mark and a dimmed wallpaper |
| Logout | Plasma's logout screen | Breeze's, in the accent's colours |

The pointer shows on black for a moment before KSplash draws. See
[the known gap](../06-reference/known-gaps.md#the-screen-is-black-with-the-pointer-before-ksplash).

- **The login screen is always dark.** It shows the machine's accent, and for `paper` its dark
  partner `bone`.
- **Its picture is dimmed** until the text on it has a contrast of 4.5:1 at the brightest point. So
  is the lock screen's, except on `paper`, whose light picture is lightened under dark text. They are
  `background.png` and `lock.png` in `/usr/share/kdos/greeter/<accent>/`.
- **The early screens belong to root.** `kdos-powerd` gives them the accent: `/etc/kdos/accent` for
  the splash, `/etc/vtrgb` for the consoles, the boot menu's palette, and the `sddm` account's
  settings.
- **A global theme cannot change the lock or logout screen.** To change the lock screen, change
  `lockscreen-clock.patch` in the `plasma-desktop` port.

See [The splash](boot-and-init.md#the-splash) and [kdos theme](../04-programs/kdos-command.md#kdos-theme).

## Motion

Motion is short, and one key controls all of it: `AnimationDurationFactor` in `kdeglobals`. KDOS
sets it to `0.5`, half of KDE's time. At `0` nothing moves. The animation speed slider in System
Settings and the reduced-motion switch of the Welcome tour both set it.

Two rules hold for every motion:

- **Nothing waits for it.** Keys and the pointer act on the final state at once.
- **The final state is complete without it.** With motion off, or in a screenshot, nothing is
  missing.

In your code, take times from `Kirigami.Units` or, in a KWin effect, from `animationTime()`. To
switch a motion off, test whether `Kirigami.Units.longDuration` is 1 or less. It is never 0, so a
test for 0 leaves the motion running.

KDOS adds no window motion of its own outside Phosphor mode. That mode adds these, each scaled by
the factor:

| Motion | Effect | Time |
|---|---|---|
| A window opens out of a line | `kdos_unfold` | 160 ms |
| A window closes into a line and a dot | `kdos_unfold` | 140 ms |
| The desktop opens out of a line after the splash | `kdos_login` | 900 ms |
| Each window folds away at logout | `kdos_quit` | 450 ms |
| The screen collapses at lock and logout | `kdos_crt` | 350 ms, then 100 ms |
| One pulse when the accent changes | `kdos_crt` | 400 ms |

Never make the screen flash more than three times a second.

## Phosphor mode

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) draws the whole screen through a CRT
shader, and adds the motion above. It is off for every new account:

```sh
kdos phosphor on
kdos phosphor off
```

It has no keyboard shortcut, so that a wrong key cannot flash the screen.

`kdos phosphor on` needs a graphics processor and refuses without one, changing nothing. Otherwise
it does this:

1. It saves every key it is about to change in `~/.config/kdos/phosphor`, so that `off` can put each
   back.
2. It loads `kdos_crt` and the three motion effects, and unloads the two KWin effects they replace.
3. It changes `bone` or `paper` to `phosphor`, and keeps any other accent.
4. It sets the boot splash to a CRT power-on. With `--terminus` it also sets the fixed-width face.

The effect gives way in a fullscreen game or video, on an HDR screen and while the zoom is on.
Screenshots and recordings show the plain picture.

The effect is built into KWin by `kdos-crt.patch`, because KWin refuses an effect that was built for
another release. Its settings and its D-Bus calls are in
[KWin](../04-programs/kwin.md#phosphor-mode), and its use is in
[Theming](../02-user-guide/theming.md#phosphor-mode).

## The holiday look

`kdos season on` turns on a winter set, and `kdos season off` puts everything back. It is off by
default, and no date turns it on. The Welcome tour offers it in December, and asks once after 6
January whether to put it away.

- **Pictures**: `org.kdos.winter.<accent>`, a winter scene in each accent.
- **Snowfall**: `org.kdos.snowfall`, the same scene with falling snow. It needs a graphics
  processor. It pauses behind a maximised window, and stands still with reduced motion.
- **Bells**: the sound theme `kdos-winter`.
- **The boot and the login**: snow on the splash and the winter picture behind the login, only with
  `kdos season on --splash`.

It changes a picture or a sound theme only while that is KDOS's own. See
[kdos season](../04-programs/kdos-command.md#kdos-season).

## Desks

A [desk](../06-reference/glossary.md#desk) is a layout of the panels. There are three: **KDOS**,
with one panel at the bottom, which is the default; **Dock**, with a bar at the top and a floating
dock; and **Tiling**, with a bar at the top and automatic tiling.

The accent and the desk are separate choices. Applying an accent keeps your desk. `kdos desk`
switches between desks, and saves the old arrangement first. See [The desktop](../02-user-guide/desktop.md).

## The text tools

Some KDOS programs draw in a terminal, such as the installer `kinstall` and the build screen. They
use the library `libktui`, which has eight [slots](../06-reference/glossary.md#slot) for colour:

| Slot | For | Palette colour |
|---|---|---|
| `KT_ACCENT` | The accent | `primary` |
| `KT_ERR` | A failure | `urgent` |
| `KT_WARN` | A caution | `secondary` |
| `KT_TEXT` | Text | `text` |
| `KT_MID` | Labels, quieter text, lines | `pdark` |
| `KT_DIM` | A fill | `dim` |
| `KT_SURFACE` | A raised background | `variant` |
| `KT_BG` | The background | `backdrop` |

There are only eight because the Linux console, with a font of 512 characters, can show only eight
text colours.

- **Never write text in `KT_DIM`.** It is too dark to read. Use `KT_MID` for a label, or
  `kcol_muted()` for quieter text. Preflight refuses text in `KT_DIM`.
- **A selected row** is filled with `KT_DIM`, its text stays `KT_TEXT`, and only the marker `►` is
  in the accent. Draw it with `ktui_sel_row()`.
- **Emphasise with a fill**, by swapping two slots, and never with the terminal's reverse attribute.
  That leaves a hole at every space.

**The graphical installer** is a Plasma program that looks like these tools. It uses step marks such
as `[ OK ]` and `[FAIL]`, facts in aligned columns, and headings that begin with `> `, all in the
fixed-width face. It takes its colours from `Kirigami.Theme`. See
[kinstall](../04-programs/kinstall.md#the-graphical-installer).

## The glyph tiers

`libktui` chooses one of three [tiers](../06-reference/glossary.md#glyph-tier) by what the terminal
can draw:

| Tier | When | Bars |
|---|---|---|
| rich | UTF-8, in a terminal window | Eighth blocks, 8 levels |
| vt | UTF-8, on a text console | `░ ▒ █`, 3 levels |
| ascii | No UTF-8 | `. : #`, 3 levels |

Lines and symbols come from one table for rich and vt, `glyph_utf8` in
`src/libs/libktui/ktui_draw.c`. Add to it only what the console font `ter-kdos32n` has. A missing
character shows as a blank there, and nothing warns you, so preflight checks the table against the
font.

The font has single and double lines, the double corners and `╬`, `░ ▒ █`, and `· • ■ … ° ↑ ↓ ◀ ▶`.
It has no half or eighth blocks, no `▓`, no braille, no double tees and no wide characters. A wide
character is drawn as `?` on a console.

## The checklist

Before you call a settings page, widget, effect or theme finished:

1. Every colour comes from a role, and preflight passes.
2. You have looked at it in all eight accents, `paper` included, and can read it in each.
3. Text is in the interface face. The fixed-width face is used only where it means something.
4. Every motion follows `AnimationDurationFactor`, and nothing is missing when it is `0`.
5. Every control has an accessible name for the screen reader.
6. Frames are square, and components are Plasma's own where there is one.
7. It changes a person's setting only while the value there is KDOS's own.

For a text tool: colours from slots, `KT_MID` for labels, fills for emphasis, `ktui_sel_row()` for
the selection, and a look at it on a real text console.

## See also

- [Theming](../02-user-guide/theming.md): choosing an accent, fonts and Phosphor mode
- [KWin](../04-programs/kwin.md#phosphor-mode): the CRT effect and window motion
- [Writing desktop software](../05-developer/writing-desktop-software.md): writing a settings page,
  widget or effect
- [The C libraries](../05-developer/c-libraries.md): `libkcolor` and `libktui`
- [Accessibility](../02-user-guide/accessibility.md): reduced motion, contrast and the screen reader

<!-- book-nav -->
---

*Part III — Architecture, chapter 18.* Previous: [17. The security model](security-model.md) · [Contents](../README.md) · Next: [19. The window model](window-model.md)
