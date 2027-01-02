# Desktop troubleshooting

Use this page when the desktop does not come up, comes up wrong, or stops. Find the last program that
ran, then read its log.

## Installation

These tools are on every image:

| Tool | Used for |
|---|---|
| `kdos doctor` | One report on the machine. Its Session and Desktop sections check the session bus, elogind, KWin, plasmashell, the portal, the lock screen's password helper, Xwayland and fcitx5 |
| `loginctl` | Which sessions exist, which is active, and unlocking or ending one |
| `qdbus6` | Asking KWin and the other desktop programs |
| `service --user` | Your own services: the session bus, PipeWire, the timers |

## Configuration

### Where each stage logs

| Stage | Log |
|---|---|
| `kdos-dm`, which starts SDDM or falls back to a text prompt | `sudo grep kdos-dm /var/log/messages` |
| [SDDM](../../kdos/06-reference/glossary.md#sddm) and its [greeter](../../kdos/06-reference/glossary.md#greeter), the login screen | `/var/log/sddm.log`, and the previous boot's `/var/log/sddm.log.old` |
| The session: its wrapper, KWin, plasmashell and everything they print | `~/.local/share/sddm/wayland-session.log` |
| Your services, and every program the session bus starts | `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log` |
| elogind | `/run/kdos-svc.elogind.log` and syslog |
| A crash of KWin or an application | The session log. There is no crash dialog |

### The recovery console

`tty2` is a plain text login that no fault of the desktop takes away. Press `Ctrl+Alt+F2` from the
desktop or the greeter, or `Alt+F2` at a text console. Every procedure below starts there. See
[Login and autologin](login-and-autologin.md#logging-in-on-the-recovery-console).

## Usage

### Finding which stage stopped

1. Log in on `tty2` as the user whose desktop failed.
2. Ask the machine:

   ```bash
   kdos doctor
   loginctl list-sessions        # a session of `sddm` is the greeter; one of yours is the desktop
   pgrep -a sddm                 # SDDM and its greeter, if they run
   ```

3. Read the log of the last stage that ran, from the table above.

### Starting the greeter again

```bash
sudo pkill -x sddm
```

SDDM is not a service. `init` starts `kdos-dm` again whenever it exits, and `kdos-dm` starts SDDM. If
SDDM exits three times within a minute, `kdos-dm` puts a text password prompt on `tty1` instead. After a
minute, logging out of that prompt tries SDDM again.

### Starting the desktop by hand from tty2

To see what a session prints, start one there:

```bash
startplasma-wayland 2>&1 | tee ~/plasma.log
```

Leave it with Log Out.

### Resetting the desktop's configuration

A setting that stops the session is in `~/.config`. Move the likely files aside, then log in again.
KDOS's defaults take their place, and you can move any file back:

```bash
mkdir -p ~/config-aside
mv ~/.config/plasma-org.kde.plasma.desktop-appletsrc ~/.config/plasmashellrc ~/config-aside/   # the panels
mv ~/.config/kwinrc ~/.config/kwinoutputconfig.json ~/config-aside/                            # KWin and the screens
```

If that is not enough, move the whole of `~/.config` aside, and copy back what you need afterwards.

## Tips

- If the desktop freezes and the pointer still moves, plasmashell is stuck. Run
  `kquitapp6 plasmashell; kstart plasmashell` from KRunner (`Alt+Space`) or Konsole.
- If the pointer freezes too, KWin is stuck. Switch to `tty2` and back first, which makes KWin take the
  screen again.
- `qdbus6 org.kde.KWin /KWin supportInformation | grep -i renderer` says what draws the desktop.
  `llvmpipe` is software rendering, which is normal in a virtual machine with a plain display.

## Troubleshooting

**A black screen after the splash, and `tty2` answers.** The greeter is not drawing. Read
`/var/log/sddm.log`. A line about a missing DRM device or a refused permission means that KWin could not
take the screen: look at `ls -l /dev/dri/` and see [Graphics drivers](graphics-drivers.md). SDDM gives
up on a greeter that fails three times in a row, each within a minute.

**`tty1` shows a text password prompt.** `kdos-dm` gave up on SDDM. See
[Login and autologin](login-and-autologin.md#troubleshooting).

**The greeter comes back after every login.** The session ended at once. The end of
`~/.local/share/sddm/wayland-session.log` says why. See
[Session and environment](session-and-environment.md#troubleshooting).

**The session starts with no panel.** Run `plasmashell` in Konsole and read what it prints. KDOS starts
a stopped plasmashell again by itself, up to five times a minute. Then a window says "Desktop shell
keeps stopping", and its **Start Again** button tries once more. Repair a broken layout with
`kdos desk kdos`.

**Everything is slow, and Phosphor mode refuses.** KWin is on software rendering. See
[Graphics drivers](graphics-drivers.md).

**Applications start without the KDOS look, or notifications never appear.** The session has the wrong
environment or bus. See [Session and environment](session-and-environment.md#troubleshooting).

**The lock screen refuses the password.** See [Screen lock](screen-lock.md#troubleshooting).

**No sound.** See [Audio](audio.md#troubleshooting).

## Known gaps

- [A crashed program shows no crash dialog](../../kdos/06-reference/known-gaps.md#a-crashed-program-shows-no-crash-dialog)
- [A greeter that keeps failing is not seen by `kdos-dm`](../../kdos/06-reference/known-gaps.md#a-greeter-that-keeps-failing-is-not-seen-by-kdos-dm)

## See also

- [The session](../../kdos/03-architecture/session.md): every stage from the greeter to the desktop
- [Diagnostics](diagnostics.md), [Recovering an unbootable system](recovering-an-unbootable-system.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 452.* Previous: [451. Diagnostics](diagnostics.md) · [Contents](../README.md) · Next: [453. Recovering an unbootable system](recovering-an-unbootable-system.md)
