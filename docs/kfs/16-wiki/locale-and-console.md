# Locale and console

This page is for anyone who needs a different keyboard layout, a regional date format, or a
working text console. A text console is a full-screen, text-only terminal that the kernel
provides without the desktop. Linux calls the consoles `tty1`, `tty2` and so on.

The page covers three things:

- the language settings every login gets;
- the keyboard layout of the text consoles and of the desktop;
- the [font]{.idx} and colours of the consoles.

A [locale]{.idx} is the set of rules for character handling, dates, numbers and currency that a
program follows. KDOS speaks English only, so on KDOS a locale decides character handling and a
few formats. It does not decide the language of the programs.

The page shows where each setting lives, how to change the keyboard layout, and what to check
when a console comes up with the wrong font or layout. How the consoles are started, and why the
font is loaded where it is, is in the KDOS book's
[The console](../../kdos/03-architecture/boot-and-init.md#the-console) section.

## Installation

These are the pieces involved, and the [port](../17-appendices/glossary.md#port) that provides
each one. A keymap is a file that tells the console which character each key produces.

| What | Port |
|---|---|
| The C library and its built-in `C.UTF-8` locale | [musl](#port-musl) |
| The `locale` command and musl's locale files | [musl-locales](#port-musl-locales) |
| `loadkeys`, `setfont`, `showconsolefont`, `setvtrgb` and the console [keymaps]{.idx term="keymap"} | [kbd](#port-kbd) |
| The [console font]{.idx}, `ter-kdos32n` | [terminus-font](#port-terminus-font) |
| [`kdos-getty`]{.idx}, which loads the font, the colours and the keymap on each console | [kdos-tools](#port-kdos-tools) |
| `kdos-power accent`, which recolours the console | [kdos-powerd](#port-kdos-powerd) |
| `org.freedesktop.locale1`: the system locale and the keyboard layout of the login screen and new sessions | [kdos-settingsd](#port-kdos-settingsd) |

All of them are on the image, so there is nothing to install. There is nothing to enable either.
`kdos-getty` is started by [`/etc/inittab`]{.idx}, the table that tells init what to start,
and not by a service script. It runs on `tty2`, and on `tty1` when the display manager (the
program that shows the graphical login screen) cannot run.

Typing Chinese, Japanese and Korean is the input method's job; see
[Input methods](../../kdos/02-user-guide/administration.md#input-methods).

## Configuration

This section goes through the files that hold these settings, one at a time. Several of them are
changed through locale1, which is short for `org.freedesktop.locale1`. It is a service on D-Bus,
the message system that programs use to call each other, and kdos-settingsd provides it.

**[`/etc/locale.conf`]{.idx}**, from `fs/etc/locale.conf`, is the system locale. `kdos-dm` hands it
to SDDM, the display manager, which gives it to the login screen and to every session it starts.
kdos-settingsd rewrites the file when the locale is set through locale1. That happens from System
Settings → **Region & Language** or from plasma-setup:

<!-- kfs:include fs/etc/locale.conf -->

**`/etc/profile`**, from `fs/etc/profile`, is read by every login shell. It sets the locale of a
login shell that has none, and keeps the one a session already has:

<!-- kfs:include fs/etc/profile lines=33-36 pin=b3b8a2c8b9d0 -->

**[`/etc/profile.d/00locale.sh`]{.idx}** is installed by musl-locales. Its build names the option that
installs the file, `LOCALE_PROFILE`, in `ports/core/toolchain/musl-locales/build.sh`:

<!-- kfs:include ports/core/toolchain/musl-locales/build.sh lines=12-17 pin=747de6c05196 -->

The file sets `MUSL_LOCPATH` to `/usr/share/i18n/locales/musl`. That is the directory musl, the C
library, reads locale files from, and the directory `locale -a` lists.

**[`/etc/keymap`]{.idx}** holds the console keymap's name on one line. The installer writes it from its
Keyboard page. The image does not ship the file, so the live medium uses the kernel's built-in US
map. `kdos-getty` loads the named map on every console, in `src/system/kdos-tools/getty.c`:

<!-- kfs:include src/system/kdos-tools/getty.c lines=319-330 pin=03c45ba10f06 -->

**[`/etc/kdos/xkb.conf`]{.idx}** is the graphical layout of the login screen and of every new
session, which kdos-settingsd serves as locale1's `X11Layout` and the rest. A few things to know
about it:

- Its `XKBLAYOUT` is empty as shipped. An empty value follows the console: the layout is then
  the one nearest the map in `/etc/keymap`.
- The file and how to change it are on
  [Session and environment](session-and-environment.md#the-keyboard-layout).
- A person's own layout, on System Settings → **Keyboard**, is saved in `~/.config/kxkbrc` and
  wins in that person's sessions.
- When you turn on that page's layout list, the list starts from the layout the session runs, so
  a layout you add joins it.

**The console font** is compiled into `kdos-getty` and has no setting:

<!-- kfs:include src/system/kdos-tools/getty.c lines=72-73 pin=e884f1c51cdf -->

**[`/etc/vtrgb`]{.idx}**, shipped from `fs/etc/vtrgb`, holds the sixteen console colours as three lines of
red, green and blue values. `kdos-getty` loads it with `setvtrgb`. Setting the accent rewrites
it; see [accent](../../kdos/04-programs/daemons.md#accent).

<!-- kfs:include fs/etc/vtrgb -->

**`/etc/inittab`**, from `fs/etc/inittab`, puts `kdos-getty` in front of the login on `tty2`:

<!-- kfs:include fs/etc/inittab lines=39-52 pin=f39604cc4abd -->

## Usage

### Seeing the locale

A locale is split into categories, such as one for dates and one for messages. Two commands show
what is set and what is available.

1. Show the locale every category is in:

   ```bash
   locale
   ```

2. List the locales with files on this machine:

   ```bash
   locale -a
   ```

### Using another locale for one account

Use this when one person wants, for example, German day and month names. Every program's menus
and messages stay in English whatever is set ([Known gaps](#known-gaps)). musl-locales' files
translate the C library's own messages and its date and time strings.

1. Add the setting to the account's `~/.bash_profile`. For the desktop alone, set it on System
   Settings → **Region & Language** instead, which writes `~/.config/plasma-localerc`. This line
   asks for German dates and times:

   ```bash
   export LC_TIME=de_DE.UTF-8
   ```

   What the name may be depends on the program:

   - A program that formats through the C library, such as `date`, needs a name that
     `locale -a` lists: `C`, `C.UTF-8` and seventeen musl-locales files, `cs_CZ.UTF-8` to
     `sv_SE.UTF-8`. With this one `date` prints `Mi Okt 21 19:14:39 UTC 2026`. With any other
     name it prints English names. musl writes numbers and currency the C way for every name.
   - Region & Language offers every region Qt's locale data knows, and KDE programs format by
     any of them.

2. Log out and in again. The session wrapper runs a login shell, so the desktop inherits the
   setting.

### Changing the keyboard layout of the consoles and the desktop

These steps find a console keymap, try it, and then keep it for the whole machine.

1. Find the map's name. Each file under [`/usr/share/keymaps`]{.idx} is a map, named without its
   `.map.gz` suffix. This command lists every name in a pager:

   ```bash
   find /usr/share/keymaps -name '*.map.gz' | sed 's|.*/||; s|\.map\.gz$||' | sort | less
   ```

2. Try it on the console you are on. `loadkeys` loads a map. It applies to every console at once
   and lasts until the next map is loaded:

   ```bash
   sudo loadkeys de-latin1
   ```

3. Keep it, for the consoles and the desktop together, through locale1. `dbus-send` sends one
   call to a D-Bus service:

   ```bash
   dbus-send --system --print-reply --dest=org.freedesktop.locale1 \
       /org/freedesktop/locale1 org.freedesktop.locale1.SetVConsoleKeyboard \
       string:de-latin1 string: boolean:true boolean:true
   ```

   kdos-settingsd checks the name, writes `/etc/keymap` and loads it. With the first `true`, the
   call's `convert` argument, it sets the nearest graphical layout as well, in two files:

   - `/etc/kdos/xkb.conf`, which the login screen takes at once;
   - `/etc/xdg/kxkbrc`, which the session and lock screen of an account with no
     `~/.config/kxkbrc` take at the next login.

   Every console loads the map from the next time its login prompt starts. Writing
   `/etc/keymap` by hand does the same for the consoles alone.

4. Log out of the desktop and in again, or set the layout on System Settings → **Keyboard**, which
   applies at once.

On the live medium, `/etc/keymap` lasts until power-off unless the medium has a persistence store
([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

### Giving the desktop a layout of its own

The desktop can use a different layout from the consoles, for your account or for the whole
machine.

**For your account.** Open System Settings → **Keyboard** → **Layouts**. Turn on **Configure
layouts**, add the layout and variant, and choose **Apply**. It applies at once, to your sessions
only.

**For the machine.** The machine's own layout is the login screen's. It is set through locale1's
`SetX11Keyboard`, as `/etc/kdos/xkb.conf`'s comment shows. kdos-settingsd writes it to `xkb.conf`
and to `/etc/xdg/kxkbrc`, which every session and lock screen of an account with no
`~/.config/kxkbrc` reads.

The consoles keep `/etc/keymap` unless the call's `convert` argument is `true`. With `true`,
kdos-settingsd also writes and loads the console keymap nearest the layout, when there is one.

### Reading the console font

Use this to check the size of the font a console has loaded.

```bash
showconsolefont -i
```

prints the size of the font loaded on the console you are on, as width, height and glyph count.
For `ter-kdos32n` the answer is `16x32x512`. `kdos-getty` loads that font and checks the answer
for the `16x32` at the start.

From another console or as root, name the console with `-C`: `showconsolefont -i -C /dev/tty2`.
On `tty1` while the greeter (the login screen) or the desktop holds it the answer is
`showconsolefont: ERROR kdfontop.c:38 is_kd_text_mode: Console is not in text mode`, because KWin
has switched that console to graphics.

`setfont` loads another font for the current console. The fonts in `/usr/share/consolefonts` are
the Terminus faces from terminus-font; the kbd port removes kbd's own. The console keeps the font
until its login prompt starts again, when `kdos-getty` loads `ter-kdos32n` once more:

```bash
setfont ter-124n
```

## Tips

- `C.UTF-8` is built into musl and needs no file under `MUSL_LOCPATH`.
- `Ctrl+Alt+F2` from the desktop reaches `tty2`, the recovery console. `Ctrl+Alt+F1` there
  comes back. See [The console](../../kdos/03-architecture/boot-and-init.md#the-console).
- The console font has no emoji and no Nerd Font icons. A program that prints them on `tty2`
  shows blank cells there; the same program in Konsole shows them.

## Troubleshooting

**A console comes up with the small kernel font.** Read the log `kdos-getty` writes for that
console, then the size actually loaded:

```bash
cat /run/kdos-getty.tty2.log
showconsolefont -i
```

The log is appended to each time the console's getty starts. A getty is the program that opens a
console and shows its login prompt. The log holds two kinds of line:

- `kdos-getty`'s own lines, such as `kdos-getty: tty2 winsize -> <columns>x<rows>` when it
  corrected the window size;
- whatever the getty it then runs writes to its error output.

`setfont` and `loadkeys` run with their output thrown away, so a font that did not load shows
only as the size `showconsolefont -i` reports. Two missing files each have their own result:

- Without `setfont`, from the kbd package, `kdos-getty` loads no font, no colours and no keymap
  at all.
- A missing `/usr/share/consolefonts/ter-kdos32n.psf.gz`, from terminus-font, leaves the kernel's
  font.

**The console keyboard has the wrong layout.** Check the file and load it by hand to see the error
`kdos-getty` did not show:

```bash
cat /etc/keymap
sudo loadkeys "$(cat /etc/keymap)"
```

A name that `loadkeys` cannot find is not under `/usr/share/keymaps`, and `loadkeys` says so:
`loadkeys: Unable to open file: <name>: No such file or directory`.

**The consoles have the right layout and the desktop is US.** The desktop follows
`/etc/kdos/xkb.conf`. When that file's layout is empty, the desktop follows the nearest layout to
`/etc/keymap`. XKB is the keyboard layout system the desktop uses, and a map with no near XKB
layout leaves US. Ask locale1 what it serves, and set the layout through it:

```bash
dbus-send --system --print-reply --dest=org.freedesktop.locale1 /org/freedesktop/locale1 \
    org.freedesktop.DBus.Properties.Get string:org.freedesktop.locale1 string:X11Layout
```

A layout set on the Keyboard page in `~/.config/kxkbrc` outranks it.

**The console colours are wrong or half black.** `/etc/vtrgb` must be readable and hold three lines
of sixteen numbers each. Setting the accent again rewrites it; see
[accent](../../kdos/04-programs/daemons.md#accent).

**`LANG` or `LC_MESSAGES` set to another language changes nothing.** That is expected, because
every program on KDOS speaks English; see [Known gaps](#known-gaps).

## Known gaps

- [Every program speaks English](../../kdos/06-reference/known-gaps.md#every-program-speaks-english)
- [A command-line program's dates follow seventeen regions, and its numbers none](../../kdos/06-reference/known-gaps.md#a-command-line-programs-dates-follow-seventeen-regions-and-its-numbers-none)
- [Emoji draw everywhere except the text console on `tty1`](../../kdos/06-reference/known-gaps.md#emoji-draw-everywhere-except-the-text-console-on-tty1)
- [Nerd Font icons are blank on `tty1`, and the shipped configurations turn them off everywhere](../../kdos/06-reference/known-gaps.md#nerd-font-icons-are-blank-on-tty1-and-the-shipped-configurations-turn-them-off-everywhere)

## See also

- [The console](../../kdos/03-architecture/boot-and-init.md#the-console): what `kdos-getty` does, in order, and why
- [Language](../../kdos/02-user-guide/administration.md#language): the English-only rule
- [Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy): why no translations ship
- [2. Keyboard](../../kdos/02-user-guide/installation.md#2-keyboard): the installer's Keyboard page and the console-to-XKB names
- [`/etc/keymap`](../../kdos/06-reference/configuration.md#etclocaleconf-etckeymap-and-etckdosxkbconf): the file's reference entry
- [Input methods](../../kdos/02-user-guide/administration.md#input-methods): typing Chinese, Japanese and Korean
- [Time and NTP](time-and-ntp.md): the time zone, the other setting the profile carries
- [Login and autologin](login-and-autologin.md): what runs on `tty1` and `tty2`
- [Session and environment](session-and-environment.md#the-keyboard-layout): `/etc/kdos/xkb.conf`
- [Live persistence](live-persistence.md): keeping the keymap on the live medium

<!-- book-nav -->
---

*Part XVI. System administration, chapter 394.* Previous: [393. Time and NTP](time-and-ntp.md) · [Contents](../README.md) · Next: [395. Users and groups](users-and-groups.md)
