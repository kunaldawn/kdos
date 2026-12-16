# Desktop troubleshooting

Use this page when the desktop does not come up, comes up wrong, or stops. Several programs run
in turn between the end of the boot and a working Plasma session, and each one is a stage. For
each stage, this page lists what it leaves behind and where its log is. It also shows how to get
a working desktop back from the recovery console, a text login that stays available when the
desktop does not.

The stages themselves are described in [The session](../../kdos/03-architecture/session.md). The
settings each problem leads to are on the other pages of this part.

## Installation

Nothing is installed for this page. The tools it uses are on every image:

| Tool | From | Used for |
|---|---|---|
| `kdos doctor` | [kdos-tools](#port-kdos-tools) | One report on the whole machine. Its Session section checks the session bus, elogind and, inside a session, KWin, plasmashell, the KDE portal, the session manager and the secret service. Its Desktop section checks the lock screen's PAM stack and setuid helpers, Xwayland and its socket directory, and fcitx5 |
| `loginctl` | [elogind](#port-elogind) | Which sessions exist, which is active, and unlocking or ending one |
| `qdbus6` | [qt6-qttools](#port-qt6-qttools) | Asking KWin, plasmashell and the other session programs over the bus |
| `service --user` | [kdos-tools](#port-kdos-tools) | The user's own services: the session bus, PipeWire, the timers |

Some of the names in the table:

- The session bus is the message channel that the programs of one login use to talk to each
  other.
- [elogind](../../kdos/06-reference/glossary.md#elogind) keeps track of who is logged in and
  which session may use the screen and the input devices.
- [KWin](../../kdos/06-reference/glossary.md#kwin) draws the windows and owns the display.
- plasmashell draws the panels and the desktop.
- A [portal](../../kdos/06-reference/glossary.md#portal) is how a sandboxed application asks
  the host to do something it cannot do itself, such as open a file chooser.
- PAM is the set of modules that checks a password at a login or an unlock.
- A setuid helper is a small program that runs with its owner's rights, here root's, whoever
  starts it.
- [Xwayland](../../kdos/06-reference/glossary.md#xwayland) is the X server that KWin starts for
  applications that have no Wayland path.
- fcitx5 is the input method framework, used to type languages that need more than one key
  press for a character.

## Configuration

### Where each stage logs

Each stage writes what it does, and what goes wrong, to a log. This table lists the stages with
the place each one writes to.

| Stage | Log |
|---|---|
| `kdos-dm`, which starts SDDM or falls back to a text prompt | syslog, `sudo grep kdos-dm /var/log/messages` |
| SDDM and the greeter, the greeter's KWin included | `/var/log/sddm.log`, the previous boot's in `/var/log/sddm.log.old` |
| The session wrapper, startplasma, KWin, plasmashell and everything they print | `~/.local/share/sddm/wayland-session.log` |
| The user's services, and every program the session bus starts | `$XDG_RUNTIME_DIR/ksvc/kdos-svc.<name>.log` |
| elogind | `/run/kdos-svc.elogind.log` and syslog |
| A crash of KWin or of an application | The session log; the crash handler DrKonqi is not installed |

[SDDM](../../kdos/06-reference/glossary.md#sddm) is the display manager, the program that shows
the login screen. The login screen itself is called the
[greeter](../../kdos/06-reference/glossary.md#greeter). Syslog is the system's general log, kept
in `/var/log/messages`.

### The recovery console

A machine has several virtual consoles, named `tty1`, `tty2` and so on, which share the one
screen and keyboard. The greeter takes `tty1`. `tty2` is a plain text login prompt. Nothing on
`tty1` can take it away, so it is the place to work from when the desktop is broken. See
[Login and autologin](login-and-autologin.md#logging-in-on-the-recovery-console).

Every procedure below starts there. To reach it, press `Ctrl+Alt+F2` from the desktop or the
greeter, or `Alt+F2` at a text console.

## Usage

### Finding which stage stopped

Start here when you do not know what failed. The aim is to find the last stage that ran, then
read its log.

1. Log in on `tty2` as the user whose desktop failed.
2. Ask the machine:

   ```bash
   kdos doctor
   loginctl list-sessions        # a session of `sddm` is the greeter; one of yours is the desktop
   pgrep -a sddm                 # SDDM and its greeter, if they run
   ```

   `kdos doctor` prints its report on the whole machine. `loginctl list-sessions` lists the
   login sessions that exist. `pgrep -a sddm` lists the running processes whose name contains
   `sddm`, with their command lines.

3. Read the log of the last stage that ran, from the table above.

### Starting the greeter again

This command stops SDDM, and the system then starts it again with a new greeter:

```bash
sudo pkill -x sddm
```

`pkill -x sddm` ends every process named exactly `sddm`.

SDDM is not a service, so there is no service to restart. Instead, `init`, the first process
on the system, respawns `kdos-dm`: whenever `kdos-dm` exits, `init` starts it again. `kdos-dm`
then starts SDDM again. If SDDM exits three times within a minute, `kdos-dm` puts a text password
prompt on `tty1` instead. Logging out of that prompt starts `kdos-dm` again, which tries SDDM
once none of those three exits is inside the minute any more.

### Starting the desktop by hand from tty2

To see what a session prints, start one on `tty2` itself:

```bash
startplasma-wayland 2>&1 | tee ~/plasma.log
```

It runs as the `tty2` session. Everything it prints appears on the console and is also saved in
`~/plasma.log`, so you can read it afterwards. Leave the session with Log Out.

### Resetting the desktop's configuration

A setting that keeps the session from starting is in `~/.config`, the directory in your home
where programs keep their settings. From `tty2`, move the likely files aside, then log in again:

```bash
mkdir -p ~/config-aside
mv ~/.config/plasma-org.kde.plasma.desktop-appletsrc ~/.config/plasmashellrc ~/config-aside/   # the panels
mv ~/.config/kwinrc ~/.config/kwinoutputconfig.json ~/config-aside/                            # KWin and the screens
```

The first command makes a directory to hold the files. The other two move the settings of the
panels, and of KWin and the screens, into it. Nothing is deleted, so you can move a file back.

The KDOS defaults in `/usr/share/kdos/xdg` take the place of the files you moved. If that is not
enough, moving the whole of `~/.config` aside starts the account as new. Copy back what you need
afterwards.

## Tips

- A virtual machine with a plain virtual display runs KWin on software rendering, which means
  the processor draws the screen in place of a graphics card. It works, more slowly, and
  [Phosphor mode](../../kdos/06-reference/glossary.md#phosphor-mode), the optional CRT look, is
  not available. `qdbus6 org.kde.KWin /KWin supportInformation | grep -i renderer` says which
  renderer is in use.
- If the desktop freezes while the pointer still moves, plasmashell (the panels and desktop) is
  stuck, not KWin. Restart it with `kquitapp6 plasmashell; kstart plasmashell` from KRunner
  (`Alt+Space`), Plasma's search and command line, or from Konsole, the terminal.
- If the pointer freezes too, KWin is stuck. Before anything else, switch to `tty2` and back,
  which makes KWin take the display again.

## Troubleshooting

**A black screen after the splash, and `tty2` answers.** The greeter is not drawing. Read
`/var/log/sddm.log`.

- A line about the display (no DRM device, which is the kernel's name for a graphics device, or
  a permission refused) means KWin could not take the screen. Look at `ls -l /dev/dri/`, which
  lists the graphics devices the kernel found, and see [Graphics drivers](graphics-drivers.md).
- A greeter that SDDM keeps restarting shows the restarts there (`Greeter exited with no login,
  starting it again (restart 1 of 2)`). SDDM gives up after three in a row, each within a
  minute of its start.

**`tty1` shows a text password prompt.** `kdos-dm` gave up on SDDM; see
[Login and autologin](login-and-autologin.md#troubleshooting).

**The greeter comes back after every login.** The session ended at once. The last lines of
`~/.local/share/sddm/wayland-session.log` name why. A refusal from `kdos-session-wrapper` names
the session bus or the runtime directory. See
[Session and environment](session-and-environment.md#troubleshooting).

**The session starts with no panel.** plasmashell failed. Run `plasmashell` in Konsole and read
what it prints. The KDOS [kded](../../kdos/06-reference/glossary.md#kded) module starts
plasmashell again when it stops, but gives up after five starts in a minute and says so in a
window ("Desktop shell keeps stopping") whose **Start Again** button tries once more. A broken
layout is fixed with `kdos desk kdos`.

**Everything is very slow and Phosphor mode refuses.** KWin is on software rendering. Check the
renderer as in [Tips](#tips) and see [Graphics drivers](graphics-drivers.md).

**Applications start without the KDOS look, or notifications never appear.** The session runs
with the wrong environment or bus; see
[Session and environment](session-and-environment.md#troubleshooting).

**The screen is locked and the password is refused.** See
[Screen lock](screen-lock.md#troubleshooting).

**No sound in the session.** See [Audio](audio.md).

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [The session](../../kdos/03-architecture/session.md): every stage from the greeter to the desktop
- [Login and autologin](login-and-autologin.md), [Session and environment](session-and-environment.md),
  [Screen lock](screen-lock.md), [Graphics drivers](graphics-drivers.md),
  [Diagnostics](diagnostics.md), [Recovering an unbootable system](recovering-an-unbootable-system.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 448.* Previous: [447. Diagnostics](diagnostics.md) · [Contents](../README.md) · Next: [449. Recovering an unbootable system](recovering-an-unbootable-system.md)
