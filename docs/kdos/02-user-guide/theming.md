# Theming

This chapter is for anyone who wants to change how KDOS looks: the colours, the wallpaper, the
fonts, the sounds, and the optional CRT look called Phosphor mode.

**The short version.** To change the colours, open System Settings → Colors & Themes → KDOS Look
and click a swatch. You can also press `Alt+Space` to open KRunner, Plasma's search and command
line, and type `accent amber`. Plasma, every KDE application, the open terminals, the wallpaper,
the lock and login screens, the boot menu and the text consoles all take the new colours, and you
do not have to log out.

The standard look is called *KDOS Modern*. It is Plasma, the KDE desktop, in KDOS colours:

- Panels and frames are square and opaque.
- Noto Sans is the font for reading.
- JetBrains Mono is the font for everything fixed-width, where every character has the same width,
  as in a terminal.

The look comes in eight colour schemes called [*accents*](../06-reference/glossary.md#accent).

*Phosphor mode* is optional. It turns the screen into a CRT, the glass picture tube of an old
monitor: a phosphor glow, optional scanlines, windows that unfold from a line and a desktop that
warms up like a picture tube after the login.

One exception to the short version is Yakuake, the drop-down terminal. Its terminal takes the
accent too, but the frame around it is drawn from its skin's pictures: Breeze's light skin, under
every accent. Yakuake's own settings choose another skin.

The chapter covers, in order:

- the accents and how to switch them;
- what an accent switch reaches, and when;
- Konsole and the terminal programs;
- the boot menu, splash, login screen and text consoles;
- Phosphor mode;
- the wallpaper, sounds and fonts;
- how applications on the host and in boxes take the colours.

The last sections describe the generators that write the theme files, for anyone who wants to
audit or rebuild them. [The design language](../03-architecture/design-language.md#colour)
explains the colour model underneath.

## The eight accents

| Accent | Character |
|---|---|
| `phosphor` | Green on near-black |
| `amber` | Amber on warm black |
| `ice` | Cyan and pale blue on blue-black |
| `bone` | Warm off-white on near-black, the least saturated of the eight, and the default |
| `norton` | Yellow and cyan on deep blue, after the Norton Commander file manager |
| `borland` | Cyan and yellow on dark teal, after the Borland text-mode IDEs |
| `perfect` | White on blue, after the WordPerfect editing screen |
| `paper` | Blue ink on off-white paper, the one light accent |

The table is in the order KDOS Look, `kdos theme list` and `kdos theme next` use.

An accent is a palette of nine named colours, so it is more than a single colour. All eight
palettes are defined in one table in `libkcolor`, the KDOS colour library (`KCOL_SCHEMES` in
`src/libs/libkcolor/kcolor.h`). Each colour has a role:

| Colour | Role |
|---|---|
| `primary` | The accent itself: focus, links, the phosphor tint; the selection is it darkened on a dark accent and it on `paper` |
| `dim` | A muted version of the primary, used as a fill and never for text |
| `secondary` | A second hue for contrast: warnings, neutral messages |
| `urgent` | Errors and destructive actions |
| `deep` | The ground the palette's legibility is measured against: the window background, and the text console's |
| `text` | Body text, read on `deep` |
| `variant` | The surface colour of views, panels and popups |
| `pdark` | Visited links and secondary text |
| `backdrop` | The background behind windows |

Every colour KDOS hands to Plasma comes from this table. One generator, `kdos-theme`, reads the
table when the image is built and writes:

- the eight Plasma colour schemes, `KDOS<Title>.colors`;
- a ninth scheme, `KDOSBox.colors` (*KDOS Box* on the Colors page), which is the grey title bars of
  a [box](../06-reference/glossary.md#box) given no accent;
- the eight [global themes](../06-reference/glossary.md#global-theme),
  `org.kdos.<accent>.desktop`;
- the editor themes;
- the Konsole schemes and profiles;
- the Qt 5 palettes;
- the wallpapers;
- the login screen's colours.

The boot menu and the consoles take theirs from the same table. So an accent is the same accent
everywhere, from the firmware's menu to a terminal tab.

### How the accents are kept readable

Text is readable only when its colour differs enough from the colour behind it. That difference is
measured as a contrast ratio, such as 4.5:1, and a larger first number means more contrast. Every
accent is held to minimum ratios, called contrast floors here, and the build refuses a scheme that
falls below one.

A KDE colour scheme is divided into sets, one for each kind of surface, such as views, windows and
buttons. Each Plasma colour scheme is two backgrounds per set (a list's normal and alternate rows,
for instance) with ten roles drawn on them. A role is one use of a colour, such as normal text or
a link. Every role is solved against *both* backgrounds by calculation; none is picked by eye:

- Text roles, normal and inactive, links, and the positive, neutral and negative colours reach
  4.5:1, the WCAG AA level for normal-size text, on both backgrounds of their set. WCAG is the Web
  Content Accessibility Guidelines.
- Focus and hover decorations reach 3:1.
- Window titles reach 4.5:1 on their own backgrounds.
- A selected row reaches 4.5:1 twice. The first is its own text on the selection. The second is
  the list's ordinary text on the selection laid translucently over the list, which is how Dolphin
  and many other programs draw it. On a dark accent the selection is therefore the accent darkened
  until the ordinary text reads on it; on `paper` it is the accent with `deep` on it. A hovered
  selected row in a GTK program is the selection darkened further, so its text reads there too.
- The bevel shades Qt works out from the window background (LibreOffice's workspace is one of
  them) stay as quiet as that background. To achieve this, the window background of a dark accent
  is its `deep` moved towards grey just far enough, a move barely visible at that depth.

An accent-coloured role that misses its floor is moved towards the set's text colour one percent
at a time, so it keeps as much of its hue as the floor allows. The text console's sixteen colours
are held to their own floors by the library's self-test.

`kdos theme --audit` measures the installed schemes again on a running machine; see
[Auditing what is installed](#auditing-what-is-installed). For every role, see
[The role mapping](../03-architecture/design-language.md#the-role-mapping).

## Switching the accent

You can switch the accent in four places. All four end by running the same command, `kdos theme`:

| Where | What it does |
|---|---|
| System Settings → Colors & Themes → **KDOS Look** | One swatch per accent, each painted from its own colour scheme. A click runs `kdos theme <accent>`. Below the swatches the page compares the three places an accent is held (Plasma's colour scheme, the accent the terminals wear, and the machine's, which the screens before login wear), and **Repaint Everything** brings them back together when they differ. The page also holds the Phosphor mode switch |
| The Welcome tour's **Look** page | The same swatches, with light and dark, Phosphor mode, Night Light and reduced motion |
| KRunner | `accent amber`, `accent next` |
| A prompt | `kdos theme amber` |

Choosing a KDOS global theme on the Global Theme page, or a KDOS colour scheme on the Colors page,
works too. Those pages change only Plasma's colours. A small KDOS module in the session,
`kded-kdos`, notices the new scheme and runs `kdos theme --from-plasma <accent>`. That command
carries the accent to the terminals, the wallpaper, the lock and login screens, the boot menu and
the consoles.

Two cases behave differently:

- **An account's first login** brings only that account into step. Its scheme is the default the
  account was created with, and nobody picked it, so the boot menu, splash and login screen keep
  the machine's accent. Every pick after that, in the first session or any later one, carries to
  the whole machine.
- **KDOS Box** is listed on the Colors page among the KDOS schemes. It is the title-bar colour of
  a box with no accent, and it is not one of the eight accents. Choosing it changes Plasma's
  colours and nothing below the desktop. The same is true of any scheme that is not one of the
  eight accents.

From a prompt, the command is `kdos theme`. The comment after each line says what it does:

```sh
kdos theme              # print the accent in force
kdos theme list         # the eight accents with their theme names; the current one is marked *
kdos theme amber        # switch to amber
kdos theme next         # the next accent in the list, wrapping at the end
kdos theme prev         # the previous accent
kdos theme --audit [X]  # compare installed theme files with the palette
kdos theme style FILE   # apply a style file
kdos update theme       # switch again to the accent in force
```

A switch prints the accent and its theme name, such as `amber (KDOS-Amber)`. The boot menu, splash
and login screen belong to the whole machine, so `kdos theme` asks a background service that runs
as root, the root power service, to change them. When that service cannot be reached or refuses
the request, a second line says the boot menu, splash and login screen are unchanged, and why (see
[The boot menu, the splash and the text consoles](#the-boot-menu-the-splash-and-the-text-consoles)).

If no accent was ever chosen, the accent in force is the one Plasma's colour scheme names when
that is a KDOS scheme, and otherwise `bone`.

**Outside a Plasma session.** At a text console or over SSH, `kdos theme` records the global theme
for the next login and says `Plasma takes it at the next login`. The rest is written at once:

- the terminal programs' files, Konsole's default profile, the Qt 5 palette and the lock screen's
  wallpaper;
- when the root power service accepts the request, the boot menu, splash, text consoles and login
  screen.

The desktop wallpaper waits for the login.

**Light and dark.** `paper` is the one light accent. Quick Settings' light and dark switch, and the
Global Theme page's automatic switching, move between the dark accent in force and `paper`. KDOS
keeps that pairing pointed at the accent you chose, for as long as it names a KDOS theme. Automatic
switching by time of day is off; the Welcome tour offers it.

**After a package upgrade.** `kdos update theme` exists for package upgrades. It runs
`kdos theme <current accent>` again, which rewrites the terminal programs' files, Konsole's profile
and the Qt 5 palette in your home from the upgraded palette.

### What repaints at once, and what waits

Some programs show a new accent the moment you switch, and others show it the next time they
start. This section says which, and why.

A switch generates nothing except the terminal programs' files. Every colour scheme, global theme,
Konsole profile, Qt 5 palette and wallpaper was written when the image was built, so a switch
chooses between files that exist. `kdos theme <accent>` runs eight steps, in order:

1. It writes the accent's name to `~/.config/kdos/accent`.
2. It applies the global theme `org.kdos.<accent>.desktop`. The global theme sets the colours, the
   Plasma style, the icons, the cursor, the window decoration, the splash and the fonts, without
   touching your panels. This step also keeps the light-and-dark pairing on this accent.
3. It sets the wallpaper and the lock screen's wallpaper to the accent's, but only where the
   picture in force is a KDOS one; a picture you chose stays. The lock screen's is set outside a
   session too, so a machine installed in an accent locks onto that accent's picture from the
   first login.
4. It moves Konsole's default profile, and every open Konsole tab on a KDOS profile, to the
   accent's, and QMLKonsole's colour scheme with them.
5. It writes the terminal programs' colour files, and tells a running tmux to read its
   configuration again.
6. It points the Qt 5 programs' palette at the accent's.
7. With Phosphor mode on, it retints the CRT pass, the mode's full-screen effect, with one degauss
   pulse. The pulse is brief, and is named after the demagnetising of a real picture tube.
8. It asks the root power service to recolour the boot menu, the splash, the text consoles and the
   login screen.

What you see depends on the program:

- **Plasma and every running KDE application** repaint at once, as do the open Konsole tabs, the
  wallpaper and the CRT tint.
- **A running GTK 3 application** repaints when Plasma's GTK bridge announces the change. The
  bridge is the part of Plasma that passes its settings on to GTK programs.
- **A running GTK 4 or libadwaita application** takes the new accent the next time it starts. GTK
  4 re-reads its colours only when the dark or light preference changes, and that change reaches
  it before the bridge has written the new colours, so it reloads the colours of the switch
  before.
- **A Qt 5 program, a terminal program that reads its colours once, and the boot menu, splash,
  consoles and login screen** take the accent the next time they start as well.

Night Light (`Meta+Ctrl+Shift+N`, or `kdos toggle night-light`) is a separate feature and belongs
to KWin, the part of Plasma that draws every window. It warms the whole picture towards a lower
colour temperature, over every program, and leaves the palette as it is.

## What changes when

This section is a reference. For each file an accent switch writes, it says which program reads
the file and when that program shows the new colours.

Besides the global theme, `kdos theme` writes a file for each program that does not read KDE's
colours. Nearly all of these are programs KDOS did not write. A few of them can be told to reload,
but most read their colours once, when they start. Each therefore takes effect at a different
moment:

| What | Read by | Takes effect |
|---|---|---|
| The global theme `org.kdos.<accent>.desktop`, applied into `~/.config/kdeglobals` and its kin | Plasma, KWin and every KDE and Qt 6 application | At once |
| The wallpaper, in Plasma's desktop configuration and `~/.config/kscreenlockerrc` | The desktop and the lock screen | At once |
| `~/.config/konsolerc`, and the open tabs | Konsole, and the terminal panels of Dolphin, Kate and Yakuake | At once |
| `~/.config/qmlkonsolerc` | QMLKonsole | Next start |
| Nothing is written: the editor picks the `KDOS <Title>` editor theme whose background is the scheme's | The editor of Kate, KWrite and KDevelop | At once, unless an editor theme was chosen in the editor's own settings |
| `~/.config/tmux/themes/kdos.conf` | tmux | At once, if a tmux server is running (`kdos theme` re-sources `tmux.conf`) |
| The palette block in `~/.config/starship.toml`, between its two markers | starship | At the next shell prompt |
| `~/.config/btop/themes/kdos.theme` | btop | Next start |
| `~/.config/kdos/fzf-colors` | fzf, through `$FZF_DEFAULT_OPTS` (appended by `/etc/profile.d/30-kdos-colors.sh`) | At the next login shell |
| `~/.config/bat/themes/kdos.tmTheme` | bat | Next start; `kdos theme` rebuilds bat's cache itself |
| `~/.config/micro/colorschemes/kdos.micro` | micro | Next start |
| `~/.config/helix/themes/kdos.toml` | helix, on the host or in a box | Next start |
| `~/.config/nvim/colors/kdos.vim` | neovim | Next start |
| `~/.config/git/kdos-delta` | delta, included from the shipped git configuration | At the next diff |
| `~/.config/newsboat/kdos-colors` | newsboat, `include`d from its configuration | Next start |
| `~/.config/aerc/stylesets/kdos` | aerc | Next start |
| `~/.config/yazi/theme.toml` | yazi | Next start |
| `~/.local/share/mc/skins/kdos.ini` | mc, selected by `skin = kdos` under `[Midnight-Commander]` in `~/.config/mc/ini` | Next start |
| `~/.config/kdos/ls-colors` | `ls`, through `$LS_COLORS`, loaded by `.bashrc`, which follows `$XDG_CONFIG_HOME` as `kdos theme` does | In the next shell |
| `~/.config/qt5ct/qt5ct.conf` | Qt 5 applications, through qt5ct | The application's next launch |
| `/etc/kdos/accent` | The boot splash | The next boot |
| `/boot/efi/limine.conf` | The boot menu | The next boot |
| `/etc/vtrgb` | Every text console: the login prompt, `/etc/issue`, the login banner | The next login prompt |
| The `sddm` account's `~/.config` | The login screen | The next time it is shown |

In this table `~` is your home directory. The paths under `~/.config` and `~/.local/share` follow
`$XDG_CONFIG_HOME` and `$XDG_DATA_HOME`, two environment variables that move those directories,
when those are set.

### Files you may edit, and files you may not

KDOS replaces only what is KDOS's. Every step first reads the value in force and moves it only
while it still names a KDOS file. A wallpaper, a Konsole profile, a light-and-dark pairing or a
Qt 5 palette you chose is left exactly as you set it, so a KDOS accent switch never takes your own
choice with it. Plasma's own settings are yours in the usual way: anything you set in System
Settings lands in `~/.config` and outranks KDOS's defaults.

The generated files are different. Every terminal program's file in the table above is rewritten
on each accent switch, so an edit you make to one is lost at the next switch. Most of them carry a
header saying so. Each is replaced whole, apart from the files that are merged (see below).

Most generated files are *selected* by a second file that ships once and then belongs to you.
Change these second files freely. `kdos theme` does not touch them, apart from the starship
palette block noted in the table:

| Program | File | The line that selects the KDOS theme |
|---|---|---|
| micro | `~/.config/micro/settings.json` | `"colorscheme": "kdos"` |
| neovim | `~/.config/nvim/init.vim` | `colorscheme kdos` |
| delta | `~/.config/git/config` | an `[include]` of `kdos-delta` |
| newsboat | `~/.config/newsboat/config` | `include "~/.config/newsboat/kdos-colors"` |
| aerc | `~/.config/aerc/aerc.conf` | `styleset-name=kdos` |
| bat | `~/.config/bat/config` | `--theme="kdos"` |
| btop | `~/.config/btop/btop.conf` | `color_theme = "kdos"` |
| tmux | `~/.config/tmux/tmux.conf` | a `source-file` of `themes/kdos.conf` |
| starship | `~/.config/starship.toml` | `palette = "kdos"`; only the block between the markers is rewritten |

To keep the accent but change one colour, build on the generated theme. Your own micro scheme may
`include "kdos"`, and your own helix theme may say `inherits = "kdos"`.

The helix theme is read by the host's helix and by a helix you install in a box, because a box
shares your home directory by default. Nothing selects it for you: add `theme = "kdos"` to your own
`~/.config/helix/config.toml`.

Two programs have no separate selector file:

- **yazi** reads `theme.toml` by that exact name and layers it over its own built-in preset. The
  generated file contains only the colours the palette decides, and yazi's preset supplies the
  rest.
- **mc** is selected by a key in its own settings file, and that key is not yours. `kdos theme`
  sets `skin = kdos` in `~/.config/mc/ini` itself, changing that one key and leaving the rest of
  the file alone.

Two programs cannot take an exact colour:

- **newsboat** treats `#` as the start of a comment, so a hex colour cuts the line short and the
  entry is rejected. Its colours are the nearest of the 256 terminal colours instead.
- **lazygit** has no include mechanism and no separate theme file; its colours live in the same
  `config.yml` you edit. `kdos theme` does not write lazygit colours at all, because doing so
  would mean taking over that file and discarding your other settings.

Three files are merged, which means KDOS changes part of the file and keeps the rest:

- `~/.config/starship.toml`: only the block between its markers.
- `~/.config/mc/ini`: only the `skin` key.
- `~/.config/qt5ct/qt5ct.conf`: only the palette, style, dialog, icon theme and font keys, and
  only while the palette is a KDOS one. The rest is what qt5ct saved for you.

## Konsole and the terminal programs

Konsole is Plasma's terminal. This section says how it, and the programs you run inside a
terminal, get the accent's colours.

Konsole has one KDOS profile per accent, `KDOS <Title>`. A profile is Konsole's named set of
settings for a tab. Each KDOS profile has:

- a colour scheme of the same name;
- JetBrains Mono one point larger than the interface, because a terminal is read for longer than
  a text field;
- ligatures off, so `!=` and `->` stay two characters in the columns you typed them in. A ligature
  is two or more characters drawn as one joined shape.

The sixteen terminal colours are the accent's: plain and bold text, the accent and its secondary,
red from the urgent colour, and blue, magenta and cyan. Those last three are derived from the
palette so that `ls`, a diff and syntax highlighting keep three distinct hues in every accent. The
same sixteen are what `kdos theme` writes into tmux, btop and the other terminal programs, so a
program's palette and the terminal's agree.

`/etc/xdg/konsolerc` makes a new tab follow the desktop's light and dark state, opening in the dark
accent's profile or in `KDOS Paper`. `kdos theme` moves the default to the accent you chose, and
every open tab on a KDOS profile with it. A profile you made yourself is never moved. Dolphin's,
Kate's and Yakuake's terminal panels open in the same default.

QMLKonsole has no profiles. It names a colour scheme, `KDOS-Bone` by default, and `kdos theme`
moves it to the accent's scheme while it still names a KDOS one.

## The boot menu, the splash and the text consoles

The accent also reaches four things you see before you log in or outside the desktop. This section
says where each keeps its colours, who is allowed to change them, and when the change shows.

Each of the four reads its colours from a different place:

- The boot menu lives in `limine.conf` on the EFI system partition, the small partition the
  firmware starts the machine from.
- The boot [splash](../06-reference/glossary.md#splash), the animation shown while the machine
  starts, reads `/etc/kdos/accent`.
- Every text console reads `/etc/vtrgb`.
- The login screen reads its colours from the `sddm` account's home. SDDM is the program that
  shows the login screen.

All four belong to root, the administrator account, and they are settings for the machine, not
for your session. So `kdos theme` does not write them itself. It asks the root power service,
`kdos-powerd`, to update them (through `kdos-power accent <name>`). `kdos-powerd` is a daemon, a
program that runs in the background.

The daemon accepts the request from root and from members of the `wheel` group, the administrators'
group. For anyone else it asks polkit, the service that decides whether a user may carry out a
privileged action. It accepts only one of the eight accent names, so there is no path or free text
for a caller to supply. It then does three things:

- It writes `/etc/kdos/accent` itself.
- It copies the accent's login-screen files into the `sddm` account's home.
- It runs `kdos-bootctl theme <accent>` for the boot menu and the consoles.

The boot menu's text takes the accent, while its background stays the neutral near-black of the
KDOS artwork behind it under every accent. Paper, whose dark text would not show on it, gets Bone's
menu.

**The console palette.** The console palette is the accent's sixteen colours. `kdos-getty`, the
program that prepares a text console and then runs its login prompt, loads `/etc/vtrgb` onto each
virtual terminal (the kernel's name for a text console) before it clears the screen. The login
prompt, `/etc/issue` and the login banner are therefore drawn in the accent. Plain text uses slots
0–7 and bold text slots 8–15, and both halves come from the accent.

Bright black, slot 8, is the accent's muted text colour, not its fill. It is at least 4.5:1
against the console background, and the same colour Konsole uses for bright black, so the dimmed
figures of `htop`, `ls` and `vim` stay readable. The login banner draws the penguin's body in it,
a muted mid-tone as in Konsole.

Blue, magenta and cyan are the exception. No accent defines them, so they are fixed hues, the same
in every accent and chosen to read on a dark or a light background. A console whose eight colours
all collapsed onto one accent would have nothing left for `ls --color`, a diff or syntax
highlighting.

This command prints the colour table for an accent without writing it. The square brackets mean
the accent's name is optional; with none named, it prints the default accent's table:

```sh
kdos-bootctl palette [<accent>]
```

**When each one changes.** The four change at different moments:

- The boot menu changes on the next boot.
- The console palette changes at the next login prompt (log out of a console, or reboot).
- The login screen changes the next time it is shown.
- The splash changes partway through the next boot.

The splash changes partway because of where it starts. It starts from the
[initramfs](../06-reference/glossary.md#initramfs), the small archive the kernel unpacks into
memory and runs first, before the root filesystem is mounted. So it comes up in the accent built
into the initramfs. The startup script `/etc/init.d/rcS` then passes it the machine's accent from
`/etc/kdos/accent` as soon as `/etc` can be read. If you have never changed the accent, the two
are the same and you see nothing.

The login screen never follows day and night, so `paper`, the light accent, shows its dark partner
there.

**One look from power-on to desktop.** The splash, the login screen, KSplash (the splash between
the login and the desktop) and the lock screen are one look. Each shows the KDOS mark in the same
place on the same ground, with the clock in the monospace face (on the lock screen in the band
above the mark, on the login screen where Breeze puts it). The start therefore reads as one
continuous picture from the firmware to the desktop. The login screen's picture is the accent's
wallpaper dimmed until the login screen's text holds 4.5:1 on its brightest part.

**When the boot menu is left alone.** For an accent, `kdos-bootctl` rewrites only the global lines
of `limine.conf` that describe the menu's look, never the timeout or the boot entries. It writes
the file through a temporary copy so a power cut cannot leave it empty. Three situations leave the
boot menu as it is:

- **No bootloader configuration.** A machine with none, such as the live medium (the KDOS you
  start from the installation image) or any machine with no `/boot/efi/limine.conf`, has no boot
  menu to recolour. The splash, the console palette and the login screen still follow the accent.
- **A file that cannot be written, or a missing tool.** When a `limine.conf` exists but cannot be
  rewritten, or `kdos-bootctl` is missing, the splash and the login screen are still updated (and
  the console palette too, unless `kdos-bootctl` is missing).
- **No answer from the daemon.** When `kdos-powerd` does not answer (inside a box, where the
  daemon cannot be reached) or refuses the request, the boot menu, the splash, the console palette
  and the login screen are all left as they are. `kdos theme` prints
  `boot menu, splash and login screen unchanged (…)` with the reason.

In each of these situations, everything in your session is still switched, and `kdos theme` exits
without an error.

The boot menu's background picture does not follow the accent, for two reasons. The bootloader
cannot recolour a picture. And writing a new image to a FAT filesystem on every theme change risks
a half-written file if the power fails. So the backdrop is a single dimmed, colourless image that
suits every accent.

## Phosphor mode

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) makes the screen a CRT. It is
off by default, and one switch turns all of it on or off. From a prompt:

```sh
kdos phosphor on                    # the Subtle tuning
kdos phosphor on --preset retro     # scanlines and a curved glass
kdos phosphor on --terminus         # and Terminus as the fixed-width face, Konsole's included
kdos phosphor off                   # everything back as it was
kdos phosphor status                # on or off, the tuning, and what is refused
```

The same switch is on the KDOS Look page, on the Welcome tour's Look page and in KRunner (`phosphor
on`). It has no keyboard shortcut, so a stray key combination cannot flash the whole screen. The
mode turns on these parts:

| Part | What you see |
|---|---|
| The CRT pass | A full-screen effect in KWin over everything: a horizontal bleed, a vignette and a faint glow in the accent so black is never quite black, and with the Retro tuning scanlines and barrel curvature |
| The motion | Windows unfold from a line as they open and fold to one as they close; the desktop opens like a picture tube warming up after the login; at logout the windows fold away; the screen collapses to a dot as it locks; each accent change gives one degauss pulse |
| The accent | `bone` and `paper`, the two accents that do not read as a CRT, give way to `phosphor`; the other six are kept. Off puts the previous accent back, unless you chose another accent while the mode was on, which then stays |
| The boot splash | A CRT power-on, from the next boot, in place of the plain fade |
| The face (with `--terminus`) | Terminus (TTF) in Konsole and as the fixed-width font everywhere; the interface stays in Noto Sans |

`kdos phosphor off` puts back exactly what `on` found, key by key in your own configuration.
Before it changes anything, `on` records the value of every key it is about to change, as your own
file held it, in `~/.config/kdos/phosphor`. A setting you never made stays unset afterwards. The
one exception is the tuning below: `off` keeps it, so the next `on` starts from the look you last
chose.

**Tuning the look.** The tuning is three numbers. You edit them on the effect's own settings in
System Settings → Window Management → Desktop Effects, or choose a ready-made set with
`kdos phosphor preset subtle|retro` (type one of the two names):

| Key in `kwinrc` `[Effect-kdos_crt]` | Subtle | Retro | What it does |
|---|---|---|---|
| `Strength` | 55 | 55 | Overall strength of the pass, in percent |
| `Scanlines` | 0 | 60 | Scanline depth, in percent |
| `Curve` | 0 | 30 | Barrel curvature, in percent, scaled so no value crops the desktop |
| `Fullscreen` | off | off | Whether the pass covers a fullscreen window too |

`kdos phosphor fullscreen on|off` sets the last key. A [style file](#style-files) carries the same
tuning with an accent. Retro's scanlines lower the effective contrast of the screen, which the
accents' measured floors do not cover; Subtle draws none.

**Reduced motion.** Reduced motion stops all of the motion and keeps the still picture. You turn
animations off with `kdos toggle reduced-motion`, or by setting the animation speed to instant on
System Settings' General Behavior page. Windows then appear and close at once, the lock is
instant, and no degauss pulse runs.

### What it costs

Phosphor mode makes the graphics processor (the GPU) do more work. This section says how much, and
which setting reduces it.

While the pass is on, every frame of every screen it covers goes through the GPU twice. KWin draws
the screen into an offscreen picture and then draws that through the CRT shader, the small GPU
program that makes the CRT look. The pointer is drawn into the picture so that it curves with it.

Two savings are given up for those screens: the display's hardware cursor, and direct scanout,
where a window's frames go straight to the display without KWin redrawing them.

With `Fullscreen` off, the default, a screen showing an active fullscreen window gets direct
scanout back, so a video or a game plays untouched and its frames go straight to the display. That
setting is also the lever on battery.

### When it switches itself off

The pass runs only where KWin renders on a GPU. On software rendering, where the processor draws
the picture, the effect refuses to load. A virtual machine without 3D acceleration is one example.
The reason is that a full-screen pass per frame would be the processor's whole budget. In that
case `kdos phosphor on` says so and writes nothing.

The pass also steps aside in three situations:

- while the zoom or the magnifier is on, since magnified scanlines make text harder to read;
- on an HDR screen, which it leaves plain;
- in captures: a screenshot or a screen recording, through Spectacle or the screen-sharing portal,
  and the colour picker get the plain picture, never the CRT one.

How KWin decides, frame by frame, is in
[When a frame goes through the pass](../04-programs/kwin.md#when-a-frame-goes-through-the-pass).
For developers: `make run` boots a virtual machine without 3D and Phosphor mode cannot be turned
on there; `make run-hw` boots with virgl, which gives the virtual machine 3D acceleration, and it
can (see [Developing](../05-developer/developing.md)).

## Wallpaper

Each accent has its own wallpaper, `KDOS-<Title>`. It is a Plasma wallpaper package under
`/usr/share/wallpapers`, which means a folder holding one picture in several versions. The picture
is the KDOS penguin and wordmark, with the glow in the accent, on the accent's ground. The package
holds it in a dark and a light version and at four sizes. Plasma follows the light and dark switch
within the package by itself, and picks the size nearest the screen.

An accent switch sets the desktop's and the lock screen's wallpaper to the new accent's, but only
while the picture in force is a KDOS one. A picture you chose, in **Configure Desktop and
Wallpaper** or on the Screen Locking page, is never replaced. To go back to the accent's, choose
`KDOS-<Title>` on the same page.

## Style files

A style file bundles an accent with Phosphor mode's tuning, so you can share a whole look as one
file. This command applies the style file `retro.kdos`:

```sh
kdos theme style retro.kdos
```

A style file is plain text, one `key = value` per line; `#` starts a comment. It may contain:

| Key | Effect |
|---|---|
| `accent` | The accent to switch to. Without it, the current accent is kept |
| `crt` | Phosphor mode's `Strength` |
| `crt_scanlines` | `Scanlines` |
| `crt_curve` | `Curve` |
| `crt_fullscreen` | `Fullscreen`, `true` or `false` |

For example:

```ini
# retro.kdos
accent = amber
crt = 70
crt_scanlines = 60
crt_curve = 30
```

When you apply a style file:

- The tuning is written whether Phosphor mode is on or not, and takes effect at once when it is
  on.
- A key that is none of the above is reported and ignored, so a look that differs on a second
  machine says so.
- An unknown accent stops the command before anything is written.
- After writing the tuning, a style runs the same full switch as `kdos theme <accent>`.

## Sounds

The KDOS sound theme, `kdos`, gives the machine its own voices for these events:

- the login and logout;
- a new message;
- an error;
- a warning;
- a finished job;
- a device plugged in or removed.

The voices are short square and triangle tones. They are synthesised when the image is built and
recorded nowhere. Every other event falls through to Plasma's Ocean theme.

`kdos notify` sounds the new-message voice. To choose another theme, use System Settings' System
Sounds page. To turn event sounds off, use the Notifications page.

## Fonts

This table says which font, or face, draws which text:

| Text | Face |
|---|---|
| Everything you read in Plasma and KDE applications: menus, labels, window titles | Noto Sans, 10 points |
| Everything fixed-width: Konsole, Kate's editor, code, the splash's text, the login and lock screens' clocks, System Monitor's figures | JetBrains Mono, 10 points (11 in Konsole) |
| The text console | `ter-kdos32n`, a 16×32-pixel bitmap font built from Terminus |
| Phosphor mode with `--terminus` | Terminus (TTF) as the fixed-width face, 12 points |

The panel clock is drawn in the Digital Clock applet's own font, fitted to the panel's height, so
it grows with the display scale and the font size.

JetBrains Mono is named in two places: in `kdeglobals`, KDE's main settings file, as the fixed
face, and first for `monospace` in fontconfig, the library programs ask for fonts. So every
program that asks for "monospace" gets it. It is chosen for a tall x-height (the height of its
lower-case letters) and for telling `0` from `O` and `1` from `l` and `I` at small sizes.
`testing/monofont.py` checks its coverage of box drawing, blocks, braille, Latin, Greek and
Cyrillic, and the width of its cell.

Text is drawn with greyscale antialiasing and slight hinting. Antialiasing smooths the edges of
letters, and hinting fits their shapes to the pixel grid. This combination looks the same at every
fractional scale, in widgets and in Plasma's own Qt Quick labels alike.

### Choosing a font

System Settings → Text & Fonts sets the interface, fixed-width, small, toolbar, menu and window
title fonts and the antialiasing. A change there lands in your `~/.config/kdeglobals` and outranks
the global theme.

Konsole's font is part of its profile, set under **Settings → Edit Current Profile →
Appearance**. `Ctrl++`, `Ctrl+-` and `Ctrl+0` resize one Konsole tab.

The console font is a bitmap font with 512 glyphs (character shapes), loaded by `kdos-getty` onto
each virtual terminal before it clears the screen. Anything outside those glyphs shows as a blank
on a text console, which is why the tools that run there limit themselves to a small set of
characters.

## Theming native applications

A [native application](../06-reference/glossary.md#native-application) is a graphical application
installed on the [host](../06-reference/glossary.md#host), the KDOS system itself, and it runs with
no box. This section says how each kind of application gets the accent, and which kinds do not.

A graphical application is built with a toolkit, a library that draws its buttons, menus and
windows. Qt and GTK are two of them. Applications on the host take the accent by one of three
routes, depending on the toolkit:

| Toolkit | Route |
|---|---|
| Qt 6, KDE Frameworks | KDE's platform theme (`QT_QPA_PLATFORMTHEME=kde`, set for every login) reads the colours, fonts and icons of the global theme from `kdeglobals`, and repaints a running application on a switch |
| GTK 3, GTK 4 and libadwaita | Plasma's GTK bridge sets the Breeze GTK theme, the icons, fonts and window buttons, and writes the scheme's colours under `~/.config/gtk-3.0` and `~/.config/gtk-4.0` from the first login; a running GTK 3 application repaints on a switch, a GTK 4 one at its next start. GTK 4 opens the KDE file dialog through the portal; a GTK 3 application does when it uses GTK's native file chooser, which `GTK_USE_PORTAL=1` sends to the portal, and keeps GTK's own dialog when it builds that itself, as GIMP, Inkscape and AbiWord do |
| Qt 5 | qt5ct, under the same `kde` platform-theme name, reads `~/.config/qt5ct/qt5ct.conf`, which `kdos theme` points at the accent's palette, with the Fusion style and the KDOS icons; its Open and Save dialogs are KDE's, through the file-chooser portal |

**Qt 5 programs.** KDE's platform theme is built for Qt 6 only, and there are no KDE Frameworks
for Qt 5, so qt5ct is the only way the accent reaches VLC, LMMS and the other Qt 5 programs.
qt5ct's own settings program is hidden from the menu; a palette chosen in it is yours and stays.

**KeePassXC.** KeePassXC, a Qt 6 program, replaces the platform theme's palette with its own light
or dark style unless its theme is `classic`. A new account's `~/.config/keepassxc/keepassxc.ini`
sets `classic`. Choosing another theme in KeePassXC's settings brings its own style back.

**The text editors.** Kate's, KWrite's and KDevelop's editor draws in a syntax-highlighting theme,
which is separate from the colour scheme. With none chosen in the editor's settings, the editor
takes the installed theme whose background is exactly the scheme's view background. So
`kdos-theme` writes `KDOS <Title>` for every accent, with the terminal's sixteen colours for the
syntax, and the editor follows each switch.

**Toolkits the accent does not reach.** Tk, FLTK and Java's Swing and AWT take none of these
routes and draw their own light-grey defaults; see
[Tk, FLTK and Java programs keep their own colours](../06-reference/known-gaps.md#tk-fltk-and-java-programs-keep-their-own-colours).

**Icons and the pointer.** The `KDOS` icon theme (`KDOS-Light` for `paper`) is Breeze's icons with
the KDOS penguin where Plasma shows the KDE logo. Breeze is Plasma's standard set of icons and
widget styles. The KDOS theme follows the colour scheme: an icon drawn to take the scheme's
colours takes the accent's.

`KDOS` redraws Breeze's status and emblem marks (the information, success, warning and error
squares among them) so that their glyph is dark on a light accent. Both themes fall back to
Adwaita for the symbolic icons only GTK programs ask for. GTK and other toolkits that do no such
recolouring draw those icons in Breeze's own blue. The pointer is Breeze's, the same in every
accent.

## Theming applications inside boxes

A [box](../06-reference/glossary.md#box) is a container that one application, or one
working environment, runs in. This section says how an application in a box gets the accent.

A box has its own `/usr`, from its own distribution, so the host's themes are invisible inside it.
What a box does share by default is your home directory, at the same path on both sides, and the
session's settings [portal](../06-reference/glossary.md#portal), the service a boxed application
asks for the desktop's settings:

| Toolkit in the box | Takes the accent from |
|---|---|
| Qt, where the box's runtime includes KDE's platform integration | `~/.config/kdeglobals`, which Plasma writes into the shared home, so Breeze paints in the session's colours with no bridge |
| Qt, without it | The GTK platform theme with the Fusion style, set by the runtime's own pack metadata |
| GTK | `GTK_THEME`, which every launch sets to the theme Plasma's GTK bridge names, and the colours the bridge writes under `~/.config/gtk-3.0` and `~/.config/gtk-4.0` |

The rest of this section explains why each row works, and where it stops working.

**Why the GTK row works.** The theme is named outright. Every launch exports the environment
variable `GTK_THEME` as the theme `~/.config/gtk-3.0/settings.ini` names, with `:dark` when that
file prefers the dark variant. The variable wins over two other sources: the theme name the
settings portal hands a boxed GTK program, and the box's GSettings, a key file that holds none.

**Where the theme comes from.** The theme is in the box because the
[catalogue](../06-reference/glossary.md#catalogue)'s `base` image carries Debian's Breeze GTK theme
(light and dark, for GTK 2, 3 and 4). The `base` image is under every
[runtime](../06-reference/glossary.md#runtime) and every Debian-lane application, which is a
Debian package from outside the catalogue installed in a box of its own. The session's colours come
from the `colors.css` the bridge writes beside it.

**Qt without KDE's integration.** This row reads the same theme: the GTK platform theme takes its
palette from it. The three Qt 5 applications on the KDE runtime (Okteta, KStars and Heaptrack)
take that row too, since Debian's KDE platform integration is for Qt 6 alone.

**Two limits.** A running boxed GTK program keeps the theme and the colours it started with: an
accent switch, or a switch between dark and light, reaches it at its next start (see
[known gaps](../06-reference/known-gaps.md#a-running-boxed-gtk-program-takes-a-new-accent-only-at-its-next-start)).
A GTK 3 program that builds GTK's own file dialog shows GTK's dialog in a box too (see
[known gaps](../06-reference/known-gaps.md#a-gtk-program-that-builds-its-own-file-dialog-keeps-gtks)).

A box created with `home = private` has a home of its own and sees none of these files; see
[Box profiles](../04-programs/kdos-appbox.md#box-profiles). The full list of what a box receives is
in [The environment a box gets](../04-programs/kdos-appbox.md#the-environment-a-box-gets).

## How the theme is generated

This section and the next are for readers who want to audit or rebuild the theme files. You do not
need them to change how your desktop looks.

`kdos-theme` is the generator of KDOS's identity kit, the set of files that make up the KDOS look.
It runs when the image is built and never in a session. The build runs it from the `build.sh`, the
build script, of each [port](../06-reference/glossary.md#port) that installs what it writes. Every
colour it writes comes from libkcolor's table and nothing else:

| Subcommand | Writes | Installed by |
|---|---|---|
| `kde-colors` | `KDOS<Title>.colors`, one Plasma colour scheme per accent, and `KDOSBox.colors` for a box with no accent | `kdos-plasma-look`, into `/usr/share/color-schemes` |
| `syntax-themes` | `KDOS-<Title>.theme`, the editor theme of Kate and every KTextEditor program per accent | `kdos-theme` itself, into `/usr/share/org.kde.syntax-highlighting/themes` |
| `konsole` | `KDOS-<Title>.colorscheme` and `KDOS-<Title>.profile` per accent | `kdos-plasma-look`, into `/usr/share/konsole` |
| `qt5ct-colors` | `KDOS-<Title>.conf`, the Qt 5 palette per accent | `kdos-plasma-look`, into `/usr/share/qt5ct/colors` |
| `wallpaper` | `KDOS-<Title>/`, a Plasma wallpaper package per accent, from the master artwork | `kdos-wallpapers`, into `/usr/share/wallpapers` |
| `greeter-globals` | The colour groups merged into a `kdeglobals`, and per accent the files the login screen reads | `kdos-plasma-look`, into `/usr/share/kdos/xdg` and `/usr/share/kdos/greeter/<accent>` |
| `greeter-picture` | Any picture dimmed for an accent's login screen as its own is | `kdos-addons`, the winter picture into `/usr/share/kdos/greeter/<accent>/winter.png` |
| `contrast` | A table of every role against its floor; exit 1 when one is below | Run by `kdos-plasma-look` as a gate on every scheme it installs, and by `kdos theme --audit` |
| `accents` | The accent names, for a build that makes one file per accent | |

The port `kdos-plasma-look` writes the rest of the kit from the generated schemes:

- the eight global themes, each naming its scheme, the `KDOS` or `KDOS-Light` icons, Breeze's
  pointer, the square Breeze decoration, the `kdos` Plasma style, the fonts, the KSplash and the
  wallpaper;
- the `kdos` Plasma style itself;
- the three [desks](../06-reference/glossary.md#desk);
- the previews the Global Theme page shows.

Every colour a frame, a preview or the splash needs is looked up in the generated scheme, so no
colour is written anywhere else.

A KDE colour scheme gives each kind of text and decoration a role, and each role a colour. The
KDE role mapping, for each set of a scheme, is:

| Role | Colour |
|---|---|
| The backgrounds | Views on `variant`, windows on `deep` moved towards grey until the shades Qt derives from it are quiet, buttons, tooltips and headers on steps between them |
| Normal text | `text`; the selection's text on a selection |
| Inactive text | The background walked towards the text colour until it clears 4.5:1 on both backgrounds |
| Active text, links, positive | The accent; the selection's text on a selection |
| Visited links | `pdark` |
| Negative, neutral | `urgent`, `secondary` |
| Focus decoration | The accent, held to 3:1 |
| Hover decoration | Between the focus colour and `deep`, held to 3:1 |
| The selection | On a dark accent the accent darkened until `text` holds 4.5:1 on it, with `text` on it; on `paper` the accent, with `deep` on it |

**Why a dark accent's selection carries `text`.** KDE draws the list's ordinary text over the
selection as often as the selection's own. Dolphin lays the selection translucently over the view
and keeps the label's colour, and so do Haruna, KSudoku and every GTK program through Plasma's
bridge. The bright accent under `deep` would leave that text at under 2:1.

**Plasma's accent-colour setting.** Plasma's own accent-colour setting is never written. If it
were, Plasma would recolour the selection, links and decorations itself with colours that are not
the solved ones.

**The wallpaper.** The wallpaper generator recolours only the light of the master artwork. The
penguin is the same in every accent, and its glow and the wordmark take the accent, solved against
the ground they are drawn on.

**The icons.** The icon themes recolour nothing themselves. They inherit Breeze and set
`FollowsColorScheme`, so Plasma recolours Breeze's own icons into the scheme as it draws them.
`KDOS`'s copies of Breeze Dark's status and emblem marks name a scheme colour for the glyph Breeze
fixes white.

**The files in your home.** What a switch writes into your home, the terminal programs' files, is
generated by `kdos theme` itself from the same table, because no package can ship a file into a
home.

### Auditing what is installed

The audit compares the theme files installed on your machine with what the palette makes. The
first command audits the accent in force, and the second audits `amber`:

```sh
# does the machine match what the palette makes for the accent in force?
kdos theme --audit
kdos theme --audit amber    # the same, for amber
```

The audit asks three questions:

1. **Do the installed colour schemes still meet the contrast floors?** It measures them again with
   the build's own gate, which catches a scheme edited or replaced after the image was made.
2. **Are the accent's installed files all there?** It looks for them the way KDE does, along
   `$XDG_DATA_DIRS`. A global theme whose colour scheme is missing would apply Breeze's colours
   under the KDOS name.
3. **Are the terminal programs' files in your home what the palette makes?** It runs the same
   generators with `$HOME` and the XDG directories pointed at a scratch directory under `$TMPDIR`
   (default `/tmp`), first copying in `starship.toml` and `mc/ini`, the two files it merges into
   rather than writes, and compares the results byte for byte. Anything reported as different is
   different from what this machine's own palette produces.

The audit writes nothing outside its scratch directory and repairs nothing. To repair, run
`kdos theme <accent>`.

The command's exit status, the number a command returns when it ends, gives the result:

| Exit status | Meaning |
|---|---|
| `0` | Everything matches |
| `1` | Something differs |
| `2` | The audit could not run |

## See also

- [The design language](../03-architecture/design-language.md#colour): the palette, the role mapping and the contrast floors
- [KWin](../04-programs/kwin.md#phosphor-mode): the CRT effect and the motion of Phosphor mode
- [KDOS settings pages](../04-programs/kdos-settings.md#kdos-look): the KDOS Look page
- [The desktop](desktop.md): the desks, the panel and the fonts in use
- [Accessibility](accessibility.md): contrast, reduced motion and larger text
- [Applications](applications.md): why boxed software is themed through `$HOME`
- [The daemons](../04-programs/daemons.md#kdos-powerd): `kdos-powerd`, which writes the boot, console and login-screen files
- [The kdos command](../04-programs/kdos-command.md#kdos-theme): `kdos theme` and `kdos phosphor` in full
- [The ports catalogue](../06-reference/ports-catalogue.md): the theme, icon, wallpaper and font ports
- [How KDOS is built](../05-developer/how-kdos-is-built.md): where the default look is seeded

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 9.* Previous: [8. Applications](applications.md) · [Contents](../README.md) · Next: [10. Administration](administration.md)
