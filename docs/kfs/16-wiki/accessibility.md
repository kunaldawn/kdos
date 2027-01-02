# Accessibility

This page sets up the [screen reader]{.idx} Orca, [braille]{.idx} and speech at a text console, the
[magnifier]{.idx}, and the other aids. What each can and cannot do is in
[Accessibility](../../kdos/02-user-guide/accessibility.md).

## Installation

| Port | Provides |
|:--|:--|
| [orca](#port-orca), [at-spi2-core](#port-at-spi2-core) | The screen reader, and the accessibility bus applications publish to |
| [kwin](#port-kwin) | Zoom, sticky, slow and bounce keys, mouse keys, dwell click, colour correction and inversion |
| [plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop) | `kaccess`, which starts Orca on `Meta+Alt+S`, and System Settings → **Accessibility** |
| [plasma-keyboard](#port-plasma-keyboard) | The on-screen keyboard |
| [speech-dispatcher](#port-speech-dispatcher), [espeak-ng](#port-espeak-ng) | `spd-say` and [`spd-conf`]{.idx}, and the voice |
| [brltty](#port-brltty), [liblouis](#port-liblouis) | The console reader, [`brltty-clip`]{.idx}, and the braille tables in `/usr/share/liblouis/tables` |
| [piper](#port-piper), [dasher](#port-dasher) | A more natural voice, and writing by steering a pointer |

All are on the image except piper and dasher:

```bash
sudo kdos update install piper dasher
```

## Configuration

### /etc/brltty.conf

[`/etc/brltty.conf`]{.idx} names the braille display, the voice, or both. KDOS ships none, and the
service `brltty` starts nothing until the file exists. The drivers are listed in
[Turning BRLTTY on](../../kdos/02-user-guide/accessibility.md#turning-brltty-on) and `brltty(1)`.

### The brlapi group

A program such as Orca or `brltty-clip` reaches BRLTTY through BrlAPI, and polkit admits the `brlapi`
group alone. The machine's first account is in it. There is no `/etc/brlapi.key`, because a key made with
the image would be the same on every machine.

### The aids' settings

`~/.config/kaccessrc` holds the keyboard aids and the screen reader. `~/.config/kwinrc` holds zoom and
colour correction. `/usr/share/kdos/xdg/kaccessrc` locks one key, without which Plasma could look for a
systemd unit to start Orca:

<!-- kfs:include fs/usr/share/kdos/xdg/kaccessrc -->

### Boxed applications

A program on the accessibility bus can read every application's text. So a
[box](../17-appendices/glossary.md#box) gets the bus only if, when it starts, the screen reader is on,
another assistive program is attached, or `~/.config/kdos/a11y` exists. `KDOS_A11Y=1` or `0` in front of
a launch decides that launch.

## Usage

### Reading the desktop with Orca

Press `Meta+Alt+S`, on the desktop or at the login screen. The same keys stop it. `Orca+Space` opens
Orca's preferences; the Orca key is `Insert`, or `Caps Lock` in the laptop layout.

### Braille or speech at a text console

1. Log in on `tty2` (`Ctrl+Alt+F2`).
2. Write the configuration. This one finds a display on USB and speaks with eSpeak NG:

   ```bash
   sudo tee /etc/brltty.conf <<'EOF'
   braille-driver auto
   braille-device usb:
   speech-driver  en
   EOF
   ```

   For contracted braille, add a liblouis table, such as `contraction-table louis:en-ueb-g2.ctb`.

3. Start it. It then starts at every boot while the file exists:

   ```bash
   sudo service start brltty
   service status brltty
   ```

BRLTTY's voice and the desktop cannot use the sound card at the same moment. Braille is not affected,
and on the desktop Orca drives the same display. On the live medium the file is lost at power-off unless
the medium has a [persistence store](live-persistence.md).

### Letting another account use BrlAPI

```bash
sudo usermod -a -G brlapi <user>
```

The account has the group from its next login.

### Speaking from a terminal

```bash
spd-say "The build has finished"
espeak-ng "The build has finished"
```

`spd-conf` writes a configuration of your own and runs diagnostics.

### Magnifying the screen

`Meta+=` and `Meta+-` zoom in and out around the pointer, and `Meta+0` returns to normal. System
Settings → **Accessibility** → **Zoom and Magnifier** offers a magnifier window instead.

### Keyboard and pointer aids

| Aid | Where in System Settings |
|:--|:--|
| Sticky keys; five presses of `Shift` also turn them on | **Accessibility** → **Modifier Keys** |
| Slow keys, which `Shift` held for eight seconds also turns on, and bounce keys | **Accessibility** → **Keyboard Filters** |
| Mouse keys: the number pad moves the pointer and `5` clicks | **Mouse** → **Keyboard Navigation** |
| Dwell click: resting the pointer clicks | **Accessibility** |
| Pointer size, up to 72 pixels | **Colors & Themes** → **Cursors** |

### The on-screen keyboard

Choose **Plasma Keyboard** on System Settings → **Keyboard** → **Virtual Keyboard**. It appears when a
text field of a Wayland application takes the focus, and its tray entry shows and hides it. While it is
chosen, the other [input methods](input-methods.md) are off.

### Colour, text size and motion

- `kdos theme paper` is the one light accent.
- System Settings → **Accessibility** → **Color Blindness Correction** filters the screen for
  protanopia, deuteranopia or tritanopia. **Invert**, in Desktop Effects, inverts the screen or a
  window.
- System Settings → **Text & Fonts** → **Adjust All Fonts** enlarges the text; a
  [larger scale](displays-and-scaling.md#the-size-of-the-desktops-text) enlarges everything.
- `kdos toggle reduced-motion` stops every animation. Run it again to bring them back.

### Letting a boxed application be read

Stop a box that started before Orca, then open the application again. The first command here is needed
only for a tool other than Orca:

```bash
touch ~/.config/kdos/a11y
kdos-box stop <box>
```

## Tips

- The key card (`Meta+F1`) lists the accessibility keys.
- If a keyboard misbehaves, a gesture may have turned an aid on. Turn the gestures off on the same
  pages.

## Troubleshooting

**`Meta+Alt+S` does nothing.** Run `orca` in Konsole and read what it prints. Then check that
`grep -A2 ScreenReader ~/.config/kaccessrc` shows no `SystemdManaged=true`.

**Orca is silent.** Run `spd-say test`. If you hear nothing, run `spd-conf -d` and see
[Audio](audio.md).

**BRLTTY never starts at boot.** `/etc/brltty.conf` is missing or empty, and `/run/kdos-init.brltty.log`
says `[SKIP]`. Write the file and start the service.

**BRLTTY runs, and there is no speech.** The desktop holds the sound card. Use Orca for speech there,
and drop the `speech-driver` line.

**BRLTTY keeps restarting.** Read `sudo tail /run/kdos-svc.brltty.log`. If it says
`Assertion failed: !snd_interval_empty(i)`, `kdos_card` in `/etc/alsa/conf.d/99-kdos-pipewire.conf` has
been changed; it must be `type empty`.

**`brltty-clip` is refused.** `id` does not list `brlapi`. Add the account as above and log in again.

## Known gaps

- [The overview is silent, and the lock screen only partly read](../../kdos/06-reference/known-gaps.md#the-overview-is-silent-under-the-screen-reader-and-the-lock-screen-only-partly-read)

## See also

- [Services](services.md), [Fonts and theming](fonts-and-theming.md), [Screen lock](screen-lock.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 449.* Previous: [448. Fonts and theming](fonts-and-theming.md) · [Contents](../README.md) · Next: [450. Portals and screen sharing](portals-and-screen-sharing.md)
