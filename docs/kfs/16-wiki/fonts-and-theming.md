# Fonts and theming

This page is for changing how KDOS looks: its colours, its retro screen mode and its fonts. It also
helps when a program does not follow the theme.

The look of KDOS on Plasma, the desktop, is called KDOS Modern. It is made of these parts:

- eight accents. An [accent]{.idx} is one of KDOS's colour palettes
  ([glossary](../../kdos/06-reference/glossary.md#accent)). Each one comes as a colour scheme
  and as a [global theme](../../kdos/06-reference/glossary.md#global-theme), which is Plasma's
  name for a set of appearance choices applied together;
- the `kdos` Plasma style;
- the KDOS icons;
- the square Breeze title bar. Breeze is Plasma's own default look;
- Noto Sans for the interface and JetBrains Mono for fixed-width text, where every character is
  the same width.

The sections below cover:

- changing the accent, and what the change reaches;
- Phosphor mode;
- the fonts, and how fontconfig chooses them (fontconfig is the library that programs ask which
  font to draw text with);
- how GTK, Qt 5 and boxed applications follow the theme. A boxed application runs in a
  [box](../17-appendices/glossary.md#box), a container of its own.

Why the look is built this way is in
[Theming](../../kdos/02-user-guide/theming.md) and [The design language](../../kdos/03-architecture/design-language.md).

## Installation

Each part of the look comes from a [port](../17-appendices/glossary.md#port), which is one piece
of software as KDOS packages it. The table says which port provides what.

| Port | Provides |
|---|---|
| [kdos-plasma-look](#port-kdos-plasma-look) | The eight colour schemes `KDOS<Title>.colors`, the eight global themes `org.kdos.<accent>.desktop`, the `kdos` Plasma style, the desks, the Konsole profiles and qt5ct palettes, and the distribution's `kdeglobals` |
| [kdos-theme](#port-kdos-theme) | The generators those files are made with, from the one palette in libkcolor |
| [kdos-icons](#port-kdos-icons) | The `KDOS` and `KDOS-Light` icon themes |
| [kdos-wallpapers](#port-kdos-wallpapers) | The `KDOS-<Title>` wallpapers, one per accent |
| [kcm-kdos-look](#port-kcm-kdos-look) | System Settings → Colors & Themes → **KDOS Look**: the accent everywhere at once, and Phosphor mode |
| [kdos-kwin-motion](#port-kdos-kwin-motion) | Phosphor mode's window, login and logout motion |
| [kdos-tools](#port-kdos-tools) | `kdos theme` and `kdos phosphor` |
| [noto-fonts](#port-noto-fonts), [ttf-jetbrains-mono](#port-ttf-jetbrains-mono), [terminus-ttf](#port-terminus-ttf) | The interface face, the fixed-width face and the fallback for braille and box glyphs |
| [noto-fonts-extra](#port-noto-fonts-extra) | The base's faces for Arabic, Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao, Khmer, Myanmar and Ethiopic; Chinese, Japanese and Korean come with `noto-cjk`, in the `lang-zh`, `lang-ja` and `lang-ko` groups |
| [noto-cjk-prefer-ja](#port-noto-cjk-prefer-ja), [noto-cjk-prefer-zh](#port-noto-cjk-prefer-zh), [noto-cjk-prefer-ko](#port-noto-cjk-prefer-ko) | Each language group's default CJK face: which of Noto Sans CJK's variants draws Han text that names no language |
| [kde-gtk-config](#port-kde-gtk-config) | Carries the colours, fonts and cursor to GTK programs |
| [qt5ct](#port-qt5ct) | Carries the KDOS palette to Qt 5 programs |

The eight accents are `phosphor`, `amber`, `ice`, `bone`, `norton`, `borland`, `perfect` and
`paper`. `bone` is the default and `paper` the one light accent.

## Configuration

### The distribution's defaults

KDOS keeps its own appearance defaults in one file. You would look here to see where a setting
comes from when you have not chosen it yourself. That file is
[`/usr/share/kdos/xdg/kdeglobals`]{.idx term="/usr/share/kdos/xdg/kdeglobals"}, installed by
kdos-plasma-look. It holds:

- the fonts;
- the terminal;
- the global theme and its light and dark pair;
- the animation speed;
- the icon and sound themes.

From `src/desktop/kdos-plasma-look/xdg/kdeglobals`:

<!-- kfs:include src/desktop/kdos-plasma-look/xdg/kdeglobals lines=31-53 pin=38e91eea0168 -->

Three layers decide what you see, and the later one wins:

1. The distribution's file above.
2. The global theme. At login it applies the same fonts, the colour scheme, icons and widget style
   into `~/.config/kdedefaults`.
3. Your own choices. Whatever you pick on any Appearance page lands in `~/.config/kdeglobals`,
   above both.

The machine's own accent is the one a new account starts in. It is the `LookAndFeelPackage` key in
`/etc/xdg/kdeglobals`, which the installer writes.

The same file makes KNewStuff unavailable on every machine. KNewStuff is the KDE library behind the
**Get New…** buttons that download add-ons, so no such button appears. The KDOS add-ons ship as the
[kdos-addons](#port-kdos-addons) package instead.

### The fixed-width face

This section explains which font draws each character of fixed-width text, such as a terminal's.
`monospace` is the name a program gives fontconfig when it wants a fixed-width font. That name is
a list of faces (fonts), not one font. For each character, the first face in the list that has a
glyph (a drawn shape) for it draws it. KDOS orders the list like this:

1. JetBrains Mono.
2. Noto Sans Mono, for the Latin, Greek and Cyrillic that JetBrains Mono lacks.
3. Terminus, for braille patterns and box drawing.

The order comes from `fs/etc/fonts/conf.d/45-kdos-mono.conf`:

<!-- kfs:include fs/etc/fonts/conf.d/45-kdos-mono.conf lines=45-57 pin=32b406aa9868 -->

### Han text and the language groups

This section matters if you read Chinese, Japanese or Korean and the characters look slightly
wrong.

Chinese, Japanese and Korean share one block of [Han]{.idx} code points, the numbers that stand
for characters, and draw many of them differently. Noto Sans CJK therefore carries a variant per
language. Which variant draws a piece of text depends on whether the text names its language:

- Text that names its language (a web page's `lang`, a document's language) gets that language's
  variant from `noto-cjk`'s `70-noto-cjk.conf`.
- Every other piece of text gets the first CJK face in `sans-serif`, `serif` or `monospace`. In an
  `en_US.UTF-8` session that is nearly all of the text. fontconfig's own `65-nonlatin.conf` lists
  Noto Sans CJK KR first for `sans-serif` and `monospace`.

Each language group therefore installs a default of its own,
`/etc/fonts/conf.d/64-noto-cjk-prefer-<lang>.conf`. A language group is a
[group](../../kdos/06-reference/glossary.md#group) of software installed in one step.

- `lang-ja` puts Noto Sans CJK JP first.
- `lang-zh` puts Simplified Chinese (SC) first.
- `lang-ko` puts Korean (KR) first.

Each also puts the matching Noto Sans Mono CJK variant first for `monospace`.

The file's number places it among fontconfig's other files. It sits after the Latin and script
preferences, so Noto Sans, DejaVu and the `noto-fonts-extra` faces keep their scripts. It sits
before `65-nonlatin.conf`, so its choice comes ahead of that file's. With two groups installed, the
lower file name wins: `ja` before `ko` before `zh`.

### The accent outside the session

The screens that appear before a login belong to root, the administrator account. They wear the
machine's accent from `/etc/kdos/accent`:

- the boot menu;
- the splash;
- the text consoles' palette, `/etc/vtrgb`;
- the SDDM [greeter](../../kdos/06-reference/glossary.md#greeter), which is the login screen. Its
  files are copied into the `sddm` account by `kdos-powerd`.

`kdos-powerd` is a daemon, a program that runs in the background, and it runs as root. `kdos theme`
asks it to change these screens. It does so with no password for:

- root;
- members of `wheel`, the administrator's group;
- anyone in the active session at the machine.

It refuses a login outside `wheel` that is not the active session at the machine (over SSH, or
switched away from).

## Usage

### Changing the accent

1. System Settings → Colors & Themes → **KDOS Look**, and pick a swatch; or

   ```bash
   kdos theme amber
   kdos theme list          # the eight, and which is in force
   kdos theme next          # or prev
   ```

   The first command changes to the `amber` accent. The second lists the accents, and the third
   steps to the next one.

2. Plasma switches to the accent's global theme and repaints. `kdos theme` also does these things:

   - It writes the terminal programs' own colour files in your home (`mc`, `tmux`, `yazi`,
     `newsboat`, git's delta, `fzf`, `ls` and qt5ct).
   - It switches Konsole's profile.
   - It moves the wallpaper and the lock screen's wallpaper to the accent's own while they still
     name a KDOS one.
   - It repaints the boot menu, splash, consoles and greeter.

Picking a KDOS global theme on the stock Global Theme page does the same: `kded-kdos` notices and
runs `kdos theme --from-plasma`. `kded-kdos` is KDOS's module in
[kded](../../kdos/06-reference/glossary.md#kded), the KDE background program. A wallpaper, a
Konsole profile or a colour scheme you chose yourself is left as it is.

### Light and dark

`paper` is the light accent. System Settings → **Global Theme** has the light and dark pair, which
is `paper` and `bone` by default. The same page has the automatic switch at sunset, which is off
by default.

### Phosphor mode

[Phosphor mode](../../kdos/06-reference/glossary.md#phosphor-mode) is KDOS's optional retro look.
A CRT is the picture tube of an old monitor. Phosphor mode adds a CRT pass over the whole screen
and phosphor motion to windows, the login and the logout, and switches to the `phosphor` accent:

```bash
kdos phosphor on                    # --preset retro, --terminus for the Terminus face
kdos phosphor status
kdos phosphor off                   # puts back every key it changed but the tuning
```

`status` reports whether the mode is on. The switch on the KDOS Look page does the same as `on`
and `off`.

The CRT pass needs GPU rendering, which means the graphics card draws the screen. On software
rendering, where the processor draws it, `on` refuses before it changes anything. A plain virtual
display gives software rendering.

### Changing the fonts

System Settings → **Text and Fonts** → **Fonts** sets the general, fixed-width, small, toolbar,
menu and title-bar fonts, antialiasing and hinting. **Adjust All Fonts** scales them together.
The change applies to KDE programs at once and to GTK programs through kde-gtk-config.

A font of your own goes in `~/.local/share/fonts/`. Running `fc-cache -f` rebuilds fontconfig's
list of fonts, which makes the new one known at once.

### GTK, Qt 5 and boxed applications

GTK and Qt are toolkits, the libraries a program draws its windows and buttons with. Plasma's own
programs use Qt 6. Programs built on GTK or on the older Qt 5 take the KDOS look through a helper,
and programs running in a box are handed it when they start. Some of this goes through a
[portal](../../kdos/06-reference/glossary.md#portal), the service a program asks for things the
desktop provides.

- **GTK** programs take the colours, fonts, icons and cursor from kde-gtk-config.
  - GTK 4 programs read them through the portal's Settings interface, served by
    xdg-desktop-portal-gtk. GTK 3 ones do too under `GTK_USE_PORTAL=1`.
  - A running GTK 3 program repaints on an accent switch. It does so through
    `colorreload-gtk-module`, an add-on that GTK 3 loads. GTK 3 learns the module's name from
    `org.gtk.Settings`, a service kde-gtk-config runs, and
    [gtk3](#port-gtk3) is patched to read that service beside the portal. A GTK 4 program takes
    the new accent at its next start.
  - File dialogs come from the KDE portal for GTK 4 and for GTK 3's native chooser
    (`GTK_USE_PORTAL=1`).
- **Qt 5** programs load the qt5ct platform theme under the name `kde` and read the KDOS palette
  `kdos theme` writes into `~/.config/qt5ct/`.
- **Boxed** GTK applications are started with `GTK_THEME` set to the theme kde-gtk-config names,
  `:dark` added for the dark variant. They read its `colors.css` from the shared home, so a running
  one takes a new accent at its next start. Boxed Qt ones read `kdeglobals` or the GTK platform
  theme.
  See [Theming applications inside boxes](../../kdos/02-user-guide/theming.md#theming-applications-inside-boxes).

## Tips

- `kdos theme --audit` compares the files in force with what the palette makes and lists any
  that differ.
- Reduced motion: System Settings → **General Behavior** → **Animation speed** to **Instant**,
  which also stops Phosphor mode's degauss and collapse.
- `fc-match monospace` and `fc-match -s monospace | head` show the fallback chain in force. The
  first prints the face fontconfig picks for `monospace`, and the second prints the top of the
  ordered list behind it.

## Troubleshooting

**`kdos theme` prints `boot menu, splash and login screen unchanged (…)`.** The text in brackets
says why. Plasma's part was still applied.

- `kdos-powerd did not answer` means the daemon is not running (`service status powerd` reports
  whether it is) or the command ran inside a box.
- `not permitted` means it ran outside the active session at the machine (over SSH, or in a
  session switched away from), from an account outside `wheel`.

**A program draws in Breeze's colours.** It started outside the session's environment, with no
`/usr/share/kdos/xdg` in `XDG_CONFIG_DIRS`, the list of directories programs search for settings;
see [Session and environment](session-and-environment.md#troubleshooting). A Qt 5 program needs
`QT_QPA_PLATFORMTHEME=kde`, which every login shell sets.

**Kanji or hanzi take another language's shapes.** `fc-match -s sans-serif | grep -m1 CJK` names
the variant unlabelled Han text gets. What it prints depends on what is installed:

- With no CJK package installed, nothing matches and the text shows as boxes.
- With `noto-cjk` installed alone (`sudo kdos update install noto-cjk`), it is Noto Sans CJK KR.
- `sudo kdos update install lang-ja` (or `lang-zh`) installs the default for that language, and a
  program started afterwards draws with it.
- With several groups installed, `ja` comes before `ko` and `ko` before `zh` (see
  [Han text and the language groups](#han-text-and-the-language-groups)).

`sudo` runs a command as root, which members of `wheel` may do.

**Box-drawing or braille characters look wrong in Konsole.** `fc-match -s monospace` must list
Terminus before any proportional face. Check that `45-kdos-mono.conf` is in
`/etc/fonts/conf.d/` and run `fc-cache -f`.

**`kdos phosphor on` refuses.** KWin, Plasma's window manager, is on software rendering:
`qdbus6 org.kde.KWin /KWin supportInformation | grep -i 'OpenGL renderer'` names llvmpipe, the
software renderer. See
[Graphics drivers](graphics-drivers.md).

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [Theming](../../kdos/02-user-guide/theming.md): the accents, Phosphor mode, wallpapers and fonts
- [The design language](../../kdos/03-architecture/design-language.md): the palette and the rules every surface follows
- [kdos theme](../../kdos/04-programs/kdos-command.md#kdos-theme): every option
- [Displays and scaling](displays-and-scaling.md), [Accessibility](accessibility.md),
  [Locale and console](locale-and-console.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 444.* Previous: [443. Input methods](input-methods.md) · [Contents](../README.md) · Next: [445. Accessibility](accessibility.md)
