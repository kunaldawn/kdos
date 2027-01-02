# Fonts and theming

This page changes the [accent]{.idx}, which is one of eight colour palettes, Phosphor mode and the
fonts. What each accent is like, and all it reaches, is in
[Theming](../../kdos/02-user-guide/theming.md).

## Installation

| Port | Provides |
|---|---|
| [kdos-plasma-look](#port-kdos-plasma-look), [kdos-theme](#port-kdos-theme) | A colour scheme `KDOS<Title>` and a [global theme](../../kdos/06-reference/glossary.md#global-theme) `org.kdos.<accent>.desktop` for each accent, the `kdos` Plasma style and the Konsole profiles |
| [kdos-icons](#port-kdos-icons), [kdos-wallpapers](#port-kdos-wallpapers) | The icon themes `KDOS` and `KDOS-Light`, and a wallpaper for each accent |
| [kcm-kdos-look](#port-kcm-kdos-look), [kdos-tools](#port-kdos-tools) | System Settings → Colors & Themes → **KDOS Look**, `kdos theme` and `kdos phosphor` |
| [noto-fonts](#port-noto-fonts), [ttf-jetbrains-mono](#port-ttf-jetbrains-mono), [terminus-ttf](#port-terminus-ttf) | The interface font, the fixed-width font, and the fallback for braille and boxes |
| [noto-fonts-extra](#port-noto-fonts-extra) | Arabic, Hebrew, Armenian, Georgian, the Indic scripts, Sinhala, Thai, Lao, Khmer, Myanmar and Ethiopic |
| [font-droid-fallback](#port-font-droid-fallback) | Chinese, Japanese and Korean in one small font |
| [noto-cjk](#port-noto-cjk) | The full Chinese, Japanese and Korean font, installed on demand |
| [kde-gtk-config](#port-kde-gtk-config), [qt5ct](#port-qt5ct) | The look in GTK and Qt 5 programs |

## Configuration

### Where a setting comes from

Three layers decide what you see, and a later one wins:

1. KDOS's defaults, in [`/usr/share/kdos/xdg/kdeglobals`]{.idx term="/usr/share/kdos/xdg/kdeglobals"}.
2. The global theme, which writes into `~/.config/kdedefaults`.
3. Your own choices, in `~/.config/kdeglobals`.

A new account starts in the machine's accent, which the installer writes to `/etc/xdg/kdeglobals`. The
**Get New…** buttons, which would download add-ons, are turned off.

### The fixed-width font

`monospace` is a list of fonts, and the first one that has a character draws it. KDOS's order is
JetBrains Mono, then Noto Sans Mono for the letters it lacks, then Terminus for braille and boxes. It is
set in `/etc/fonts/conf.d/45-kdos-mono.conf`:

<!-- kfs:include fs/etc/fonts/conf.d/45-kdos-mono.conf lines=45-57 pin=32b406aa9868 -->

### Han text and the language groups

Chinese, Japanese and Korean share the [Han]{.idx} characters and draw many of them differently. Text
that names its language, as a web page can, gets that language's forms from `noto-cjk`. All other text
gets one default:

| Installed | Forms of unlabelled text |
|:--|:--|
| Nothing more than the image | One form for each character, in one weight, from Droid Sans Fallback. Rare characters show as boxes |
| `noto-cjk` alone | Korean |
| `lang-ja`, `lang-ko` or `lang-zh` | Japanese, Korean or Simplified Chinese. With several, `ja` wins over `ko`, and `ko` over `zh` |

Each group carries [noto-cjk-prefer-ja](#port-noto-cjk-prefer-ja), [-ko](#port-noto-cjk-prefer-ko) or
[-zh](#port-noto-cjk-prefer-zh), which installs `/etc/fonts/conf.d/64-noto-cjk-prefer-<lang>.conf`.

### The accent outside the session

The boot menu, splash, text consoles and login screen wear the accent in `/etc/kdos/accent`.
`kdos theme` changes it too, with no password, for root, `wheel` and whoever is in the active session at
the machine.

## Usage

### Changing the accent

Pick a swatch on the **KDOS Look** page, or type:

```bash
kdos theme amber
kdos theme list          # the eight, and which is in force
kdos theme next          # or prev
```

Plasma, the terminal programs, the wallpapers and the screens above follow, as they do when you pick a
KDOS theme on the Global Theme page. A wallpaper, Konsole profile or colour scheme of your own stays.

### Light and dark

`paper` is the one light accent. System Settings → **Global Theme** holds the light and dark pair,
`paper` and `bone`, and can switch between them at sunset, which is off by default.

### Phosphor mode

[Phosphor mode](../../kdos/06-reference/glossary.md#phosphor-mode) draws the screen like an old
monitor's tube:

```bash
kdos phosphor on                    # --preset retro, --terminus for the Terminus font
kdos phosphor status
kdos phosphor off                   # puts back every key it changed but the tuning
```

It needs a graphics card that KWin can draw with. Without one, `on` refuses and changes nothing.

### Changing the fonts

System Settings → **Text & Fonts** → **Fonts** sets the fonts, antialiasing and hinting, and **Adjust
All Fonts** scales them all. Put a font of your own in `~/.local/share/fonts/`, then run `fc-cache -f`.

Install better Chinese, Japanese or Korean fonts, with an input method:

```bash
sudo kdos update install lang-ja        # or lang-zh, lang-ko
```

### GTK, Qt 5 and boxed applications

A running GTK 3 program repaints at once; a GTK 4 or boxed GTK program does at its next start. See
[Theming native applications](../../kdos/02-user-guide/theming.md#theming-native-applications) and
[applications inside boxes](../../kdos/02-user-guide/theming.md#theming-applications-inside-boxes).

## Tips

- `fc-match monospace` names the font in force, and `fc-match -s monospace | head` the order behind it.

## Troubleshooting

**`boot menu, splash and login screen unchanged (…)`.** Your session has the new accent; the machine has
not. `kdos-powerd did not answer`: the daemon is not running (`service status powerd`), or you are in a
box. `not permitted`: you are outside `wheel` and not in the active session at the machine.

**A program draws in Breeze's colours.** It started outside the session's environment. See
[Session and environment](session-and-environment.md#troubleshooting). A Qt 5 program needs
`QT_QPA_PLATFORMTHEME=kde`, which every login shell sets.

**Kanji or hanzi take another language's shapes.** `fc-match sans-serif:charset=4e2d` names the font
they come from. Install your language's group, then restart the program.

**Box-drawing or braille characters look wrong in Konsole.** `fc-match -s monospace` must list Terminus
before any proportional font. Check that `45-kdos-mono.conf` is in `/etc/fonts/conf.d/`, and run
`fc-cache -f`.

**`kdos phosphor on` refuses.** KWin is on software rendering. See
[Graphics drivers](graphics-drivers.md).

## Known gaps

- [Chinese, Japanese and Korean text has one weight and one form on the base](../../kdos/06-reference/known-gaps.md#chinese-japanese-and-korean-text-has-one-weight-and-one-form-on-the-base)
- [Phosphor mode needs hardware OpenGL](../../kdos/06-reference/known-gaps.md#phosphor-mode-needs-hardware-opengl)

## See also

- [kdos theme](../../kdos/04-programs/kdos-command.md#kdos-theme): every option
- [Accessibility](accessibility.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 448.* Previous: [447. Input methods](input-methods.md) · [Contents](../README.md) · Next: [449. Accessibility](accessibility.md)
