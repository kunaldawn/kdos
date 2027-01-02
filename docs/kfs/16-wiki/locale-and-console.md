# Locale and console

This page sets the keyboard layout, the date and number formats, and what a text console looks like.

KDOS speaks [English only](../../kdos/02-user-guide/administration.md#language). A [locale]{.idx}
changes dates and a few other formats here, and never the language of a program.

## Installation

Everything is on the image:

| Part | Port |
|---|---|
| The `locale` command and the locale files | [musl-locales](#port-musl-locales) |
| `loadkeys`, `setfont`, `showconsolefont` and the [keymaps]{.idx term="keymap"} | [kbd](#port-kbd) |
| The [console font]{.idx}, `ter-kdos32n` | [terminus-font](#port-terminus-font) |
| [`kdos-getty`]{.idx}, which sets up each console, and `kdos keymap` | [kdos-tools](#port-kdos-tools) |
| The service that checks and writes the settings | [kdos-settingsd](#port-kdos-settingsd) |

To type Chinese, Japanese or Korean, see [Input methods](input-methods.md).

## Configuration

| File | Holds |
|---|---|
| [`/etc/locale.conf`]{.idx} | The system's locale, `LANG=en_US.UTF-8` as shipped. The login screen and every session start with it |
| [`/etc/keymap`]{.idx} | The console keymap's name. The installer writes it; without it the consoles are US |
| [`/etc/kdos/xkb.conf`]{.idx} | The login screen's layout. Empty, as shipped, it follows `/etc/keymap` |
| `/etc/xdg/kxkbrc` | The same layout, for accounts with none of their own |
| `~/.config/kxkbrc` | Your own layout, from System Settings. It wins in your sessions |
| [`/etc/vtrgb`]{.idx} | The console's sixteen colours. The [accent](../../kdos/04-programs/daemons.md#accent) rewrites it |

Change the system's files with the commands below, which check each value. The console font has no
setting.

## Usage

### Seeing the locale

```bash
locale          # what is set
locale -a       # the locales with files on this machine
```

### Using another locale for one account

For the desktop, use System Settings → **Region & Language**. It offers every region, and applies from
the next login.

For programs in a terminal, add a line to `~/.bash_profile`, then log out and in:

```bash
export LC_TIME=de_DE.UTF-8
```

`date` and `ls` know only the regions that `locale -a` lists. Any other name gives English dates.
They write numbers the same way in every region.

To change the system's locale, run `kdos locale LANG=en_GB.UTF-8`. This replaces the whole list, so
name every setting you want to keep. New accounts start with it.

### Changing the keyboard layout of the consoles and the desktop

1. Find the map's name. Every file under [`/usr/share/keymaps`]{.idx} is one:

   ```bash
   find /usr/share/keymaps -name '*.map.gz' | sed 's|.*/||; s|\.map\.gz$||' | sort | less
   ```

2. Try it. On a text console this lasts until the next map is loaded:

   ```bash
   sudo loadkeys de-latin1
   ```

3. Keep it:

   ```bash
   kdos keymap de-latin1
   ```

   This sets the consoles, the disk passphrase prompt, and the nearest layout for the login screen and
   the desktop.

4. Log out and in. A running session may keep its old layout until then.

On the live medium the change is lost at power-off without [persistence](live-persistence.md).

### Giving the desktop a layout of its own

**For your account**, open System Settings → **Keyboard** → **Layouts**, turn on **Configure layouts**,
add one and press **Apply**. It works at once.

**For the login screen and every account without its own**, set the layout by its XKB name. The first
empty string is the variant and the second the options:

```bash
dbus-send --system --print-reply --dest=org.freedesktop.locale1 \
    /org/freedesktop/locale1 org.freedesktop.locale1.SetX11Keyboard \
    string:de string:pc105 string: string: boolean:false boolean:true
```

Make the first `boolean` `true` to change the consoles to the nearest keymap as well.

### Reading the console font

On a text console, this prints the size of the font. `ter-kdos32n` is `16x32x512`:

```bash
showconsolefont -i
```

`sudo showconsolefont -i -C /dev/tty2` asks about another console. `tty1` answers with an error while
the desktop holds it.

`setfont ter-124n` loads another font from `/usr/share/consolefonts`, until the next login prompt.

## Tips

- `Ctrl+Alt+F2` reaches `tty2`, the text console, and `Ctrl+Alt+F1` goes back.
- The console font has no emoji and no icons, so a program that prints them shows blanks there.

## Troubleshooting

**A console has the small kernel font.** Read its log, and check that the font is there:

```bash
cat /run/kdos-getty.tty2.log
ls /usr/share/consolefonts/ter-kdos32n.psf.gz
```

Without `setfont`, from kbd, the console gets no font, no colours and no keymap.

**The console keyboard has the wrong layout.** Load the map by hand to see the error:

```bash
sudo loadkeys "$(cat /etc/keymap)"
```

**The consoles are right and the desktop is US.** The keymap has no near desktop layout, or your own
Keyboard page sets another one. Set the layout there.

**The console colours are wrong.** `/etc/vtrgb` must hold three lines of sixteen numbers. Set the
accent again to rewrite it.

## Known gaps

- [Every program speaks English](../../kdos/06-reference/known-gaps.md#every-program-speaks-english)
- [A command-line program's dates follow seventeen regions, and its numbers none](../../kdos/06-reference/known-gaps.md#a-command-line-programs-dates-follow-seventeen-regions-and-its-numbers-none)
- [A running session does not reliably follow a keymap change](../../kdos/06-reference/known-gaps.md#a-running-session-does-not-reliably-follow-a-keymap-change)
- [Emoji draw everywhere except the text console on `tty1`](../../kdos/06-reference/known-gaps.md#emoji-draw-everywhere-except-the-text-console-on-tty1)
- [Nerd Font icons are blank on `tty1`, and the shipped configurations turn them off everywhere](../../kdos/06-reference/known-gaps.md#nerd-font-icons-are-blank-on-tty1-and-the-shipped-configurations-turn-them-off-everywhere)

## See also

- [The console](../../kdos/03-architecture/boot-and-init.md#the-console): how a text console starts
- [The keyboard layout](session-and-environment.md#the-keyboard-layout): which file wins in a session
- [`/etc/locale.conf`, `/etc/keymap` and `/etc/kdos/xkb.conf`](../../kdos/06-reference/configuration.md#etclocaleconf-etckeymap-and-etckdosxkbconf): the files' reference
- [Time and NTP](time-and-ntp.md): the time zone

<!-- book-nav -->
---

*Part XVI. System administration, chapter 399.* Previous: [398. Time and NTP](time-and-ntp.md) · [Contents](../README.md) · Next: [400. Users and groups](users-and-groups.md)
