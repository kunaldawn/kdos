# Accessibility

This chapter is for anyone who relies on a screen reader, braille, speech or magnification, and
for anyone setting up a KDOS machine for such a person. It says what accessibility support KDOS
has, how to turn on each part, and where that support stops.

You do not need to have read an earlier chapter. Two of them explain things this one refers to:
[Getting started](getting-started.md) covers the login and the text consoles, and
[The desktop](desktop.md) covers the desktop's keyboard routes.

Three words come up throughout. A *screen reader* is a program that speaks what is on the screen,
or sends it to a braille display. A *braille display* is a device that shows a line of text as
raised dots you read by touch. `Meta` is the key with the Windows or Command logo.

The KDOS desktop is [Plasma](../06-reference/glossary.md#plasma), so it has Plasma's accessibility
support:

- The whole desktop is published to screen readers.
- [KWin](../06-reference/glossary.md#kwin), the part of Plasma that places and draws every window,
  magnifies the screen and filters the keyboard and pointer.
- System Settings → Accessibility holds every switch.

KDOS adds a few things of its own:

- The screen reader works from the first login and on the login screen.
- The Welcome tour asks about accessibility first.
- The eight accents, which are KDOS's colour schemes, are held to contrast floors: a minimum
  contrast between text and its background.
- The text consoles have BRLTTY for braille and speech.

The installation medium, and every system installed from it, carries the Orca screen reader,
BRLTTY and the liblouis braille tables, with Speech Dispatcher and eSpeak NG as their voice.

Dasher, KMouth, Kontrast and the Piper speech synthesiser are
[ports](../06-reference/glossary.md#port) installed on demand. `kdos update install` takes one
name a command, so this loop installs all four. `sudo` runs each as the administrator:

```sh
for p in dasher kmouth kontrast piper; do sudo kdos update install "$p"; done
```

## What is available

Find what you need in the first column. The last column links to the section that explains it.

| Need | What KDOS offers | Where |
|---|---|---|
| A screen reader | Orca reads the panel, menus, System Settings, KDOS's own pages and the applications, on `Meta+Alt+S`, on the login screen as in a session | [The screen reader](#the-screen-reader) |
| Braille on the desktop | Orca drives a braille display through BRLTTY | [The screen reader](#the-screen-reader) |
| Braille or speech at a text console | BRLTTY, on `tty2`, the installer's text front end and any other console | [Braille and speech at a text console](#braille-and-speech-at-a-text-console) |
| Magnification | KWin's zoom, on `Meta+=`, and its magnifier | [The magnifier](#the-magnifier) |
| Larger text | The font size, the screen's scale, and a larger pointer | [Larger text](#larger-text) |
| Typing with limited movement | Sticky, slow and bounce keys | [Keyboard aids](#keyboard-aids) |
| Clicking with limited movement | Dwell click: resting the pointer clicks | [Dwell click](#dwell-click) |
| Pointing without a mouse | Mouse keys: the number pad moves the pointer and clicks | [Pointing from the keyboard](#pointing-from-the-keyboard) |
| Writing with a pointer or a switch | Dasher, which types letters chosen by steering, once installed | [Writing with Dasher](#writing-with-dasher) |
| Speaking typed text | KMouth, over Speech Dispatcher, once installed | [Writing with Dasher](#writing-with-dasher) |
| Typing without a keyboard | Plasma's on-screen keyboard | [The on-screen keyboard](#the-on-screen-keyboard) |
| Contrast and colour | Eight accents held to contrast floors, one of them light; colour-blindness correction and inverted colours | [Colour and contrast](#colour-and-contrast) |
| Less motion | One switch that stops every animation | [Reducing motion](#reducing-motion) |
| A boxed application read aloud | The box reaches the accessibility bus while a reader is in use | [Boxed applications](#boxed-applications) |

### The Welcome tour's Accessibility page

The Welcome tour opens on the first login. Its Accessibility page comes straight after the welcome
page (and after the live page on the live medium), before the tour asks anything else. It holds
what a person needs first:

- switches for the screen reader, reduced motion, sticky, slow and bounce keys, mouse keys and
  dwell click;
- a **Make Text Larger…** button;
- buttons for the most legible dark accent and the light one;
- the zoom chords, which are the key combinations that magnify the screen;
- an **Accessibility Settings…** button for everything else.

Every switch takes effect at once, and you can change each one later in System Settings →
Accessibility.

The page reads the switches again each time it is shown, and every second and a half while it
stays open. A change you make elsewhere while the tour is open, with `Meta+Alt+S` for example,
appears there within that time.

The first Tab on every page of the tour frames the page's description in the focus colour, and the
screen reader reads it.

## The screen reader

The screen reader on the KDOS desktop is Orca. It reads the screen aloud, and it can also send what
it reads to a braille display.

### Starting and stopping Orca

`Meta+Alt+S` starts and stops Orca, from the first login. So do the Screen Reader page of System
Settings → Accessibility and the Welcome tour's Accessibility page.

The same chord starts Orca on the login screen, and on a machine installed with Orca on the login
screen starts it by itself (see [Installing with speech](#installing-with-speech)). There Orca
speaks straight to the sound card,
because no sound server runs before a login. A few seconds after you log in, the card belongs to
the session again.

Whether Orca is on is your own setting. The chord, the System Settings page and the Welcome switch
each write it to `[ScreenReader] Enabled` in your `~/.config/kaccessrc`, and Orca starts at every
login while that setting says so.

Orca speaks through Speech Dispatcher and eSpeak NG. When BRLTTY is running, Orca also drives a
braille display through BRLTTY's client interface, BrlAPI (see
[Programs that talk to BRLTTY](#programs-that-talk-to-brltty)). Orca's own settings are in its
preferences dialog, voices, key echo and verbosity among them.

### Starting the live medium with speech

The live medium's boot menu has an entry that starts with Orca on: **KDOS Live (screen reader)**.
It is the second entry, so you can reach it without seeing the screen: press Down once and then
Enter before the ten-second countdown ends.

The entry writes the same setting for the live account before the session starts, so Orca speaks
from the first moment of the desktop. A persistence store is a part of the medium that keeps a
live session's changes. On a medium that has one, the setting is kept for later boots, and
`Meta+Alt+S` turns it off.

### Installing with speech

The installer carries Orca over. When Orca is on in the live session the install is made from, by
the screen-reader entry or `Meta+Alt+S`, the installed machine:

- starts Orca on its login screen as the screen appears, with nothing pressed;
- logs your account in with Orca on, as the same setting in your `~/.config/kaccessrc` says (on a
  machine prepared for someone else, the account made at its first start);
- speaks nothing at the passphrase prompt of an encrypted disk, which comes before any of it:
  type the passphrase and press Enter when the machine has started (see
  [Known gaps](../06-reference/known-gaps.md#the-disk-passphrase-prompt-is-silent)).

With Orca off in the live session, the installed machine starts silent, and `Meta+Alt+S` starts it
there as anywhere. `Meta+Alt+S` in your session turns your setting off.

The login screen's setting is the `sddm` account's file, which the login screen reads as that
account. A file written with `sudo` belongs to root and only root may read it, so hand it back to
the account after writing it. To have Orca start on the login screen by itself:

```sh
sudo kwriteconfig6 --file /var/lib/sddm/.config/kaccessrc --group ScreenReader --key Enabled true
sudo chown sddm:sddm /var/lib/sddm/.config/kaccessrc
sudo chmod 0644 /var/lib/sddm/.config/kaccessrc
```

`false` in place of `true` turns it off. The login screen reads the file each time it appears, so
the change applies from the next one, after a logout or a restart.

### What Orca can read

A screen reader works from a tree of *accessible objects* that an application's toolkit publishes.
A toolkit is the library an application uses to draw its buttons, lists and text fields. On Linux
the tree is published through the AT-SPI accessibility bus, a channel programs use to send each
other messages. Each object describes one control: what kind it is, what it is called and what it
is set to.

These all publish their objects, and Orca reads them:

- Plasma and System Settings;
- KDOS's own settings pages, plasmoids (the widgets on the panel and the desktop), Welcome pages
  and installer window;
- every Qt, KDE and GTK application.

`Alt+Tab` is announced by the window it switches to.

Two parts of the desktop publish little or nothing Orca can use (see
[Known gaps](../06-reference/known-gaps.md#the-overview-is-silent-under-the-screen-reader-and-the-lock-screen-only-partly-read)):

- **The overview** (`Meta+W`) is silent. Orca echoes the keys you press but reads none of its
  windows, desktops or search results.
- **The lock screen** is read only in part. Orca reads its password field and its Show Password,
  Virtual Keyboard and user buttons. One Tab stop says nothing. The Sleep and Switch User buttons
  cannot be reached from the keyboard.

### Moving around System Settings

This is the order the keyboard follows in System Settings, and what Orca says at each stop. Tab
moves forward through a page's controls, and Shift+Tab moves back:

- Tab from a page's Help button returns to the sidebar. On a category's page list it lands on the
  list.
- Orca announces a list by its name ("Colors & Themes", or "Settings categories" on the first
  column) and then its current item, which is framed in the focus colour. The arrow keys move the
  frame, and Tab from the list returns to the page. A mouse click on an item draws no frame.
- The first column's section headings are read by their full text ("Security & Privacy").
- Shift+Tab from a page's first control reaches the sidebar's menu button, which Orca reads as
  "Show menu". The next Shift+Tab reaches Search (Back on the second column), and the one after
  leaves the sidebar for the page's Help button.

`kcmshell6` opens one settings page in a window of its own. A page opened that way is read the
same way, without the sidebar. Tab and Shift+Tab move between its controls and its Help and Close
buttons, and Orca names the page once each time the focus moves into it ("KDOS Look panel").

## Braille and speech at a text console

A *text console* is a full-screen, text-only screen with a login prompt and no desktop. This
section is for reading one in braille or hearing it spoken, and for connecting a braille display
that Orca can then use on the desktop.

Four packages provide braille and speech underneath the desktop, and all four are on the image.
[The ports catalogue](../06-reference/ports-catalogue.md) lists them with the rest of the ports.

| Port | Version | What it is |
|---|---|---|
| `brltty` | 6.9.1 | The console screen reader: drives a braille display, speaks, or both |
| `liblouis` | 3.39.0 | Braille translation tables, including contracted (grade 2) braille |
| `espeak-ng` | 1.52.0 | A speech synthesiser |
| `speech-dispatcher` | 0.12.1 | The common speech interface screen readers talk to, with `espeak-ng` as its voice |

BRLTTY works at a text console, where the screen is a grid of characters it can read directly. In
the graphical session the reader is Orca, which uses BRLTTY only to reach a braille display.

### Which screens BRLTTY reads

BRLTTY can read some screens and not others, so it helps to know which before you set it up.

Linux provides several text consoles, called virtual terminals, and shows one of them at a time.
BRLTTY reads the Linux text console through `/dev/vcsa`, which always shows the virtual terminal
in the foreground. That covers:

- `tty2`, a plain login prompt on every KDOS system, which you reach from the desktop with
  `Ctrl+Alt+F2`;
- the installer's full-screen front end, `kinstall`, when it runs on a text console of its own (see
  [Running the installer](installation.md#running-the-installer));
- the password prompt `kdos-dm` puts on `tty1` when the login screen cannot start.

While the login screen or a desktop is in the foreground, `/dev/vcsa` holds nothing BRLTTY can
use. Orca is the reader there.

Speech from BRLTTY shares the sound card with the desktop; see
[Speech and the sound card](#speech-and-the-sound-card).

KDOS's BRLTTY has three *screen drivers*, the parts that decide which screen it reads:

| Driver | Reads |
|---|---|
| `lx` (the default) | The Linux text console |
| `em` | A terminal run under `brltty-pty` |
| `tx` | A `tmux` session |

To use a driver other than `lx`, name it with `screen-driver` in `/etc/brltty.conf`.

### Turning BRLTTY on

BRLTTY stays off until you write its configuration file, `/etc/brltty.conf`. Nothing on the image
installs that file, because an attached serial or USB device is no evidence of a braille display.

BRLTTY runs as a system service, a program the system starts at boot and keeps running in the
background. The service is `65_brltty`. It is a system service because `/dev/vcsa` belongs to root
and the `tty` group. It starts at boot only once `/etc/brltty.conf` exists and is not empty. Until
then it reports `[SKIP] brltty: no /etc/brltty.conf` and does nothing.

To turn BRLTTY on, first write the file. Name a braille driver, a speech driver, or both. This
example is for a display found automatically on USB, with speech from `espeak-ng`:

```ini
braille-driver auto
braille-device usb:
speech-driver  en
```

Driver codes are two letters:

- `bm` is Baum, `ht` HandyTech, `fs` Freedom Scientific, `hw` HumanWare and so on;
- `auto` probes for a display;
- `en` is eSpeak-NG and `sd` is Speech Dispatcher.

BRLTTY's own manual lists every driver code and every directive the file accepts.

Every braille driver BRLTTY registers is built, each as a loadable module under
`/usr/lib/brltty`. BRLTTY loads only the driver the file names, or the one `auto` finds.
eSpeak-NG is linked into `brltty` itself. The other speech drivers, `sd` among them, are modules
in the same directory.

Then start the service, or reboot. This command starts it, and `sudo` runs it as the
administrator:

```sh
sudo service start brltty
```

`service` is described under [Services](administration.md#services). On the live image the file is
lost at power-off unless the session has a persistence store (see
[Getting started](getting-started.md#keep-what-you-change)).

### Speech and the sound card

BRLTTY's voice and the desktop's sound cannot use the sound card at the same moment. On a machine
that runs the desktop, use Orca for speech and BRLTTY for braille.

The reason is how the console voice reaches the card. At boot no audio server is running, so the
BRLTTY service sets `KDOS_ALSA_DEFAULT=kdos_card` and its voice plays straight to the sound card
rather than through PipeWire, the desktop's sound server. The card accepts one user at a time.
BRLTTY's voice opens it for each utterance and closes it once the utterance has played. In
practice:

- A BRLTTY that is not speaking leaves the card free.
- While a desktop session's PipeWire holds the card, the console voice cannot speak.
- While the console voice is speaking, the desktop has no sound. Speech Dispatcher, Orca's voice,
  waits and speaks once the console voice has finished.
- Braille output does not use the sound card and is not affected.

#### Speaking from a terminal

In a terminal inside the desktop, speech plays through the default device of ALSA, Linux's
sound system. In a session that device is PipeWire. Two commands speak a line of text:

- `espeak-ng "text"` speaks it directly;
- `spd-say "text"` does the same through Speech Dispatcher.

Speech Dispatcher is built with ALSA output and `espeak-ng` as its only synthesiser. Its Python
module, `speechd`, is installed with it. So is `spd-conf`, which writes a per-user configuration
and runs Speech Dispatcher's own diagnostics.

The first program that speaks in a session, Orca or `spd-say`, starts the Speech Dispatcher
server. The server ends with its eSpeak NG modules when you log out, unless another login of yours
(a console or a second graphical login) is still open. The next login starts its own.

#### Piper and speech to text

`piper` is a neural speech synthesiser that speaks through PipeWire. It is not on the image;
install it with `sudo kdos update install piper`.

Piper ships no voice. A voice is a model file passed with `-m`, and `kdos speech voice get`
fetches one into `~/.local/share/piper/voices` (see
[`kdos speech`](../04-programs/kdos-command.md#kdos-speech)). Without piper, `kdos speech say` and
`kdos speech voice get` say it is not installed and name that command, and download nothing.
Klipper is the desktop's clipboard tool, and its **Read Aloud** action appears only while piper
and a voice are both installed.

Speech to text works the same way. `kdos speech get` and `kdos speech transcribe` need whisper.cpp
(`sudo kdos update install whisper.cpp`, and `whisper-model-base-en` for a model every account
finds in `/usr/share`), and say so when it is missing.

Speech Dispatcher and BRLTTY do not use Piper (see
[Local AI, speech and translation](applications.md#local-ai-speech-and-translation)).

### Contracted braille

Contracted braille, also called grade 2, writes common words and letter groups in a shortened
form. This section shows how to choose the table BRLTTY uses for it.

BRLTTY is built with liblouis, which installs 323 translation tables (`.ctb`, `.utb` and `.tbl`
files) covering literary and computer braille for many languages. They are installed under
`/usr/share/liblouis/tables`.

Name a liblouis table with a `louis:` prefix. For Unified English Braille grade 2, put this line
in `/etc/brltty.conf`:

```ini
contraction-table louis:en-ueb-g2.ctb
```

or pass `-c louis:en-ueb-g2.ctb` on BRLTTY's command line. A table name without the prefix names
one of BRLTTY's own, smaller set of contraction tables.

A Python program reaches the same tables through the `louis` module, which is installed with
liblouis. Orca uses it for contracted braille on the desktop.

### Programs that talk to BRLTTY

This section matters when Orca, or another program, cannot reach your braille display: the account
running it has to be in the `brlapi` group.

A program reaches a running BRLTTY through BrlAPI, BRLTTY's client interface. Orca is one such
client, through the `brlapi` Python module installed with BRLTTY. Another is `brltty-clip`, which
shares a clipboard with the braille display.

BrlAPI admits a client through *polkit*, the system service other daemons ask whether a user may
perform an action. (A daemon is a program that runs in the background.) The action is
`org.a11y.brlapi.write-display`, and the rule installed with BRLTTY grants it to members of the
`brlapi` group and to nobody else. The rule tests group membership and not an active session, so it
covers a program in a console login or a background job as well as one in the desktop (see
[The security model](../03-architecture/security-model.md#polkit-and-the-authentication-agent)).

Installing BRLTTY creates the `brlapi` group and adds the desktop account to it: the account
numbered 1000, which is `kdos` on the live system and your own on an installed one. That
happens only when the group is first created, so an account removed from the group stays out
across reinstalls. You add any other account that needs braille, through Orca or otherwise, by
hand. This command adds `<user>` to the group:

```sh
sudo usermod -a -G brlapi <user>
```

There is no `/etc/brlapi.key`. A key file generated when the image is built would be the same
secret on every machine installed from it, so BrlAPI's key-file authorisation is left without a
key and polkit is what admits clients.

## The magnifier

KWin magnifies the screen around the pointer. Three chords control the zoom:

| Key | Action |
|---|---|
| `Meta+=` | Zoom in |
| `Meta+-` | Zoom out |
| `Meta+0` | Back to actual size |

The zoom follows the pointer and the text cursor, so what you type stays in view. KDOS turns on
following the text cursor, which works in every Wayland program that takes text through the input
method or the on-screen keyboard. Wayland is the display system the KDOS desktop runs on. The zoom
does not follow the keyboard focus, which KWin leaves off on Wayland.

Two places hold the magnifier's settings: System Settings → Accessibility, and Window Management →
Desktop Effects. There you choose between the full-screen zoom and a magnifying inset that follows
the pointer, and set how the view tracks the pointer and the text cursor.

While either is on, Phosphor mode's CRT pass stands aside, because scanlines and glow, once
magnified, make text harder to read (see [Phosphor mode](theming.md#phosphor-mode)).

## Larger text

Text can be made larger in several places, depending on what you want to enlarge:

| What | Where |
|---|---|
| Every font at once | System Settings → Text & Fonts: the interface, fixed-width, toolbar, menu and window-title sizes |
| Everything, text and controls alike | System Settings → Display & Monitor: the scale of each screen, which may be a fraction |
| One Konsole tab | `Ctrl++`, `Ctrl+-` and `Ctrl+0` |
| Konsole's default | The profile's font, under **Settings → Edit Current Profile → Appearance** |
| A web page | The browser's own zoom, `Ctrl++` |
| The text consoles | The console font is a fixed 16×32-pixel bitmap |

The Welcome tour's **Make Text Larger…** opens the font page.

A new font size does not reach everything in the same way:

- Open windows show the new size in their text, but the windows keep their size. A label can be
  cut short until you make the window larger.
- The panel, Kickoff (the application menu) and the Welcome tour take the new size once they are
  reopened, or at the next login.
- A boxed application takes the fonts and the scale the session hands it. One that ignores them
  keeps its own toolkit's settings.

### The pointer size

System Settings → Mouse & Touchpad → Cursors sets the pointer's size, and KWin draws the pointer at
that size over every window. The pointer theme is Breeze's, at 24 pixels by default.

KWin's shake effect briefly enlarges the pointer when you shake it, so that you can find it on a
large screen.

## Keyboard aids

Three aids change how the keys of a physical keyboard are read. All three are off until you turn
them on in System Settings → Accessibility or on the Welcome tour's Accessibility page:

| Aid | What it does |
|---|---|
| Sticky keys | Press and release `Shift`, `Ctrl`, `Alt` or `Meta` on its own and it applies to the next key; pressed twice, it stays on until pressed again |
| Slow keys | A key counts only once it has been held down for a moment; a key brushed and released sooner is ignored |
| Bounce keys | A second press of the same key soon after the first is ignored, so a hand that shakes does not type a letter twice |

The delays, and whether a sound or a notification marks each aid's use, are on the same page.

The aids act on the desktop's shortcuts as well as on windows, because KWin applies them before a
key reaches anything else.

## Dwell click

Dwell click clicks wherever the pointer comes to rest. It is for anyone who can move a pointer but
cannot press a button reliably.

Turn it on in System Settings → Accessibility, or on the Welcome tour's Accessibility page. The
rest time is set on the Accessibility page.

## Pointing from the keyboard

Mouse keys let you point without a mouse. The number pad moves the pointer and clicks:

- the digits around `5` move the pointer;
- `5` clicks;
- the keys above the pad choose the button.

Turn mouse keys on in System Settings → Accessibility (Mouse Navigation) or on the Welcome tour's
Accessibility page. The speed and acceleration are set there.

## Writing with Dasher

This section covers two programs for people who cannot type or cannot speak: Dasher, which writes
text, and KMouth, which speaks it. Dasher and KMouth are not on the image;
`sudo kdos update install dasher` and `sudo kdos update install kmouth` install them.

Dasher writes text without a keyboard. Letters stream towards the pointer in boxes sized by how
likely each one is to come next, and steering into a box writes its letter. A mouse, a head
pointer, an eye tracker that moves the pointer or a single switch is therefore enough. Dasher can
speak what has been written through Speech Dispatcher.

Dasher runs under [Xwayland](../06-reference/glossary.md#xwayland), which lets programs written
for the X11 window system run on the Wayland desktop. It does so because it reads the pointer
through X11. Its direct mode, which types into another application, reaches only other X11
windows. For a Wayland window, write in Dasher's own text box and paste.

KMouth is for someone who cannot speak. It speaks what is typed into it, or a sentence picked from
its phrase books, through Speech Dispatcher. On its first start it offers a voice in the session's
language, an English one under the default `en_US.UTF-8`. You can choose another in its first-run
dialogue or later under Settings → Configure KMouth.

## The on-screen keyboard

Plasma's on-screen keyboard, Plasma Keyboard, types into whichever window has the keyboard focus.
It is for typing without a physical keyboard.

The on-screen keyboard is off until you choose it. KWin runs one *input method* (the program that
turns key presses or taps into text) at a time, and the one KDOS starts is fcitx5. To switch to
the on-screen keyboard:

1. Open System Settings → Keyboard → Virtual Keyboard and choose **Plasma Keyboard**.
2. The keyboard now appears when a text field is focused by touch or a tablet pen. To have a mouse
   click bring it up too, set **Show Virtual Keyboard** on the same page to **With Touch, Tablet,
   and Mouse**.

A program running under Xwayland does not say when a text field has the focus, so the keyboard
does not appear by itself over one.

### What choosing Plasma Keyboard replaces

Choosing Plasma Keyboard replaces fcitx5, which is what types Chinese, Japanese and Korean. Those
engines and their fonts are the `lang-zh`, `lang-ja` and `lang-ko` groups (see
[Input methods](administration.md#input-methods)).

You add an engine on System Settings → Input Method → **Add Input Method…**. The list shows the
engine after either of these:

- unticking **Only Show Current Language**, which in KDOS's English session hides every Chinese,
  Japanese and Korean engine;
- typing the engine's name in the list's **Search…** field.

### On the lock screen and the login screen

The lock screen shows a **Virtual Keyboard** button only while the input method draws a keyboard.
With fcitx5, which draws none, there is no button. Choose Plasma Keyboard first if you want to type
on the lock screen without a keyboard. Its own Enter key does not unlock the screen, and the arrow
beside the password field does not always; a physical Enter key does. See
[Known gaps](../06-reference/known-gaps.md#plasma-keyboards-enter-does-not-unlock-the-lock-screen).

The login screen has Plasma Keyboard whatever the session's input method is, because its own KWin
starts it. The keyboard appears when the password field is touched, and the **Virtual Keyboard**
button at the bottom left shows and hides it for a mouse. With more than one keyboard layout set,
the button beside it names the current layout and switches to the next.

## Colour and contrast

KDOS has eight colour schemes, called accents: `phosphor`, `amber`, `ice`, `bone` (the default),
`norton`, `borland`, `perfect` and `paper`. `paper` is the only light one, dark text on a pale
ground. Change the accent in any of three places:

- System Settings' KDOS Look page. The accents there are a radio group: Tab lands on the current
  accent, the arrow keys move between them without changing anything, and Space or Enter applies
  the focused one. The installer's Look page groups its accent cards the same way.
- The Welcome tour's Accessibility page, which offers the most legible dark accent and the light
  one.
- A terminal. This command switches to the `paper` accent:

```sh
kdos theme paper
```

### The contrast floors

Contrast is written as a ratio between the brightness of two colours, and a higher ratio is
easier to read. Every scheme is checked against contrast floors when the image is built, and none
can ship below them:

- every text role at 4.5:1 or better on both backgrounds it is drawn on, the AA level of the
  Web Content Accessibility Guidelines (WCAG) for normal-sized text;
- focus and hover decorations at 3:1;
- a selected row at 4.5:1, for its own text and for the list's ordinary text over a translucent
  selection.

The desktop's icon labels are white on every accent. Under `paper`, whose wallpaper is near-white,
each label sits on a dark rounded backing that holds it above 4.5:1 on any wallpaper. On a dark
accent it has only a shadow. See
[How the accents are kept readable](theming.md#how-the-accents-are-kept-readable).

Kontrast, installed with `sudo kdos update install kontrast`, checks any pair of colours against
the same guidelines.

### Colour-blindness correction, inversion and Night Light

KWin also corrects for colour blindness (protanopia, deuteranopia and tritanopia), and inverts the
colours of the whole screen or of one window. Both are under System Settings → Accessibility and
Desktop Effects.

Inversion is off until its effect is turned on there. From then on `Meta+Ctrl+I` inverts the
screen and `Meta+Ctrl+U` inverts the window.

Night Light warms the whole screen towards a lower colour temperature on the schedule set on its
System Settings page. `Meta+Ctrl+Shift+N` turns it on, warm at once and all day, or off.

## Reducing motion

One switch stops every animation:

- windows opening, closing and moving between desktops;
- the overview;
- popups and notifications sliding in;
- with Phosphor mode on, the CRT's unfolding, folding, degauss and power-down.

Plasma, KWin and every KDE application follow the switch at once. Phosphor mode's still picture
stays: only its motion stops.

This command flips the switch: it turns reduced motion on if it is off, and off if it is on.

```sh
kdos toggle reduced-motion
```

The same switch is on the Welcome tour's Accessibility and Look pages, and on System Settings →
General Behavior, where the animation speed slider's fastest end is instant.

KDOS ships animations at half KDE's usual length. `kdos toggle reduced-motion` writes
`AnimationDurationFactor=0` into your own `~/.config/kdeglobals`. Turning it off removes that key
again, so the shipped speed applies.

See [Animation speed](../04-programs/kwin.md#animation-speed) for the setting KWin's effects
follow, and [Motion](../03-architecture/design-language.md#motion) for the rule every animation
follows.

## Boxed applications

A *box* is the container an application from the catalogue runs in (see the
[glossary](../06-reference/glossary.md#box)). This section explains when the screen reader can
read an application in a box, and how to make sure it can.

Inside a box the ordinary Linux accessibility stack applies. An application's toolkit publishes
its tree of accessible objects on the accessibility bus, and Orca on the host reads it like any
other window. The host is the KDOS system outside the box.

A box's bus filter decides whether the box can reach the accessibility bus. It lets the box reach
it whenever assistive technology is in use, which means any of these:

- the screen reader is switched on in System Settings;
- a reader or another assistive program is attached to the accessibility bus;
- the file `~/.config/kdos/a11y` exists.

Otherwise the box is kept off the accessibility bus, and `kdos-appbox` puts `NO_AT_BRIDGE=1` and
`GTK_A11Y=none` in its environment, so that a GTK application does not spend its start-up looking
for it.

To let every box reach the accessibility bus whatever else is running, create that file. An empty
one is enough, and `touch` creates the file if it does not exist:

```sh
touch ~/.config/kdos/a11y
```

To decide one launch, set `KDOS_A11Y` in front of the command:

```sh
KDOS_A11Y=1 hugin                        # the command on your PATH
KDOS_A11Y=1 kdos-appbox -b app.hugin run hugin
```

`KDOS_A11Y=0` keeps that launch off the accessibility bus whatever else is true. Any other
non-empty value lets it reach the bus.

A box's filter is set when the box starts, so a screen reader switched on later reaches a running
box from its next start. What a boxed application offers is whatever its own toolkit publishes.

## See also

- [Configuration](../06-reference/configuration.md#configkdosa11y) — the `~/.config/kdos/a11y` file
- [KWin](../04-programs/kwin.md#accessibility) — zoom and the keyboard and pointer aids as KWin provides them
- [kdos-appbox](../04-programs/kdos-appbox.md#the-environment-a-box-gets) — how a box's environment is built
- [Administration](administration.md#services) — starting, stopping and disabling the `brltty` service
- [The desktop](desktop.md#accessibility) — the accessibility shortcuts
- [Theming](theming.md) — fonts, accents and Phosphor mode
- [The ports catalogue](../06-reference/ports-catalogue.md) — `orca`, `brltty`, `liblouis`, `espeak-ng` and `speech-dispatcher` among the other ports

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 11.* Previous: [10. Administration](administration.md) · [Contents](../README.md) · Next: [12. Architecture overview](../03-architecture/overview.md)
