# Accessibility

This chapter is for anyone who uses a screen reader, braille, speech or magnification, and for
anyone setting up a machine for them. `Meta` is the key with the Windows or Command logo.

The Orca screen reader, BRLTTY for braille, and the eSpeak NG voice are on the installation medium
and on every installed system.

## What is available

| Need | What there is |
|---|---|
| A screen reader | Orca, on `Meta+Alt+S`, on the login screen as well. See [The screen reader](#the-screen-reader) |
| Braille on the desktop | Orca, through BRLTTY. See [Turning BRLTTY on](#turning-brltty-on) |
| Braille or speech at a text console | [BRLTTY](#braille-and-speech-at-a-text-console) |
| Magnification | `Meta+=`. See [The magnifier](#the-magnifier) |
| Larger text | [Larger text](#larger-text) |
| Typing with limited movement | [Sticky, slow and bounce keys](#keyboard-aids) |
| Clicking or pointing without a mouse | [Dwell click and mouse keys](#dwell-click-and-mouse-keys) |
| Typing without a keyboard | [The on-screen keyboard](#the-on-screen-keyboard), and [Dasher](#writing-with-dasher) |
| Speaking typed text | [KMouth](#writing-with-dasher) |
| Contrast, colour-blindness correction, inverted colours | [Colour and contrast](#colour-and-contrast) |
| Less motion | [Reducing motion](#reducing-motion) |
| Reminders to rest | [Workrave](#reminders-to-rest) |

System Settings → Accessibility holds every switch. The Welcome tour, which opens on the first login,
has the most needed ones on its second page.

## The screen reader

`Meta+Alt+S` starts and stops Orca, on the desktop and on the login screen. KDOS remembers the
choice, so Orca starts at every login until you turn it off. The setting is `[ScreenReader] Enabled`
in `~/.config/kaccessrc`.

Voices, key echo and how much is spoken are in Orca's own preferences.

### Starting the live medium with speech

At the boot menu press **Down** once, then **Enter**, before the ten-second countdown ends. That
starts **KDOS Live (screen reader)**, and Orca speaks from the start of the desktop.

### Installing with speech

If Orca is on when you install, the installed machine starts it on the login screen and in your
session by itself.

**The passphrase prompt of an encrypted disk is silent.** It comes before any of this. Type the
passphrase and press Enter once the machine has had time to start (see
[Known gaps](../06-reference/known-gaps.md#the-disk-passphrase-prompt-is-silent)).

To turn on Orca at the login screen of a machine installed without it:

```sh
sudo kwriteconfig6 --file /var/lib/sddm/.config/kaccessrc --group ScreenReader --key Enabled true
sudo chown sddm:sddm /var/lib/sddm/.config/kaccessrc
sudo chmod 0644 /var/lib/sddm/.config/kaccessrc
```

`false` turns it off. Do not skip the second and third commands: the login screen cannot read a file
that belongs to root. The change applies the next time the login screen appears.

### What Orca can read

Orca reads Plasma, System Settings, KDOS's own pages, the graphical installer, and Qt, KDE and GTK
applications. Two parts of the desktop are not readable:

- **The Overview** (`Meta+W`) is silent.
- **The lock screen** is read in part. Orca reads the password field and some of its buttons. The
  Sleep and Switch User buttons cannot be reached from the keyboard.

[Known gaps](../06-reference/known-gaps.md#the-overview-is-silent-under-the-screen-reader-and-the-lock-screen-only-partly-read)
has the details.

### Moving around System Settings

Tab moves through a page's controls, and Tab from its Help button returns to the list of pages. The
arrow keys move in the list. Shift+Tab from a page's first control goes to the menu button, then to
Search, then to the page's Help button.

## Braille and speech at a text console

BRLTTY reads the text consoles: the login prompt on `tty2`, which `Ctrl+Alt+F2` reaches, and the
installer when it runs on a text console. On the desktop and the login screen the reader is Orca,
which uses BRLTTY only to reach the braille display.

### Turning BRLTTY on

BRLTTY is off until you write `/etc/brltty.conf`. This example finds a display on USB and speaks with
eSpeak NG:

```ini
braille-driver auto
braille-device usb:
speech-driver  en
```

Then start it. It also starts at every boot while the file exists:

```sh
sudo service start brltty
```

`auto` searches for a display. To name one, use its two-letter code: `bm` is Baum, `ht` HandyTech,
`fs` Freedom Scientific, `hw` HumanWare; BRLTTY's manual has the rest. The speech drivers are `en`,
eSpeak NG, and `sd`, Speech Dispatcher.

To read a `tmux` session instead of the console, add `screen-driver tx`; for a terminal run under
`brltty-pty`, use `em`.

On the live medium the file is lost at power-off, unless you have a
[persistence store](getting-started.md#keep-what-you-change).

### Speech and the sound card

Use Orca for speech on the desktop and BRLTTY for braille. The two voices cannot use the sound card
at the same moment: BRLTTY's console voice is silent while the desktop holds the card, and the
desktop has no sound while BRLTTY speaks. Braille is not affected.

To speak a line from a terminal, use `spd-say "text"` or `espeak-ng "text"`.

Piper is a more natural voice, and it is not on the image:

```sh
sudo kdos update install piper
kdos speech voice get          # download a voice into ~/.local/share/piper/voices
kdos speech say "text"
```

Once Piper and a voice are installed, the clipboard's menu has a **Read Aloud** action. Orca and
BRLTTY do not use Piper. [`kdos speech`](../04-programs/kdos-command.md#kdos-speech) also turns
speech into text.

### Contracted braille

For Unified English Braille grade 2, add this line to `/etc/brltty.conf`:

```ini
contraction-table louis:en-ueb-g2.ctb
```

The tables of other languages are in `/usr/share/liblouis/tables`. Keep the `louis:` prefix: without
it, the name means one of BRLTTY's own, smaller set.

### Programs that talk to BRLTTY

A program reaches the braille display only if its account is in the `brlapi` group. The first account
of a machine is in it. Add any other, then have it log in again:

```sh
sudo usermod -a -G brlapi <user>
```

## The magnifier

| Key | Action |
|---|---|
| `Meta+=` | Zoom in |
| `Meta+-` | Zoom out |
| `Meta+0` | Back to actual size |

The zoom follows the pointer and, in Wayland programs, the text cursor. It does not follow the
keyboard focus. System Settings → Accessibility also offers a magnifying inset in place of the
full-screen zoom.

## Larger text

| To enlarge | Go to |
|---|---|
| All text | System Settings → Text & Fonts |
| Text and controls together | System Settings → Display & Monitor: the screen's scale |
| One terminal tab | `Ctrl++`, `Ctrl+-` and `Ctrl+0` |
| The pointer | System Settings → Mouse & Touchpad → Cursors |

The panel and the Start menu take a new font size at the next login. The text consoles have one
size, 16×32 pixels.

Shake the pointer to make it large for a moment, so you can find it.

## Keyboard aids

Turn these on in System Settings → Accessibility:

| Aid | What it does |
|---|---|
| Sticky keys | Press `Shift`, `Ctrl`, `Alt` or `Meta` on its own and it applies to the next key. Pressed twice, it stays on |
| Slow keys | A key counts only after it has been held for a moment |
| Bounce keys | A second press of the same key soon after the first is ignored |

They act on the desktop's shortcuts as well.

## Dwell click and mouse keys

Both are in System Settings → Accessibility, and off until you turn them on.

- **Dwell click** clicks wherever the pointer comes to rest. The time is set there.
- **Mouse keys** move the pointer with the number pad. `5` clicks, and the keys above the pad choose
  the button.

## Writing with Dasher

Two programs for people who cannot type or cannot speak are installed on demand:

```sh
sudo kdos update install dasher
sudo kdos update install kmouth
```

**Dasher** writes text by steering. Letters stream towards the pointer, and steering into one writes
it, so a mouse, a head pointer, an eye tracker or a single switch is enough. Its direct mode types
only into X11 programs. For anything else, write in Dasher's own box and paste.

**KMouth** speaks what you type into it, or a sentence from its phrase books.

## The on-screen keyboard

1. Open System Settings → Keyboard → Virtual Keyboard and choose **Plasma Keyboard**.
2. It now appears when you touch a text field. For a mouse, set **Show Virtual Keyboard** on the same
   page to **With Touch, Tablet, and Mouse**.

It does not appear by itself over an X11 program.

Choosing it replaces fcitx5, which types Chinese, Japanese and Korean (see
[Input methods](administration.md#input-methods)).

### On the lock screen and the login screen

The login screen always has the keyboard, on a **Virtual Keyboard** button at the bottom left.

The lock screen has that button only if you chose Plasma Keyboard for your session. There **its Enter
key does not unlock the screen**, and the arrow beside the password does not always; a physical Enter
key does (see
[Known gaps](../06-reference/known-gaps.md#plasma-keyboards-enter-does-not-unlock-the-lock-screen)).

## Colour and contrast

Every KDOS [accent](theming.md#the-eight-accents) is checked for contrast when the image is built:
4.5:1 for text, the AA level of the web accessibility guidelines, and 3:1 for the frame around the
focused control. `paper` is the light one:

```sh
kdos theme paper
```

In System Settings' KDOS Look page, the arrow keys move between the accents, and Space or Enter
applies one. To check two colours of your own, install Kontrast with
`sudo kdos update install kontrast`.

KWin corrects for protanopia, deuteranopia and tritanopia, and inverts colours. Turn these on in
System Settings → Accessibility. After that, `Meta+Ctrl+I` inverts the screen and `Meta+Ctrl+U` one
window.

`Meta+Ctrl+Shift+N` turns on Night Light, which warms the whole screen.

## Reducing motion

One switch stops every animation, Phosphor mode's included:

```sh
kdos toggle reduced-motion
```

Run it again to bring them back. The switch is also on the Welcome tour's Accessibility page, and on
System Settings → General Behavior as the fastest end of the animation speed.

## Reminders to rest

Workrave reminds you to take short pauses and longer breaks, and can set a daily limit:

```sh
sudo kdos update install workrave
```

It does not start by itself. To have it at every login, add it in System Settings under **Autostart**.

## Boxed applications

Orca reads an application in a [box](../06-reference/glossary.md#box) like any other window. The box
reaches the screen reader only if Orca was on, or another assistive program was running, **when the
box started**. If you turned Orca on later, stop the box and start the application again:

```sh
kdos-box stop <box>
```

To let every box reach it always, create this file:

```sh
touch ~/.config/kdos/a11y
```

To decide one launch, put `KDOS_A11Y=1` in front of the command, or `KDOS_A11Y=0` to keep it off:

```sh
KDOS_A11Y=1 kdos-appbox -b app.meld run meld
```

## See also

- [Configuration](../06-reference/configuration.md#configkdosa11y): the `~/.config/kdos/a11y` file
- [KWin](../04-programs/kwin.md#accessibility): zoom and the keyboard and pointer aids
- [Administration](administration.md#services): starting and stopping the `brltty` service
- [The desktop](desktop.md): the shortcuts

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 11.* Previous: [10. Administration](administration.md) · [Contents](../README.md) · Next: [12. Architecture overview](../03-architecture/overview.md)
