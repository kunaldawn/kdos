# Theming

This chapter is for changing how KDOS looks: the colours, the wallpaper, the fonts, the sounds, and
the optional CRT look called Phosphor mode.

To change the colours, run:

```sh
kdos theme amber
```

or click a swatch in System Settings → Colors & Themes → **KDOS Look**. The desktop, the open
terminals, the wallpaper, the login and lock screens, the boot menu and the text consoles all take
the new colours, and you do not have to log out.

## The eight accents

The KDOS look comes in eight colour schemes, called [accents](../06-reference/glossary.md#accent):

| Accent | Character |
|---|---|
| `phosphor` | Green on near-black |
| `amber` | Amber on warm black |
| `ice` | Cyan and pale blue on blue-black |
| `bone` | Warm off-white on near-black, and the default |
| `norton` | Yellow and cyan on deep blue, after the Norton Commander file manager |
| `borland` | Cyan and yellow on dark teal, after the Borland text-mode IDEs |
| `perfect` | White on blue, after the WordPerfect editing screen |
| `paper` | Blue ink on off-white paper, the one light accent |

### How the accents are kept readable

The build refuses an accent whose text is hard to read. Text has a contrast of at least 4.5:1 on
every background it is drawn on, a selected row included, and the frames that mark focus at least
3:1. [The design language](../03-architecture/design-language.md#the-role-mapping) has the colour of
each role.

## Switching the accent

```sh
kdos theme              # print the accent in force
kdos theme list         # all eight; the current one is marked *
kdos theme amber        # switch to amber
kdos theme next         # the next accent; prev is the one before
```

KRunner does the same: type `accent amber` or `accent next`. So do the Welcome tour's **Look** page,
and the Global Theme and Colors pages of System Settings when you pick a KDOS theme there.

KDOS Look also says when the desktop, the terminals and the machine hold different accents.
**Repaint Everything** brings them together.

**The machine's part.** The boot menu, the splash, the text consoles and the login screen belong to
the whole machine. A member of `wheel` changes them with the accent; anyone else is asked for an
administrator's password. When they cannot be changed, `kdos theme` prints `boot menu, splash and
login screen unchanged`, with the reason, and still switches your session.

**At a text console or over SSH**, `kdos theme` records the accent, and the desktop takes it at the
next login.

**Light and dark.** The light and dark switch moves between your dark accent and `paper`. Switching
by the time of day is off until you turn it on in the Welcome tour or on the Global Theme page.

**After an update**, your first login writes the generated files in your home again, with the new
version's colours. It keeps an mc skin and the qt5ct style, icons and fonts you chose.
`kdos update theme` applies the whole accent again at any time.

## What changes when

| When | What takes the new accent |
|---|---|
| At once | Plasma, KDE and Qt 6 applications, open Konsole tabs, the wallpaper, running GTK 3 applications, tmux |
| At the next prompt or shell | starship, fzf, `ls`, delta |
| At the program's next start | GTK 4, Qt 5, Tk and FLTK applications, btop, bat, micro, helix, neovim, newsboat, aerc, yazi, mc, and applications in boxes that use GTK |
| The next time it is shown | The login screen, and a text console at its next login prompt |
| At the next boot | The splash and the boot menu |

The live medium's own boot menu is read-only and keeps its colours. Yakuake's terminal takes the
accent, but the frame around it has a skin of its own.

Night Light (`Meta+Ctrl+Shift+N`) is separate. It warms the whole picture and leaves the accent as
it is.

### Files you may edit, and files you may not

KDOS never replaces a choice of yours. A wallpaper, a Konsole profile or a Qt 5 palette you picked
stays when the accent changes.

The files `kdos theme` generates are different: **it rewrites them at every switch and at the first
login after an update, and your edits to them are lost.** Edit the program's own configuration beside them instead. KDOS ships that file once,
with one line that selects the KDOS theme, and then leaves it to you.

| Program | Generated, do not edit | Yours, and the line that selects the theme |
|---|---|---|
| aerc | `~/.config/aerc/stylesets/kdos` | `~/.config/aerc/aerc.conf`: `styleset-name=kdos` |
| bat | `~/.config/bat/themes/kdos.tmTheme` | `~/.config/bat/config`: `--theme="kdos"` |
| btop | `~/.config/btop/themes/kdos.theme` | `~/.config/btop/btop.conf`: `color_theme = "kdos"` |
| delta | `~/.config/git/kdos-delta` | `~/.config/git/config`: an `[include]` of it |
| helix | `~/.config/helix/themes/kdos.toml` | `~/.config/helix/config.toml`: add `theme = "kdos"` yourself |
| micro | `~/.config/micro/colorschemes/kdos.micro` | `~/.config/micro/settings.json`: `"colorscheme": "kdos"` |
| neovim | `~/.config/nvim/colors/kdos.vim` | `~/.config/nvim/init.vim`: `colorscheme kdos` |
| newsboat | `~/.config/newsboat/kdos-colors` | `~/.config/newsboat/config`: `include "~/.config/newsboat/kdos-colors"` |
| mc | `~/.local/share/mc/skins/kdos.ini` | `~/.config/mc/ini`: `skin = kdos`, which KDOS sets itself |
| tmux | `~/.config/tmux/themes/kdos.conf` | `~/.config/tmux/tmux.conf`: a `source-file` of it |
| yazi | `~/.config/yazi/theme.toml` | none: yazi reads the file by its name. To keep your own version, delete its first line |
| fzf, `ls` | `~/.config/kdos/fzf-colors`, `~/.config/kdos/ls-colors` | none |

To keep the accent and change one colour, build on the generated theme: `include "kdos"` in a micro
scheme of your own, or `inherits = "kdos"` in a helix one.

In four files KDOS changes only its own part: the blocks between the markers in
`~/.config/starship.toml` and `~/.Xdefaults`, the `skin` key in `~/.config/mc/ini`, and the palette,
style, icon and font keys in `~/.config/qt5ct/qt5ct.conf`. lazygit has no theme file of its own, so
KDOS leaves it alone.

## Konsole and the terminal programs

Konsole has one profile for each accent, `KDOS <Title>`, in JetBrains Mono. A switch moves the
default profile and every open tab that uses a KDOS one. A profile you made is never moved. The
terminal panels of Dolphin, Kate and Yakuake use the same default.

Programs in the terminal use its sixteen colours, which every accent keeps apart: red, green,
yellow, blue, magenta and cyan stay distinct, so `ls`, a diff and syntax highlighting stay readable.

## The boot menu, the splash and the text consoles

These read the machine's accent, not yours:

| What | Where its colours are | Changes |
|---|---|---|
| The boot menu | `/boot/efi/limine.conf` | At the next boot |
| The splash | `/etc/kdos/accent` | Partway through the next boot, when `/etc` can be read |
| The text consoles | `/etc/vtrgb` | At the next login prompt |
| The login screen | The `sddm` account's home | The next time it is shown |

The boot menu's picture is the same under every accent; only its text changes. `paper`, whose dark
text would not show there, gives the boot menu `bone`'s colours and the login screen its dark
partner's. `kdos-bootctl palette [<accent>]` prints an accent's console colours without changing
anything.

## Phosphor mode

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) turns the screen into the glass tube of an
old monitor. It is off by default:

```sh
kdos phosphor on                    # a soft glow
kdos phosphor on --preset retro     # scanlines and a curved glass
kdos phosphor on --terminus         # and the Terminus font in terminals
kdos phosphor off                   # everything back as it was
kdos phosphor status                # on or off, and what is refused
```

The same switch is on the KDOS Look page, in the Welcome tour and in KRunner (`phosphor on`).

While it is on, a full-screen effect draws the glow, windows unfold from a line as they open, and the
screen collapses to a dot as it locks. The next boot shows a CRT power-on. `bone` and `paper` do not
look like a CRT, so they give way to `phosphor` until you turn the mode off. An accent you choose
while it is on stays.

`kdos phosphor off` restores every setting `on` changed, except the tuning:

| Key in `kwinrc` `[Effect-kdos_crt]` | Subtle | Retro | What it does |
|---|---|---|---|
| `Strength` | 55 | 55 | Strength of the whole effect, in percent |
| `Scanlines` | 0 | 60 | Depth of the scanlines, in percent |
| `Curve` | 0 | 30 | Curvature of the glass, in percent |
| `Fullscreen` | off | off | Whether it also covers a fullscreen window |

Choose a tuning with `kdos phosphor preset subtle` or `kdos phosphor preset retro`, or edit the
numbers in System Settings → Window Management → Desktop Effects. `kdos phosphor fullscreen on` sets
the last one. Scanlines lower the contrast of text, and the accents' measured contrast does not allow
for that.

**Where it does not run.** The mode needs a graphics processor. Without one, as in a virtual machine
with no 3D acceleration, `kdos phosphor on` says so and changes nothing. The effect also steps aside
while the screen is magnified, on an HDR screen, over a fullscreen video or game, and in screenshots
and recordings.

**What it costs.** Every frame is drawn twice, which uses more power on a laptop.

`kdos toggle reduced-motion` stops the motion and keeps the still picture.

## Wallpaper

Each accent has its own wallpaper, `KDOS-<Title>`, in a light and a dark version. A switch changes
the desktop's and the lock screen's picture only while it is a KDOS one. To go back to the accent's
after choosing your own, pick `KDOS-<Title>` in **Desktop and Wallpaper**. The lock screen shows the
same picture dimmed, or lightened on `paper`, so that the text on it stays readable.

[`kdos season`](../04-programs/kdos-command.md#kdos-season) turns the winter wallpaper, sounds and
snow on and off.

## Style files

A style file holds an accent and a Phosphor mode tuning, so you can share a look:

```ini
# retro.kdos
accent = amber
crt = 70
crt_scanlines = 60
crt_curve = 30
```

```sh
kdos theme style retro.kdos
```

The keys are `accent`, `crt` (the strength), `crt_scanlines`, `crt_curve` and `crt_fullscreen`
(`true` or `false`). The file does not turn Phosphor mode on; the tuning waits until you do. An
unknown key is reported and ignored. An unknown accent stops the command before it changes anything.

## Sounds

The `kdos` sound theme has its own tones for login, logout, messages, errors, warnings, finished jobs
and devices; other events use Plasma's Ocean theme. Choose another theme on System Settings' System
Sounds page, and turn event sounds off on the Notifications page.

## Fonts

| Text | Font |
|---|---|
| Menus, labels and window titles | Noto Sans, 10 points |
| Terminals, code and everything fixed-width | JetBrains Mono, 10 points, 11 in Konsole |
| The text consoles | `ter-kdos32n`, a 16×32-pixel bitmap of 512 characters. Any other character shows as a blank |
| Phosphor mode with `--terminus` | Terminus, 12 points, for fixed-width text |

Change them on System Settings → Text & Fonts. Your choice is kept in `~/.config/kdeglobals` and
outranks the accent's. Konsole's font is in its profile, under **Settings → Edit Current Profile →
Appearance**; `Ctrl++`, `Ctrl+-` and `Ctrl+0` resize one tab.

## Theming native applications

| Made with | How it takes the accent |
|---|---|
| Qt 6, KDE | It reads `~/.config/kdeglobals` and repaints at once |
| GTK 3, GTK 4 | Plasma writes the Breeze theme and the colours under `~/.config/gtk-3.0` and `~/.config/gtk-4.0` |
| Qt 5, such as VLC and LMMS | It reads `~/.config/qt5ct/qt5ct.conf` |
| Tk, FLTK | It reads the block `kdos theme` writes at the top of `~/.Xdefaults`. A line of yours below the block wins. fldigi and flrig use colours of their own |
| Java (Swing, AWT) | It does not |

Kate and the other KDE editors pick the KDOS syntax theme that matches the accent, unless you chose
one in the editor. KeePassXC follows the accent while its own theme is `classic`, which a new account
starts with.

A few programs, such as GIMP and Inkscape, draw GTK's own file dialog instead of KDE's.

## Theming applications inside boxes

A box has its own programs and themes, but it shares your home directory, and the accent reaches it
that way:

| Made with | How it takes the accent |
|---|---|
| KDE and Qt 6, on the catalogue's KDE runtime | `~/.config/kdeglobals` in the shared home |
| Other Qt 6 | The GTK theme, which Qt follows |
| Qt 5: Scribus, Luminance HDR, COLMAP, PulseView, PyMOL | qt5ct, at its next start. [Others stay light](../06-reference/known-gaps.md#some-boxed-qt-5-programs-stay-light) |
| GTK | KDOS's Breeze theme, and the colours Plasma wrote to your home |

**Flatpaks** read the GTK colours and `~/.config/kdeglobals` from your home, which
`~/.local/share/flatpak/overrides/global` allows. KDOS writes that file once and leaves your changes to it
alone. `kdos theme` writes the accent's colours whole into `kdeglobals` for them, unless you picked an
accent colour of your own on the Colors page. If a Flatpak loses the colours after you chose a scheme on
that page, run `kdos theme <accent>` again.

A running GTK program in a box takes a new accent at its next start. A box created with
`home = private` has a home of its own and sees none of this (see
[Box profiles](../04-programs/kdos-appbox.md#box-profiles)).

## How the theme is generated

`kdos-theme` writes every theme file from one table of colours when the image is built. Each of these
is installed by a [port](../06-reference/glossary.md#port):

| Subcommand | Writes | Installed under |
|---|---|---|
| `kde-colors` | A Plasma colour scheme for each accent, and `KDOSBox.colors` for a box with no accent | `/usr/share/color-schemes` |
| `syntax-themes` | The editor themes | `/usr/share/org.kde.syntax-highlighting/themes` |
| `konsole` | The Konsole schemes and profiles | `/usr/share/konsole` |
| `qt5ct-colors` | The Qt 5 palettes | `/usr/share/qt5ct/colors` |
| `wallpaper` | The wallpapers | `/usr/share/wallpapers` |
| `greeter-globals`, `greeter-picture`, `lock-picture` | The login and lock screens' colours and pictures | `/usr/share/kdos/greeter/<accent>` |
| `contrast` | A table of every role against its floor. It exits 1 when one is below | |

The global themes, `org.kdos.<accent>.desktop`, and the square Plasma style `kdos` are made from
these by the `kdos-plasma-look` port. Plasma's own accent-colour setting is never written, because
Plasma would then recolour the selection and links with colours nothing has checked.

### Auditing what is installed

```sh
kdos theme --audit          # the accent in force
kdos theme --audit amber    # or another
```

The audit measures the contrast of the installed schemes again, checks that the accent's files are
all there, and compares the generated files in your home with what the palette makes. It changes
nothing. It exits 0 when everything matches, 1 when something differs and 2 when it could not run.
`kdos theme <accent>` repairs what it finds.

## See also

- [The design language](../03-architecture/design-language.md#colour): the palette and the rules
- [KDOS settings pages](../04-programs/kdos-settings.md#kdos-look): the KDOS Look page
- [The kdos command](../04-programs/kdos-command.md#kdos-theme): `kdos theme` and `kdos phosphor`
- [KWin](../04-programs/kwin.md#phosphor-mode): the effect behind Phosphor mode
- [Accessibility](accessibility.md): contrast, reduced motion and larger text

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 9.* Previous: [8. Applications](applications.md) · [Contents](../README.md) · Next: [10. Administration](administration.md)
