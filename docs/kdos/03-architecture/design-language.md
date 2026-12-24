# The design language

This chapter describes how KDOS looks and why it looks that way. Read it if you want to add to the
look, if you are writing KDOS code that draws on the screen, or if you are curious about the
reasons behind the desktop's appearance.

The look has a name, **KDOS Modern**. It is the identity KDOS paints over KDE
[Plasma](../06-reference/glossary.md#plasma), the desktop, from the boot menu to the lock screen.
On top of it sits **Phosphor mode**, an optional layer that makes the screen look like a CRT (a
cathode-ray tube, the glass picture tube of older monitors and televisions). It is off until you
turn it on.

The chapter covers:

- the eight accents and the colour roles they become;
- the type;
- the pieces Plasma loads to wear the look (colour schemes, global themes, a Plasma style, the
  window decoration, icons, cursor, wallpapers, sounds);
- how the screens before and after a login are made to read as one;
- motion;
- Phosphor mode;
- the smaller rule set of KDOS's text-mode tools.

Some related subjects live on other pages. How you switch accents, and what each control changes,
is in [Theming](../02-user-guide/theming.md). The code side of a settings page, widget or effect
is in [Writing desktop software](../05-developer/writing-desktop-software.md). Read
[The architecture overview](overview.md) first for where Plasma and KDOS's own components sit.

## The identity is data Plasma already loads

KDOS does not fork Plasma's look, which means it does not keep its own modified copy of it. Every
piece of KDOS Modern is a file in a format Plasma already reads, installed where Plasma already
looks. The stock settings pages (Global Theme, Colours, Plasma Style, Window Decorations, Icons,
Cursors, Splash Screen, Wallpaper, System Sounds) therefore show KDOS's choices beside KDE's, and
you can change any of them there.

Four rules hold the kit together:

- **One palette, compiled once.** The eight accents are one table in `libkcolor`, KDOS's colour
  library (`KCOL_SCHEMES` in `src/libs/libkcolor/kcolor.h`). A program called `kdos-theme`
  generates every colour scheme, Konsole scheme, Qt 5 palette, wallpaper, login-screen file,
  boot-menu palette and console palette from that table at build time. (Konsole is KDE's terminal
  program, and Qt is the toolkit KDE's programs are built with.) No second copy of a colour ships
  anywhere. A colour in a shipped KDE file that no generator wrote is a defect.
- **Derive, never fork.** Where KDOS needs a screen KDE draws, it starts from KDE's own file and
  carries a patch, a file that records a change to somebody else's source. Each patch opens with
  a `Subject:` line. Breeze is the name of KDE's own default look, and
  [SDDM](../06-reference/glossary.md#sddm) is the program that shows the login screen. The cases
  are:
  - the login screen is the Breeze SDDM theme with one patch;
  - the window decoration is Breeze with `square-corners.patch`, which adds its `SquareCorners`
    and `OutlineHighlight` keys;
  - the lock screen is Plasma's with `plasma-desktop`'s `lockscreen-clock.patch`;
  - the logout screen is Breeze's own.

  An upstream change then breaks the build, never the screen.
- **One accent is one name.** Each accent is a separately named colour scheme, `KDOS<Title>`, and
  a separately named global theme, `org.kdos.<accent>.desktop`. The reason is that Plasma applies
  nothing when it is told to apply the scheme it already has. An accent that changed under an
  unchanged name would never reach a running session.
- **Your choice is never overwritten.** Distribution defaults reach an account through Plasma's
  own defaults layer, which sits below the keys in your own files. When `kdos theme` writes into
  `~/.config`, it moves a value only while that value still names a KDOS file (a `KDOS*` colour
  scheme, a `KDOS-*` wallpaper package, a `KDOS *` Konsole profile). A wallpaper or profile you
  chose yourself survives every accent switch.

The look is carried by a handful of [ports](../06-reference/glossary.md#port). A port is one piece
of software as this repository describes it. These are the ports and what each one installs:

| Port | Installs |
|---|---|
| `kdos-theme` (`src/art`) | The build-time generator of every colour file below, and the eight editor themes `KDOS-<Title>.theme` it writes into `/usr/share/org.kde.syntax-highlighting/themes` |
| `kdos-plasma-look` (`src/desktop`) | The eight colour schemes and global themes, the `kdos` Plasma style, the three desk layouts, the Konsole schemes and profiles, the Qt 5 palettes, the login screen's files per accent, and the distribution's `kdeglobals` |
| `kdos-icons` (`src/art`) | The icon themes `KDOS` and `KDOS-Light`, the KDOS marks, and the default cursor theme for programs that name none |
| `kdos-wallpapers` (`src/art`) | The wallpaper `KDOS-<Title>` in each accent |
| `kdos-sounds` (`src/art`) | The sound theme `kdos` |
| `kdos-sddm-theme` (`src/art`) | The login screen, `/usr/share/sddm/themes/kdos` |
| `kdos-splash` (`src/art`) | The boot splash |
| `kdos-kwin-motion` (`src/desktop`) and the `kdos_crt` effect built into `kwin` | Phosphor mode |
| `breeze`, `breeze-gtk`, `kde-gtk-config`, `ocean-sound-theme`, `ttf-jetbrains-mono` (`ports/core`) | The upstream pieces the look is built over: the decoration, the cursors, the GTK theme and its bridge, the sounds KDOS inherits, the fixed-width face |

## Colour

An [accent](../06-reference/glossary.md#accent) is one of KDOS's colour palettes. There are eight
accents, and every colour KDOS shows comes from one of them.

Each accent is one row of `libkcolor`'s palette table (`KCOL_SCHEMES` in `kcolor.h`) and holds
nine named colours:

- `primary`, the accent itself;
- `dim`;
- `secondary`;
- `urgent`;
- `deep`, the ground at the far end from the text. The ground is the background colour that
  everything else is drawn on. `deep` is the darkest colour of a dark scheme and the lightest of
  a light one;
- `text`;
- `variant`;
- `pdark`;
- `backdrop`.

| Accent | Title | Light or dark | Colour scheme | Global theme |
|---|---|---|---|---|
| `phosphor` | Phosphor | dark | `KDOSPhosphor` | `org.kdos.phosphor.desktop` |
| `amber` | Amber | dark | `KDOSAmber` | `org.kdos.amber.desktop` |
| `ice` | Ice | dark | `KDOSIce` | `org.kdos.ice.desktop` |
| `bone` | Bone | dark | `KDOSBone` | `org.kdos.bone.desktop` |
| `norton` | Norton | dark | `KDOSNorton` | `org.kdos.norton.desktop` |
| `borland` | Borland | dark | `KDOSBorland` | `org.kdos.borland.desktop` |
| `perfect` | Perfect | dark | `KDOSPerfect` | `org.kdos.perfect.desktop` |
| `paper` | Paper | light | `KDOSPaper` | `org.kdos.paper.desktop` |

A few facts about the table:

- **The default is `bone`.** The table names it by `KCOL_DEFAULT_ID` rather than taking it from a
  position, so reordering the table never changes what an unconfigured machine starts in.
- **An accent is light when its ground is.** The test is `deep` at half luma or above, where luma
  is a measure of how bright a colour is. Plasma's Global Theme page uses the same rule. `paper`
  is the one light accent.
- **Plasma's light and dark switch flips between the account's dark accent and `paper`.** The
  distribution's `kdeglobals`, the file of settings every KDE program shares, names
  `org.kdos.bone.desktop` as the dark look and feel and `org.kdos.paper.desktop` as the light
  one, with automatic switching off. `kdos theme` moves the dark half to whichever dark accent is
  chosen.
- **The other files of an accent share one name.** The Konsole scheme and profile, the Qt 5
  palette and the wallpaper of an accent are all named `KDOS-<Title>`.

The desktop draws its icon labels white with a black shadow whatever the scheme. A light accent
has a light wallpaper. Under a light accent, `plasma-desktop`'s `desktop-label-light.patch`
therefore puts each label on a rounded black backing at 0.6 opacity, so the white text holds at
least 4.5:1 on any wallpaper. (A figure such as 4.5:1 is a contrast ratio, explained in the next
section.) The backing follows a change of accent at run time, with no plasmashell restart;
plasmashell is the program that draws Plasma's panels and desktop.

### The role mapping

This section says which palette colour becomes which part of a KDE colour scheme. You need it when
you change the palette or the generator, or when you want to know which role your own code has to
read.

Two terms come first. A **role** is a named colour in a scheme, such as `ForegroundNormal`, the
ordinary text colour. A **contrast ratio** says how far apart two colours are in brightness. The
Web Content Accessibility Guidelines (WCAG) 2 define it as a number from 1:1 for two identical
colours to 21:1 for black on white.

A KColorScheme file, KDE's colour scheme format, is eight colour sets: View, Window, Button,
Selection, Tooltip, Complementary, Header and the inactive Header. Each set is two backgrounds and
ten roles drawn on them. `kdos-theme kde-colors` writes one file per accent.

Every role is **solved** against both backgrounds of its set rather than picked. Solving means the
generator computes the colour so that it meets its contrast ratio on both. This matters for two
reasons:

- The palette's dark end is compressed: `deep`, `backdrop` and `variant` are within 1.19:1 of
  each other. A mapping judged by eye passes on one background and fails on the other.
- The two backgrounds of a set are exactly where KDE draws alternating rows.

| Role | Taken from |
|---|---|
| Backgrounds | View: `variant`, and `variant` 5% towards the text; Window: the window ground (below) and `variant`; Button: 9% and 11% of the text over `deep`; Tooltip 13%; Header and Complementary 7%; the inactive Header on `deep` |
| `ForegroundNormal` | `text`; the selection's text on a Selection |
| `ForegroundInactive` | The set's background walked towards its text from 56% until it clears 4.5:1 on both backgrounds |
| `ForegroundActive`, `ForegroundLink`, `ForegroundPositive` | The accent; the selection's text on a Selection |
| `ForegroundVisited` | `pdark`; the selection's text 30% into the selection on a Selection |
| `ForegroundNegative`, `ForegroundNeutral` | `urgent` and `secondary` |
| `DecorationFocus` | The accent |
| `DecorationHover` | 35% of the way from the focus colour to `deep`, backed off towards the focus colour until it holds 3:1; on a Selection, the selection 35% further from its text, which the selection's text holds 4.5:1 on |
| Selection background | On a dark accent, the accent walked towards `deep` until `text` holds 4.5:1 on it; on `paper`, the accent. The alternate row is the selection 10% further towards `deep` |
| The selection's text | `text` on a dark accent, `deep` on `paper` |

The four passages below, each opening in bold, give the reasons behind the table.

**A dark accent's selection carries the view's own text.** KDE draws the view's text over the
selection colour as often as it draws the selection's own text on it. Dolphin's and Breeze's
translucent item selection lays the selection over the view and keeps the label in the view's
text. Haruna, KSudoku, the Keyboard page's layout list and every GTK program through Plasma's
bridge do the same.

A selection that only `deep` can be read on, as the bright accent is, leaves that text at under
2:1. So on the seven dark accents the selection is the accent darkened until `text` holds 4.5:1 on
it. On `paper` the selection stays the accent, with `deep` as the text on it, and both cases
below hold.

The build measures both cases:

- the selection's own roles;
- the view's text over the selection laid at 64% over each view background, which is Dolphin's
  selected item as measured on screen.

The Selection's hover is a fill rather than an outline. Plasma's GTK bridge hands it to GTK as
the background of a hovered selected row, under the selection's text. So it is the selection
moved away from that text and held to 4.5:1 under it.

**The accent is the focus colour for marks and the link colour for text.** A dark accent's
selection is not the accent, so nothing KDOS draws to show an accent reads the selection. Which
role to read depends on what you draw:

- **A mark** (a rule, an outline, an underline, a sparkline, a swatch's stripe) reads
  `DecorationFocus`. That is `Kirigami.Theme.focusColor` in QML, `KColorScheme::FocusColor` in
  C++ and `ColorScheme-ButtonFocus` in a Plasma style SVG. It is the accent held to the 3:1
  decoration floor in every set but the Selection.
- **Text in the accent** reads `ForegroundLink` (`Kirigami.Theme.linkColor`,
  `KColorScheme::LinkText`) or `ForegroundActive` (`activeTextColor`, `KColorScheme::ActiveText`).
  That is the accent held to the 4.5:1 text floor. Focus colour on text holds only 3:1 on an
  accent that misses 4.5:1.
- **A translucent fill under text**, like a task's focus tint, stays the selection, the colour
  text is solved to read on.

These are drawn in the focus colour:

- the accent swatches of the Look page, the installer and Welcome Center;
- the splash's mark and bar;
- the meters' sparklines and scanlines;
- the key card's plate and focus frame;
- the Plasma style's rules, outlines and underlines, its slider, progress-bar and switch fills
  and its radio and check marks.

These are drawn in the link colour: the key card's section headings, the splash's percentage and
the Phosphor clock's colon. The window decoration's outline reads the palette's link colour, the
one QPalette role that holds the accent.

**Keyboard focus is the focus colour, hover the selection.** A Breeze-style push button, tool
button, drop-down button or combo box with keyboard focus is outlined in `DecorationFocus`, the
accent. The `breeze` port's `button-focus-outline.patch` does this. Hovered and pressed buttons
keep Breeze's `Highlight` outline.

Stock Breeze draws focus in `Highlight` too. On a dark accent's darkened selection that measures
about 1.6:1 against the resting frame, so a focused button barely changes. Some details of the
patched behaviour:

- When focus leaves a button, its ring fades from the accent to the resting frame over the
  style's animation.
- A Qt Quick page on `qqc2-desktop-style` gets the same colour with no fade, and its check boxes
  and radio buttons show Breeze's focus underline whenever they have focus.
- Plasma style buttons are drawn by the Plasma style, not by Breeze, and are not covered by the
  patch.

**The window ground is `deep` moved towards grey.** A colour scheme carries no Light, Mid, Dark
or Shadow. KColorScheme derives them from the Window background, and LibreOffice paints its
workspace in Mid. Most `deep` rows have one channel at zero. From such a ground KColorScheme
makes those shades the most saturated colour of the hue at a mid-grey brightness: pure blue on
`norton`, orange on `amber`.

`kdos-theme` models that derivation. It walks the ground towards the grey of its brightest
channel until no shade is more than 10 CIELAB chroma units more colourful than the ground.
(CIELAB is a standard colour space, and chroma is its measure of how colourful a colour is.) The
ground keeps its lightness, and at that depth the move is barely visible: `perfect` moves most,
from 0,15,66 to 31,39,66.

Two last points about the mapping. Every accent-coloured role that misses its floor is walked
towards the set's text one percent at a time, so it keeps as much of its hue as the floor allows
and never more. And `[General] AccentColor` is never written. Plasma's colour applicator
recolours the Selection, Link and Decoration roles whenever an accent colour is set, and what it
would write are not the solved colours. For the same reason "accent colour from wallpaper" stays
off.

### Contrast is measured at build time

KDOS does not rely on anybody's eye to judge whether text is readable. The build measures it, and
a scheme that fails cannot be installed.

A **floor** is the lowest contrast ratio a role is allowed to have. The floors are WCAG 2
contrast ratios:

- 4.5:1 for every text role and 3:1 for every decoration, each against both backgrounds of its
  set;
- 4.5:1 for the view's text over a translucent selection;
- 4.5:1 for the window titles.

The five shades Qt derives from the window ground are held to the chroma ceiling above, at the
scheme's own `[KDE] contrast`, which every merged `kdeglobals` carries too.

The measurement happens in three places:

- `kdos-theme` measures the palette before it writes a byte, and stops with an error when a role
  misses its floor.
- The build of `kdos-plasma-look` runs `kdos-theme contrast` over the files as installed, so a
  scheme that fails is a failed build, never an installed scheme.
- `testing/selftest.sh` runs the same measurement.

One more detail concerns programs that run outside a Plasma session. Examples are the login
screen, a program started through `pkexec` (the command that runs one program as another user,
normally the administrator), and an early autostart entry. Two facts meet there:

- Such a process reads colours only from the configuration directories, never from Plasma's
  per-account defaults.
- KColorScheme, the KDE library that hands a program its colours, reads the `[Colors:*]` groups
  of `kdeglobals`, never the scheme file `ColorScheme` names.

So the distribution's `kdeglobals` carries the default accent's colour groups merged in, and the
`sddm` account's own `kdeglobals` carries the machine accent's. Without them those processes draw
Breeze blue.

### Colour in KDOS's own code

If you write KDOS code that draws, you never write a colour value yourself. KDOS's settings
pages, widgets, effects, the welcome pages and the login screen take every colour from a role of
the colour scheme in force. How you read the role depends on the language:

- in QML, Qt's language for describing an interface, read `Kirigami.Theme`;
- in C++, read `KColorScheme` or the application palette;
- in a shader, a small program that runs on the graphics card, take the colours as uniforms,
  which are values the calling program passes in.

`testing/preflight.sh` enforces this. It refuses a hex colour, a `Qt.rgba()`, a named colour or a
`QColor` built from numbers anywhere under `src/desktop`.

A few colours belong to no scheme. They are generated rather than written:

- the mascot's body and the colour its rim is mixed towards, which are read out of `kdos-splash`
  at build time into the splash's `mark.js`;
- the black of a screen with nothing on it, which every handover of the power-on passes through
  and which no accent may own.

## Type

This section lists the typefaces KDOS sets and where each setting lives. A fixed-width, or
monospace, face is one in which every character has the same width.

| Use | Face | Where it is set |
|---|---|---|
| Interface, menus, toolbars, window titles | Noto Sans 10 | `kdeglobals` `font`, `menuFont`, `toolBarFont`, `[WM] activeFont` |
| The smallest readable text | Noto Sans 8 | `smallestReadableFont` |
| Fixed width: Konsole, Kate's editor, code | JetBrains Mono 10 (11 in the Konsole profiles) | `fixed`, and first for `monospace` in fontconfig |
| Phosphor mode's option | Terminus (TTF) | Set only by `kdos phosphor terminus on` or `kdos phosphor on --terminus` |

**The fixed face is KDOS's typographic signature.** It is used where a monospace means something:
the terminal, the editor, the clocks on the login and lock screens, the text of the splash, the
KDOS Phosphor clock widget, and the graphical installer's headings, facts, step marks and console
(see [The text tools](#the-text-tools)). Window titles and the rest of the interface stay in Noto
Sans.

**Text is smoothed in greyscale.** Antialiasing smooths the edges of letters, and hinting nudges
their outlines onto the pixel grid. KDOS antialiases text in greyscale with slight hinting
(`XftAntialias=true`, `XftHintStyle=hintslight`, `XftSubPixel=none`), which renders the same at
every fractional scale.

Qt Quick's distance-field text, which Plasma's labels, notifications and KSplash (Plasma's splash
screen) use, reads none of those settings. It is subpixel unless
`QSG_DISTANCEFIELD_ANTIALIASING=gray` says otherwise. The session's
`plasma-workspace/env/kdos.sh` and the login screen's `GreeterEnvironment` set that variable, so
every Qt Quick label is greyscale too.

**The fixed face is named explicitly.** Plasma's built-in default for an unset `fixed` key is
Hack, which KDOS does not ship.

**A missing glyph falls back to another fixed-width face.** fontconfig is the library programs
ask when they need a font or a substitute for a character a font lacks.
`/etc/fonts/conf.d/45-kdos-mono.conf` sets its order for `monospace`:

1. JetBrains Mono first;
2. Noto Sans Mono second, for the Latin Extended, Greek and Cyrillic that JetBrains Mono lacks;
3. Terminus (TTF) third. It is the one fixed-width face on the image with every braille pattern
   that terminal plots draw with.

A missing glyph therefore costs a different fixed-width face and never a proportional one.
`testing/monofont.py` measures each block against that chain.

**The Konsole profiles turn ligatures off.** A ligature joins several characters into one glyph. A
terminal has to show what was typed, and JetBrains Mono would join `!=` or `->` into one glyph.
The profiles open a window of 120 columns by 31 rows, which holds the shipped fastfetch and its
prompt whole and still fits a 1366x768 screen above the panel.

**Every global theme sets the same fonts.** Each theme carries the fonts in `[kdeglobals][WM]` as
well as `[kdeglobals][General]`. Plasma applies a theme's fonts from the General group, but it
decides whether the theme has fonts at all from the WM group. A theme without the WM key never
applies them.

## The pieces of the look

A [**global theme**](../06-reference/glossary.md#global-theme) (a Plasma look-and-feel package) is
what binds the pieces together. It is one directory that names a colour scheme, a style, icons
and the rest, so that they are applied together. There is one per accent under
`/usr/share/plasma/look-and-feel/org.kdos.<accent>.desktop`, generated by `genlook.py` in
`kdos-plasma-look`. Its `contents/defaults` names:

| Piece | Value |
|---|---|
| Colour scheme | `KDOS<Title>` |
| Application style | Breeze |
| Plasma style | `kdos` |
| Icons | `KDOS`, or `KDOS-Light` for the light accent |
| Cursor | `breeze_cursors` |
| Window decoration | Breeze (`org.kde.breeze`), with no side or bottom border |
| Window placement | Centred |
| Task switcher | Thumbnail grid |
| Splash screen | The theme's own KSplash |
| Wallpaper | `KDOS-<Title>` |

Every package also carries:

- its own splash;
- its desk layout script;
- a Kickoff setup script that gives the launcher the KDOS mark and the label "Start";
- three previews.

Plasma fills any missing file from Breeze's package, so a theme without its splash would show
Breeze's. The build refuses a package that lacks one. The generator draws the previews from the
scheme's roles instead of capturing them, so they are exact for every accent with no session to
photograph.

The sections below take the pieces one at a time.

### The Plasma style

The Plasma style decides how Plasma's own surfaces are drawn. KDOS's is
`/usr/share/plasma/desktoptheme/kdos`. It draws the panel, popups, tooltips, buttons, the task
manager and the pager: square frames, opaque, with a one-pixel rule in the accent.

**The pager.** The pager's cells are never filled, because their labels are drawn in the text
colour. The current desktop is an accent outline with a two-pixel accent rule along its bottom.

**Sliders, bars, marks and switches.** The style also draws the slider, the progress bar (the
volume and brightness OSD's among them), the radio and check marks and the switch. An OSD is an
on-screen display, the brief overlay that shows a level as you change it. All of these are filled
with the accent (`ColorScheme-ButtonFocus`) over a hollow track. These measurements are the
reason:

- Breeze fills them with `ColorScheme-Highlight`, the darkened selection. On a dark accent that
  parts from its groove at about 1.4:1, and its radio from the ground at about 1.1:1.
- The track is a faint text-coloured outline around the ground itself, so the fill meets the
  ground at the focus colour's 3:1 floor.
- The switch's groove and its square handle are outlined in the radio's ring, at least 4.4:1
  against the ground on every accent. Breeze's switch parts from a dark ground at about 1.5:1.

**Everything else.**

- A popup's margins are 8 pixels and its insets 4.
- The style falls back to Breeze for everything it does not draw. It ships no colour file of its
  own, so it follows whichever scheme is in force.
- Blur, background contrast and adaptive transparency are off. With no adaptive transparency,
  Panel Settings shows no Opacity choice, which `plasma-desktop`'s `panel-opacity.patch` hides.
- Each frame is installed at its own path and under `solid/`, because an opaque panel, a solid
  dialog and every tooltip and menu ask for the `solid/` path by name.

### The window decoration

The window decoration is the title bar and frame drawn around a window. KDOS uses Breeze's
decoration and configures it rather than replacing it: every corner square, the active window's
one-pixel outline in the accent, no gradient, titles aligned left
(`/usr/share/kdos/xdg/breezerc`).

Square corners and the accent outline are two options the `breeze` port's patch adds,
`SquareCorners` and `OutlineHighlight`. Stock Breeze rounds the title bar's top corners whatever
its settings say.

The title bar takes its colours from the scheme's `[Colors:Header]` set and the outline from its
link colour, the accent itself, so both follow the accent live.

A boxed application is one that runs in a [box](../06-reference/glossary.md#box), a container.
Its window differs in two ways:

- It carries a box glyph before its caption, from the sandbox patches KDOS carries against
  [KWin](../06-reference/glossary.md#kwin), KDecoration and Breeze.
- Its title bar is drawn in the colour scheme of its box's accent, through a KWin window rule
  per box; see [Window rules KDOS writes](window-model.md#window-rules-kdos-writes).

A client that draws its own title bar, as a GTK application with a header bar does, draws
neither.

### Icons

An icon theme is a named set of icons that can inherit the icons it lacks from other themes.
`KDOS` and `KDOS-Light` are thin themes over Breeze: each holds a small set of its own and
inherits the rest.

**What both themes hold.**

- The KDOS penguin under the names Plasma draws the KDE logo by (`start-here-kde`,
  `start-here-kde-symbolic` and the Plasma variants).
- `im-google` (Online Accounts' Google provider, which no Breeze release draws) as Breeze's
  `internet-services`.
- `kgpg` as Breeze's monochrome `kgpg-symbolic`, so KGpg's launcher and tray icon follow the
  scheme instead of showing its dark hicolor padlock.

**What `KDOS` adds.** `KDOS` also carries Breeze Dark's status, emblem and package marks
(`data-*` and `dialog-*`, `state-*`, `emblem-*`, `vcs-*`, `package-*` and a few others). Breeze
draws each as a shape in the accent or the positive, neutral or negative colour under a glyph
fixed white, which vanishes on the light shapes of a dark accent. The copies draw the glyph in
the colour the shape is solved against instead: the window background on a positive, neutral or
negative shape, and the selection's text on an accent one. `genstatus.py` makes them from an
installed Breeze Dark on a development host.

Two rules keep those copies from answering the wrong name:

- No emblem is copied under a name Breeze also draws as an action, so `checkmark` stays Breeze's
  plain tick rather than the filled emblem.
- Every Breeze Dark name that extends a copied one, such as `printer-error-symbolic`, is linked
  to Breeze Dark's own file, so the copy of the shorter name does not answer it.

**Where every other icon comes from.** Every other icon is inherited from `breeze-dark` or
`breeze`, then Adwaita, for the GTK symbolic names only Adwaita draws, then `hicolor`. Adwaita
(`adwaita-icon-theme`) reaches the image because `ports/base`, the list of what the installation
medium carries, names it. It does not come through a `depends =` of `kdos-icons`, which builds in
an earlier [phase](../06-reference/glossary.md#phase) than GTK and Adwaita do.

**The marks.** The marks themselves are in `hicolor`:

- `start-here-kdos` for the launcher;
- `distributor-logo-kdos` and `kdos` for the About page and `/etc/os-release`;
- `kdos-install`, the penguin with an arrow onto a tray, for the live medium's *Install KDOS*
  entry, the welcome tour's Install button and the installer's window.

`start-here-kdos` is in both themes too. KIconLoader, KDE's icon loader, tries a name's
dash-stripped forms in each theme before the next, and Adwaita's legacy `start-here`, GNOME's
foot, would otherwise answer it.

The marks are raster, the one part of the icon themes that does not follow the accent. They are
neutral so that one set sits under all eight. `genmarks.py` redraws the master artwork's green
glow in Bone's `secondary` and its wordmark in Bone's `pdark`, a mid tone that reads on a dark
ground and a light one. It reads both from `KCOL_SCHEMES`.

**How icons take the accent.** Both themes set `FollowsColorScheme=true`, which is what makes
Breeze's monochrome icons take the accent: KIconLoader recolours an inherited icon only when the
top theme asks for it. GTK and other non-KDE toolkits do no such recolouring and draw those icons
in Breeze's own blue.

GTK 4 reads the same chain. In a Plasma session Celluloid finds three symbolic names in it as
missing, which
[Known gaps](../06-reference/known-gaps.md#celluloid-draws-three-of-its-buttons-as-missing-icons)
describes.

### The cursor

There is one neutral pointer, `breeze_cursors`, for every accent.
`/usr/share/icons/default/index.theme` names it for programs that name none,
[Xwayland](../06-reference/glossary.md#xwayland)'s among them.

The pointer does not change with the accent because KWin renders a cursor theme's SVGs as they
are. A pointer per accent would be eight cursor themes and a cursor switch per accent.

No shipped profile script exports `XCURSOR_THEME` or `XCURSOR_SIZE`. KWin prefers those variables
to the Cursors page whenever both are set, and the page would stop working.

### Wallpapers

`KDOS-<Title>` is a Plasma wallpaper package per accent. It holds the KDOS mark in the accent's
colour on a dark ground in `images_dark/`, and on the light ground (Paper's `deep`) in `images/`,
at four sizes. The wallpaper therefore follows Plasma's light and dark switch with no KDOS code.
`kdos-theme wallpaper` generates the pictures from the master artwork.

The dark ground is the accent's own `deep` for a dark accent. Paper's own ground is light, so
Paper's dark pictures take the ground of its dark partner instead, the default accent Bone
(`kth_dark_partner`), whose colours the login screen shows for Paper too. The mark keeps
Paper's own colour on that ground.

A global theme's wallpaper is a default only for a desktop with none set, and Plasma reads it
once per desktop. An accent applied in a running session would leave the old wallpaper up. So
`kdos theme` sets the wallpaper itself, on each desktop whose image is still a `KDOS-*` package,
and the lock screen's the same way.

`kdos-addons` adds four more wallpaper packages that follow light and dark, chosen from the
Wallpaper page like any other. It also adds the [holiday set](#the-holiday-look): a winter
picture per accent and the animated Snowfall wallpaper.

### Sounds

The sound theme `kdos` holds the machine's own voices under the freedesktop names: the login
chime, the notification blip, the error buzz, and the device, warning and completion sounds.
`kdos-sfx render` synthesises them at build time. For every name it has no voice for, the theme
inherits Plasma's Ocean theme and then the freedesktop theme.

`[Sounds] Theme=kdos` selects it, and the login and logout sounds are on.

`kdos-winter`, the holiday set's, has bells for the login, the logout and notifications in the
same synthesis and inherits `kdos` for the rest.

### Applications outside KDE

Not every program reads a KDE colour scheme by itself. Each kind below follows the accent by a
different route, and a few do not follow it at all.

- **GTK applications** wear the Breeze GTK theme. `kde-gtk-config` keeps it in the scheme's
  colours by writing each account's GTK settings. KDOS writes nothing under `~/.config/gtk-*`
  itself.
- **Chromium** is built without its Qt theme, so its `initial_preferences` start each new profile
  on the GTK theme and KWin's title bar, where it follows the scheme like any GTK application.
- **Qt 5 applications** have no Plasma integration to read the scheme (there is no KDE Frameworks
  5), so they are themed by qt5ct: `kdos theme` points qt5ct at the accent's generated palette.
- **KeePassXC** would otherwise replace the scheme's palette with its own. The account skeleton
  sets it to its `classic` theme.
- **KTextEditor's editor** (Kate, KWrite, KDevelop) takes its colours from a syntax-highlighting
  theme, not the scheme. It picks the installed theme whose background is exactly the view's
  background, so `kdos-theme` writes one per accent from the same palette.
- **Tk, FLTK and Java's Swing and AWT** read none of these and draw their own defaults; see
  [Tk, FLTK and Java programs keep their own colours](../06-reference/known-gaps.md#tk-fltk-and-java-programs-keep-their-own-colours).
- **Boxed applications** get the colour scheme and the light or dark preference through the
  portal's Settings interface. (A [portal](../06-reference/glossary.md#portal) is how an
  application in a box asks the host for something.) The KDE runtime of the box catalogue
  installs Plasma's platform theme for the Qt applications in it.

## Where the defaults live

This section matters when you want to know why a KDE setting has the value it has, or where to
put an override of your own.

KDOS's defaults for KDE's settings are files in `/usr/share/kdos/xdg`. `XDG_CONFIG_DIRS` is the
environment variable that lists the system-wide configuration directories a program searches, in
order. The session puts `/usr/share/kdos/xdg` after `/etc/xdg` in it. A program therefore reads,
from strongest to weakest:

1. the account's own file in `~/.config`;
2. the account's Plasma defaults in `~/.config/kdedefaults`, written from the global theme, inside a
   Plasma session and in every login shell, where `/etc/profile.d/10-wayland.sh` puts the directory
   first so that a console reads the accent the desktop wears;
3. the administrator's `/etc/xdg`;
4. KDOS's `/usr/share/kdos/xdg`.

**`/etc/xdg` stays the administrator's.** An edit there outranks KDOS's default for every
account, and a package update never collides with it.

The image ships a few files there whose keys every process must read whatever its search path:

- `/etc/xdg/kdeglobals` holds only `[KDE] LookAndFeelPackage`. A process started without
  `XDG_CONFIG_DIRS` reads `/etc/xdg` alone and still has to find the machine's global theme.
- Beside it are `konsolerc`, `mimeapps.list`, the `fcitx5` input-method configuration, the boxes
  menu and two autostart entries, each listed in
  [Configuration](../06-reference/configuration.md#plasmas-files-kdos-ships).

Two KDOS programs write there:

- the installer: the accent chosen at installation as `/etc/xdg/kdeglobals`
  `LookAndFeelPackage`, the desk as `/etc/xdg/kdosrc`, and for the Tiling desk
  `/etc/xdg/kwinrc [Plugins] krohnkiteEnabled=true`, because KWin loads its scripts before the
  first login's layout script runs;
- the installer and `kdos-settingsd`: the machine's keyboard layout as `/etc/xdg/kxkbrc`, beside
  `/etc/kdos/xkb.conf`.

**`/etc/skel` carries very little.** `/etc/skel` is the template every new home is copied from.
It ships no panel layout or Plasma defaults file, because one copied into a new home would bypass
the global theme and be rewritten at the first login anyway. Its `kdeglobals` holds only the
`[KDE] LookAndFeelPackage` and `DefaultDarkLookAndFeel` pair that `kdos theme` writes outside a
session, in the seeded accent.

The image seeds `/etc/skel` with the default accent. The installer seeds it again, with
`kdos theme --account <accent>`, together with the new account's home. The accent file, the
terminal programs' colours and qt5ct, which a text console or an SSH login reads, are then the
chosen accent's from the first boot, and every account made later starts in it.

**Two more directories go in front of the list on some machines.**

- A virtual machine gets `/usr/share/kdos/xdg-vm`, which turns off the timed lock, idle dimming,
  screen blanking, and idle and lid suspend.
- The live medium gets `/usr/share/kdos/xdg-live`.

The full list of files is in [Configuration](../06-reference/configuration.md).

## One look from power-on to the lock screen

Between switching the machine on and reaching the desktop you see several screens, and different
programs draw them. They are made to read as one sequence: the same ground, the same mark in the
same place, the same accent.

Four terms below may be new to you. The compositor is the program that draws every window onto
the screen; on KDOS it is KWin. A mode set is the moment a program sets the display's resolution
and takes the screen over. KSplash is Plasma's splash screen, shown while a session starts. The
[greeter](../06-reference/glossary.md#greeter) is the program that draws the login screen.

The boot splash holds its settled frame until the compositor's first mode set. KSplash's first
frame then carries the settled frame's mark and bar at full opacity, on the same pixels, with
these differences:

- it leaves out the stage rows and the release, and adds KDE's credit;
- when the release had a line of its own on the boot splash, that line goes with it, and the rule
  and the bar move up two lines; when the release shared the name's line, nothing moves;
- it draws the wordmark's lower half from the colour scheme's roles, so that shade can change
  across the handover.

The login screen fades in out of black and back to black on a login. Between the compositor's
mode set and KSplash's first frame the pointer shows on black while `ksplashqml` starts. That
lasts under two seconds on a live boot, and up to about four after the first greeter login of a
boot ([the known gap](../06-reference/known-gaps.md#the-screen-is-black-with-the-pointer-before-ksplash)).

| Stage | Drawn by | What it shows |
|---|---|---|
| Boot menu | Limine | The menu's text in the accent's palette, on a plate that is the KDOS artwork's neutral floor under every accent (Paper's dark text cannot be read on it, so Paper draws Bone's menu) |
| Boot progress | `kdos-splash`, on the framebuffer | The mark fading in out of black, the name and release under it ("Kool Desktop Operating System 0.3"), then the boot stages under a segmented bar; at the end of `rcS` it holds its last frame until the login screen's compositor replaces it |
| Login screen | SDDM, with the `kdos` theme on its own KWin | Breeze's login layout with the KDOS mark, the clock in the fixed face, the footer "KDOS 0.3 · Plasma by KDE" naming the release as `kdos version` does, over the accent's dark wallpaper dimmed toward the scheme's ground, its tint kept, until the greeter's text holds 4.5:1 on the picture's brightest pixel, fading in out of black and back to black on a login |
| Session start | KSplash, the global theme's own | `kdos-splash`'s last frame without its stage rows, at the same pixels (but for the rule and the bar, which move up two lines when the release had a line of its own): the mark and the wordmark, its lower half shaded from the scheme's roles, the two lines under them in Terminus's scalable face (the name without the release), then the segmented bar carried on from where the boot splash's stood at the handover: 99% and one segment short, its leading segment pulsing until the desktop is up, so it never moves backwards |
| Desktop | Plasma | The KDOS desk in the accent |
| Lock screen | `kscreenlocker`, with Plasma's lock screen as `plasma-desktop`'s patch draws it | Breeze's layout in the accent's colours and wallpaper, the clock in the fixed face in the band above the mark. The wallpaper is the accent's package, not dimmed, so the name and "Unlocking failed" over the penguin's pale belly hold about 3:1 |
| Logout | Plasma's logout screen, stock Breeze | Breeze's own layout in the accent's colours, wallpaper and fonts |

**The login, lock and logout screens.** The login screen and the lock screen are drawn by the
same Breeze components, and both show the clock in the fixed face. They differ in these ways:

- The login screen's patch also changes the mark, the footer and the background. It keeps
  Breeze's placement of the clock, between the top of the screen and the user list.
- Only the lock screen moves its clock into the band above the wallpaper's mark.

A global theme cannot change the lock or logout screen, because Plasma loads both from the shell
package. So the lock screen's clock is a patch on `plasma-desktop`, `lockscreen-clock.patch`. It
sets the time and the date in the fixed face and keeps them in the top 19% of the screen, above
the wallpaper's centred mark. It leaves the date out when both do not fit there. Breeze would put
the date across the mark. The logout screen is Breeze's in KDOS's colours.

**How the accent reaches the screens before a login.** The login screen reads no light, dark or
time-of-day setting, so it always shows a dark accent: the machine's accent, or for `paper` its
dark partner. The files those early screens read are root's files, so the accent reaches them
through `kdos-powerd`:

- `/etc/kdos/accent` for the splash;
- `/etc/vtrgb` for the text console;
- the boot menu's palette;
- the `sddm` account's `kdeglobals`, `plasmarc` and `kcminputrc`, copied from
  `/usr/share/kdos/greeter/<accent>/` together with that set's `background.png` as
  `/var/lib/sddm/kdos-background.png`.

**The greeter's text has a floor.** SDDM draws the user's name, "Login Failed" and the clock in
the Complementary set's text straight over its picture, and the dark wallpaper's penguin has a
nearly white belly behind the name.

`kdos-theme greeter-globals --sddm` therefore writes `background.png` as the accent's dark
picture with every channel above the scheme's ground taken toward that ground by one factor in
linear light, and every channel at or below it kept. The picture keeps the ground's tint and the
penguin's black stays black. The factor is solved so the brightest pixel holds 4.5:1 against that
text, then measured on the written pixels and stepped down until they clear it.

Holding the brightest pixel bounds every crop a screen's aspect takes and the blur Breeze lays
under the login, because a blur never brightens past what it averages.

**The on-screen keyboard.** The greeter's environment names `QT_QPA_PLATFORMTHEME=kde`, the
session's platform theme. Its KWin hands that on to the on-screen keyboard it starts, so
`plasma-keyboard` draws its keys from the `sddm` account's `kdeglobals` rather than Qt's built-in
light palette.

How `kdos theme` reaches each of them is in [kdos theme](../04-programs/kdos-command.md#kdos-theme);
the splash and the handover are in [The splash](boot-and-init.md#the-splash).

## Motion

Motion means animation: windows opening, panels sliding, screens fading. KDOS motion is short,
and one setting controls all of it.

`kdeglobals` sets `AnimationDurationFactor=0.5`, half of KDE's own. Every Plasma and KWin
animation scales by that key, and `0` turns every one of them off. That one key is the switch for
reduced motion:

- the Welcome tour's accessibility and look pages offer it;
- System Settings' animation speed slider sets it;
- every KDOS motion reads it too.

A motion KDOS switches rather than times, such as Snowfall's particles or the Phosphor Clock's
blink, is off while `Kirigami.Units.longDuration` is 1 or less. Plasma's units never go below 1
millisecond, because an animator of 0 does not fire, so reduced motion reads as 1 and a test for 0
would leave the motion running at every speed.

KDOS Modern adds no motion of its own past that:

- KWin's own effects run as KDE ships them.
- The login screen fades in and out of black rather than moving.
- KSplash's first frame carries the boot splash's settled mark and bar at full opacity, after the
  pointer has shown on black while `ksplashqml` starts.

Phosphor mode adds the motion of a CRT, every duration below scaled by the factor:

| What moves | Effect | Duration |
|---|---|---|
| A window opening out of a hairline across its middle | `kdos_unfold` | 160 ms |
| A window closing: folded to a line, the line pinched to a dot | `kdos_unfold` | 140 ms |
| The desktop opening out of a line across the splash when KSplash closes | `kdos_login` | 900 ms |
| Each window folding away while the session quits | `kdos_quit` | 450 ms |
| The whole screen collapsing to a line and a dot at lock and logout | `kdos_crt` | 350 ms, then 100 ms |
| A degauss when the colour scheme's accent changes | `kdos_crt` | 400 ms, one pulse |

Two rules hold every motion here:

- **Nothing waits for one.** Keys and the pointer act on the end state at once, and a motion
  never shows anything the end state does not.
- **The end state is the picture wherever nothing moves.** With the factor at `0`, on a software
  renderer, and in a screenshot, a window is where it ends up and the screen is the screen.

The degauss is one pulse, under the three flashes a second that a flashing screen may not exceed.

## Phosphor mode

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) is the CRT layer: an effect over the
whole screen, with matching window motion, that you can turn on if you like the look of an old
monitor. It is off by default and off for every new account. Three things switch it:

- one command, `kdos phosphor on|off`;
- the switch on the Welcome tour's look page;
- the `kdos_crt` entry on System Settings' Desktop Effects page.

It has no keyboard shortcut, so a stray chord (a key combination) cannot flash the whole screen.

`kdos phosphor on` does six things, in this order:

1. asks KWin whether `kdos_crt` is supported and refuses, changing nothing, when it is not: the
   effect needs GPU rendering, and a software-rendered session (a plain virtual machine, `make run`)
   prints `phosphor mode needs GPU rendering (this session renders in software)`;
2. records every key it is about to change, as the account's own file had it, in
   `~/.config/kdos/phosphor`, so `off` puts each back exactly;
3. loads `kdos_crt` and the three motion effects, and unloads KWin's own `login` and
   `sessionquit` effects, which two of them replace;
4. switches `bone` or `paper`, the two accents that do not read as a CRT, to `phosphor`, and keeps
   any other accent as chosen; `off` restores the previous one;
5. with the Terminus option, sets the fixed face and a Konsole profile to Terminus (TTF); the
   interface stays in Noto Sans, because Terminus covers Latin, Greek and Cyrillic only;
6. sets the boot splash's motion to the CRT power-on.

**How the effect is built.** The effect is built into KWin by a patch KDOS carries
(`kdos-crt.patch` in the `kwin` port). It cannot be a separate plugin, because KWin refuses an
effect built outside it against any other KWin release, point releases included.

**What it draws.** It paints each output (each screen) into an offscreen picture and draws it
back through a CRT shader: a horizontal bleed, scanlines, a vignette, barrel curvature and a
faint floor in the accent.

**The presets.** Two presets set its three values in `kwinrc [Effect-kdos_crt]`. You choose one
with `kdos phosphor preset subtle|retro` or `kdos phosphor on --preset <name>`:

| Preset | `Strength` | `Scanlines` | `Curve` |
|---|---|---|---|
| Subtle (the default) | 55 | 0 | 0 |
| Retro | 55 | 60 | 30 |

What it costs, and when it stands aside:

- The scene is composited on every frame of every output it draws, the hardware cursor plane and
  direct scanout are given up, and the pointer is drawn into the picture, so it curves with it.
  (Direct scanout is when a window's picture goes straight to the display without being
  composited first.)
- With `Fullscreen` unset or `false`, the default, an output showing an active fullscreen window
  gets direct scanout back, so a game or a video plays untouched; `kdos phosphor fullscreen on`
  draws the effect over fullscreen windows too.
- It refuses HDR (high dynamic range) outputs, and stands aside while zoom or the magnifier runs.
- Screenshots, screencasts and the colour picker get the plain picture.
- Retro's scanlines lower the effective contrast of the screen, which the scheme's measured floors
  do not cover; Subtle draws none.

**Controlling it from other programs.** The effect's state and its power-down are exported on
KWin's bus name as `io.kdos.Crt1` at `/io/kdos/Crt1`, which
`kdos phosphor collapse|unfold|degauss` calls. The bus is D-Bus, the message bus desktop programs
use to call one another.

How to switch it, and its effect on accessibility, are in [Theming](../02-user-guide/theming.md).

## The holiday look

The holiday look is a winter set: pictures, falling snow, bells and a snowy boot. It is opt-in
and off everywhere by default. Nothing switches it by date:

- the welcome tour has a page in December that offers it;
- `kdos season on|off` is the one switch
  ([kdos season](../04-programs/kdos-command.md#kdos-season));
- a machine still wearing it after 6 January is asked once whether to put it away.

It adds no accent and no colour of its own. It has four parts:

- **The winter pictures.** `org.kdos.winter.<accent>`, one wallpaper package per accent from
  `kdos-addons`, drawn as SVG at build time from `KCOL_SCHEMES`: a night sky in the accent's ground,
  a pixel moon in its glow, stepped pines in its `dim` with snow on their boughs, a drift and three
  depths of square flakes. The dark picture is drawn on the accent's own night (the default
  accent's for Paper). The light one is drawn on Paper's ground, with the accent's dark tone where
  the dark picture has its text colour. They are named `org.kdos.*`, not `KDOS-*`, so an accent
  switch never takes one you picked by hand; while the look is on, `kdos theme` moves the ones it
  placed to the new accent's.
- **Snowfall.** `org.kdos.snowfall`, a Plasma wallpaper plugin: the winter picture with
  QtQuick.Particles flakes over it, in `Kirigami.Theme`'s text colour on a dark ground and its
  highlight on a light one. With reduced motion the picture stands alone, still; its own painted
  flakes keep it a snow scene. It pauses while a maximised or full-screen window covers its screen.
  `kdos season` and the welcome tour offer it only on GPU rendering: on a software renderer its
  flakes keep several processor cores busy.
- **Bells.** The `kdos-winter` sound theme ([Sounds](#sounds)).
- **The boot and the login.** The `snow` splash motion, which is Modern with flakes behind the
  mark for the first seconds and Modern's settled frame after, and the winter picture behind the
  login screen, dimmed to the greeter's text floor like its own picture. These are the machine's,
  and on only when asked (`kdos season on --splash`); see
  [The splash](boot-and-init.md#the-splash).

`kdos season` touches only values that are KDOS's: a desktop or lock screen still on a `KDOS-*`
picture or none, and the `kdos` sound theme or none. It records each key before changing it, so
`off` gives every one back exactly, the way `kdos phosphor` does.

## Desks

How the panels are laid out is part of the look. KDOS ships three layouts, the
[**desks**](../06-reference/glossary.md#desk), as Plasma layout templates:

- **KDOS**: one bottom panel. This is the default.
- **Dock**: a top bar and a centred floating dock.
- **Tiling**: a top bar, with automatic tiling on.

Every global theme's layout script lays out the desk the account picked
(`kdosrc [Desk] Layout`), never a fixed one, so applying any accent's layout gives back the same
panels.

The Welcome tour's Desk page offers the three, and `kdos desk` switches between them. Switching
replaces the panels after copying the old arrangement aside.

The desks themselves are in [The desktop](../02-user-guide/desktop.md); what the Tiling desk does to
windows is in [The window model](window-model.md#auto-tiling).

## The text tools

A few KDOS programs draw in a terminal rather than on Plasma. The installer's text front end
(`kinstall`, for serial and unattended installs) and the build's own front end `kdosbuild` are
among them. This section is for you if you write or change one of them.

**The graphical installer wears their look on Plasma.** `kdos-installer-gui` is Qt code and draws
with Kirigami, but it takes its shape from the text tools rather than from a settings page. Its
pieces, each a QML component in `src/desktop/kdos-installer-gui/qml/`:

- **`StepMark`**, a step's state as a boot log marks it: `[ OK ]`, `[ .. ]`, `[FAIL]`, `[SKIP]`,
  and `[    ]` for a step waiting or a state it does not know;
- **`Readout`**, facts as a system-information tool prints them: a title over a rule of dashes,
  each key padded with spaces to one width and its value after it;
- **`TerminalBanner`**, the block-letter KDOS that heads every source file of the tree, over the
  release's name;
- each page's heading as a prompt, `> ` and the heading.

All of it is in the fixed face, with the face's ligatures off where text is shown as typed, and it
takes no colour of its own: the accent reaches text as `Kirigami.Theme.linkColor`, a failure is
`negativeTextColor`, a step running `neutralTextColor`, and what is waiting `disabledTextColor`.
It is not Phosphor mode and draws no shader of its own: it follows the session's accent and
fixed face like any Qt window, so [Phosphor mode](#phosphor-mode)'s accent switch, its Terminus
option and the `kdos_crt` effect over the output all reach it. The rest of this section is about
the cell toolkit, which it does not use. How the installer applies these pieces, page by page, is
in [kinstall](../04-programs/kinstall.md#the-graphical-installer).

They draw with `libktui`, KDOS's cell toolkit. A terminal screen is a grid of character cells,
and the toolkit draws into those. The tools follow the same palette as the desktop through
`libkcolor`'s eight [**slots**](../06-reference/glossary.md#slot). A slot is a named colour role
that takes its colour from the accent in force:

| Slot | Role | Scheme colour |
|---|---|---|
| `KT_ACCENT` | The accent | `primary` |
| `KT_ERR` | Urgent | `urgent` |
| `KT_WARN` | A caution, not a failure | `secondary` |
| `KT_TEXT` | Body text | `text` |
| `KT_MID` | Labels, secondary text, rules | `pdark` |
| `KT_DIM` | A fill | `dim` |
| `KT_SURFACE` | Raised chrome background | `variant` |
| `KT_BG` | The background | `backdrop` |

**Why eight.** There are eight slots and no more because the console font has 512 glyphs. The
Linux console uses the foreground intensity bit as the ninth glyph bit, so colours 8 to 15 cannot
be a foreground. Designing for eight means a text console and a terminal window show the same
picture.

**Bright black.** Some programs do reach bright black (colour 8: SGR 90, or bold 30; SGR is the
terminal escape sequence that sets colour and style). For those, the console palette
`/etc/vtrgb` and the terminal palettes give it `kcol_muted()`, never `dim`, so de-emphasised text
in `htop`, `ls` or `vim` holds 4.5:1 on the ground. The login banner's penguin body is drawn in
it.

Three rules follow from the measured contrasts:

- **`KT_DIM` is a fill, never a label.** As a foreground it measures 1.42:1 to 2.12:1 against the
  surface and background slots; `KT_MID` measures 3.40:1 to 6.30:1. A label is `KT_MID`, and
  `testing/preflight.sh` refuses any text draw whose foreground can be `KT_DIM`. Text that must be
  muted and still readable takes `kcol_muted()`, which clears 4.5:1 on `deep` in every accent.
- **A selected row is `KT_DIM` under `KT_TEXT`, and the accent is one cell.** In a focused pane the
  row is filled `KT_DIM`, its label stays `KT_TEXT` (8.30:1 at worst), and the marker `►` takes the
  accent wherever the accent clears 4.5:1 on the fill, `KT_TEXT` where it does not. An unfocused
  pane keeps the marker and loses the fill. `ktui_sel_row()` draws it, and no program works it out
  for itself.
- **Emphasis is a fill with swapped slots, never the reverse attribute.** The reverse attribute
  inverts only the cells a character covers and leaves a hole at every space.

## The glyph tiers

A glyph is the drawn shape of one character. What a text tool can draw depends on the terminal it
runs in, so `libktui` picks one of three
[tiers](../06-reference/glossary.md#glyph-tier) from the terminal's capabilities. UTF-8 in the
table is the encoding that lets a terminal show characters beyond plain ASCII.

| Tier | When | Box drawing and symbols | Bars and charts |
|---|---|---|---|
| rich | UTF-8, not a Linux console | `glyph_utf8` | Eighth blocks, 8 levels |
| vt | UTF-8 on a Linux console | `glyph_utf8` | `░ ▒ █`, 3 levels |
| ascii | No UTF-8 | `glyph_ascii` | `. : #`, 3 levels |

**One table for two tiers.** The box-drawing and symbol table, `glyph_utf8` in
`src/libs/libktui/ktui_draw.c`, is the same for the rich and vt tiers. It therefore stays inside
what the console font `ter-kdos32n` can draw. A character the font lacks is a blank on the
console, and nothing reports it.

**What the console font has.**

- It has `░ ▒ █`, the single box-drawing set, the double rules `═ ║`, the double corners
  `╔ ╗ ╚ ╝` and `╬`, and `· • ■ … ° ↑ ↓ ◀ ▶`.
- It has no eighth or half blocks, no `▓`, no braille, and no double tees.

`testing/preflight.sh` reads the built font and refuses a `glyph_utf8` entry it cannot draw.

**Titles and widths.** A frame's title is bracketed `[ like this ]` in ASCII, because the
brackets read the same at all three tiers. Display width is measured by the toolkit's own table,
`ktui_wcwidth`. The console's font has no wide characters, so a wide character on the console is
written as one `?`.

## The checklist

Use this list before you call a piece of drawing code done. KDOS code that draws on the desktop
(a settings page, a widget, an effect, a welcome page, a theme) is not finished until every line
is answered:

1. Every colour from a role of the scheme in force (`Kirigami.Theme`, `KColorScheme`, a shader
   uniform), and none written as a literal; the preflight check passes.
2. Readable in all eight accents, `paper` included, and at the 4.5:1 text floor in each.
3. Text in the interface face; the fixed face only where a monospace means something.
4. Every motion through `animationTime()` or Kirigami's durations, so `AnimationDurationFactor`
   scales it and `0` stops it, with the end state complete on its own.
5. An accessible name on every control, so the screen reader can say what it is.
6. Square where KDOS draws a frame; Breeze's own components wherever Plasma provides one.
7. Nothing written into a person's settings unless the value there is still KDOS's own.

A text tool answers a shorter list:

- colour from slots;
- `KT_MID` for labels;
- fills for emphasis;
- the selection drawn by `ktui_sel_row()`;
- a look at the vt tier before believing it works on the console.

## See also

- [Theming](../02-user-guide/theming.md) — choosing an accent, Phosphor mode and the fonts, as a user
- [The desktop](../02-user-guide/desktop.md) — the desks, the panel and the shortcuts
- [The window model](window-model.md) — where windows go, and the rules that colour a box's title bar
- [KWin](../04-programs/kwin.md#phosphor-mode) — the CRT pass and the window motion as KWin runs them
- [The Plasma shell](../04-programs/plasma-shell.md#the-desks) — the desks and the panels they lay out
- [Boot and init](boot-and-init.md) — the splash and the handover to the login screen
- [Writing desktop software](../05-developer/writing-desktop-software.md) — writing a settings page, widget or effect that follows this chapter
- [The C libraries](../05-developer/c-libraries.md) — `libkcolor` and `libktui`
- [The kdos command](../04-programs/kdos-command.md) — `kdos theme`, `kdos phosphor` and `kdos desk`
- [Accessibility](../02-user-guide/accessibility.md) — reduced motion, contrast and the screen reader
- [Configuration](../06-reference/configuration.md) — every settings file KDOS ships
- [Glossary](../06-reference/glossary.md) — accent, global theme, Phosphor mode and the other terms used here

<!-- book-nav -->
---

*Part III — Architecture, chapter 18.* Previous: [17. The security model](security-model.md) · [Contents](../README.md) · Next: [19. The window model](window-model.md)
