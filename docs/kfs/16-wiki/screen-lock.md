# Screen lock

The [screen lock]{.idx} keeps other people out of your session while you are away from the
machine. It is Plasma's own. KWin, Plasma's window manager, runs a screen locker called
[kscreenlocker]{.idx}. The locker covers every output (every connected screen) and asks for the
account's password before the session shows again.

This page covers:

- when the screen locks by itself;
- the PAM stacks the locker checks a password against;
- locking by hand;
- what to do when the lock screen will not unlock.

Locking, idle and power together are described in
[Locking, idle and power](../../kdos/02-user-guide/desktop.md); this page gives the procedures.

## Installation

The lock needs nothing installed by hand. These are the ports that take part, and what each one
brings:

| Port | Provides |
|---|---|
| [kscreenlocker](#port-kscreenlocker) | The locker KWin runs, its greeter `kscreenlocker_greet` (the program that draws the lock screen and takes the password), the Screen Locking page of System Settings, and the PAM stacks `kde` and `kde-fingerprint` |
| [kwin](#port-kwin) | Holds the locked state: while the session is locked KWin shows only the greeter, and a greeter that dies leaves the screen locked rather than open |
| [powerdevil](#port-powerdevil) | The idle timers that dim and blank the screen, and the lock before a suspend |
| [elogind](#port-elogind) | `PrepareForSleep`, the signal on which the locker locks before the machine sleeps, and `loginctl lock-session` |
| [pam](#port-pam) | `unix_chkpwd`, the setuid helper that reads `/etc/shadow` for a process that is not root |
| [fprintd](#port-fprintd) | The fingerprint service the `kde-fingerprint` stack asks; see [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md) |

The locker runs inside the session and is not a service. The live medium and an installed system
lock alike, with one exception: neither the live medium nor a virtual machine locks on a timer.

## Configuration

### When the screen locks

KDOS ships its own defaults for the lock. They come from `fs/usr/share/kdos/xdg/kscreenlockerrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/kscreenlockerrc lines=23-34 pin=6e2969d877d3 -->

Read in plain words, these settings mean:

- The screen locks after 10 minutes without input.
- A key or a move within 5 seconds of the lock unlocks with no password.
- The machine always resumes locked.

The screen itself dims at 5 minutes and turns off at 15 on mains power. Those two timers are
PowerDevil's, the power manager, and come from `fs/usr/share/kdos/xdg/powerdevilrc`:

<!-- kfs:include fs/usr/share/kdos/xdg/powerdevilrc lines=17-19 pin=cfea8a5afb15 -->

In a virtual machine and on the live medium the screen does not lock on a timer. `XDG_CONFIG_DIRS`
is the list of directories that programs search for system-wide settings. In those two cases the
session puts an extra settings directory first in that list, where it outranks the defaults above:
`/usr/share/kdos/xdg-vm` in a virtual machine, `/usr/share/kdos/xdg-live` on the live medium.
There are two reasons:

- seen through a virtual machine's viewer, a desktop that locked itself looks like one that
  stopped;
- the live session logs in by itself, so nobody trying the system has typed the live account's
  password, `kdos`.

`Meta+L` and the lock on resume still lock there, and `kdos` unlocks them.

The extra directory sets the timeout to 0 as well as turning the automatic lock off. The timeout
of 0 is what makes System Settings → **Screen Locking** read "Never", rather than the 10 minutes
it would otherwise inherit. From `fs/usr/share/kdos/xdg-vm/kscreenlockerrc`:

<!-- kfs:include fs/usr/share/kdos/xdg-vm/kscreenlockerrc lines=20-22 pin=327a7209a464 -->

A person's choices on System Settings → **Screen Locking** are saved in
`~/.config/kscreenlockerrc` and outrank all of these.

### The PAM stacks

PAM (Pluggable Authentication Modules) is the Linux framework a program uses to check who you
are. A PAM stack is a file under `/etc/pam.d` that lists the modules to run for one program.

The greeter checks a password against `/etc/pam.d/kde` and, in parallel, a fingerprint against
`/etc/pam.d/kde-fingerprint`. Both files are written by the kscreenlocker port, from
`ports/core/kde/kscreenlocker/build.sh`:

<!-- kfs:include ports/core/kde/kscreenlocker/build.sh lines=28-42 pin=fdaab59dcb2f -->

The `kde` stack passes the work on to `system-auth`. `system-auth` runs `pam_unix`, which, in a
process that is not root, asks `unix_chkpwd` to check the password against `/etc/shadow`.
`/etc/shadow` is the file that holds every account's password in hashed form. `unix_chkpwd` is
setuid: it carries a permission bit that makes it run as its owner, root, whoever starts it.

Smart card, face and FIDO unlocking are compiled out.

### An autologin that starts locked

Autologin starts a session at boot without asking for a password. On the encrypted single-account
machine whose install asked for autologin, the session starts behind the lock screen: the
autologin's own configuration directory carries `LockOnStart=true`. See
[Login and autologin](login-and-autologin.md#the-pam-stacks).

## Usage

### Locking by hand

You can lock the screen yourself at any time:

- Press `Meta+L`, or use the Lock button in the Application Launcher's Leave row.
- From a terminal, run `loginctl lock-session`, which asks elogind to lock the current session, or
  `qdbus6 org.freedesktop.ScreenSaver /ScreenSaver Lock`. elogind is the service that keeps track
  of who is logged in.

### Unlocking

Type the account's password and press `Enter`, or touch an enrolled finger. The greeter shows the
clock and the media controls. **Switch User** goes back to SDDM's greeter, the login screen, for
another account while this session stays locked.

### Changing when the screen locks

1. Open System Settings → **Screen Locking**.
2. Set **Lock screen automatically** to the minutes you want, or turn it off. Set **Delay before
   password required** for the grace, the short time after the lock in which no password is
   asked. Turn **Lock after waking from sleep** on or off.
3. Press **Apply**. It applies at once.

### Keeping the screen on for a while

The battery and brightness applet in the system tray has **Manually block sleep and screen
locking**, which holds both until it is turned off. A video player or a presentation does the same
while it plays, through the inhibition interface, which lets an application ask for sleep and
locking to be held off. The applet lists who holds one.

## Tips

- The lock is drawn by KWin, so a lock screen that seems frozen is a greeter that died. KWin keeps
  the session locked and offers to restart the greeter; press a key or move the pointer.
- The lock screen's wallpaper follows the accent, the KDOS colour palette in use: `kdos theme`
  moves it to the chosen accent's wallpaper while it still names a KDOS one.
- `loginctl lock-sessions`, as root, locks every session on the machine, for example before
  handing a shared machine over.

## Troubleshooting

**The correct password is refused.** Log in on `tty2`, the second text console, with the same
password. A refusal there too means the password is not what you think. If `tty2` accepts it,
check the helper. The first command lists the helper's permissions. The second searches the system
log, `/var/log/messages`, for the locker's and the helper's messages. `sudo` runs it as root; the
log is readable only by root and the `wheel` group:

```bash
ls -l /usr/sbin/unix_chkpwd     # -rwsr-xr-x root: setuid
sudo grep -E 'kscreenlocker|unix_chkpwd' /var/log/messages | tail
```

Without the setuid bit no process but root can check a password, and every unlock fails.

**The lock screen will not go away.** Unlock it from another console:

1. Press `Ctrl+Alt+F2` and log in as the same user.
2. Run `loginctl list-sessions` to find the locked graphical session's id, then
   `loginctl unlock-session <id>`.
3. Press `Ctrl+Alt+F1`.

**The screen does not lock after the timeout.** Something holds an inhibition: open the battery
and brightness applet to see which application. A virtual machine and the live medium do not lock
on a timer by design; `echo "$XDG_CONFIG_DIRS"` starts with an overlay there, the extra settings
directory described under [When the screen locks](#when-the-screen-locks).

**The machine resumes unlocked.** `LockOnResume` was turned off on the Screen Locking page; turn
**Lock after waking from sleep** back on.

## Known gaps

- [Known gaps](../../kdos/06-reference/known-gaps.md): the desktop's open items

## See also

- [Power management](power-management.md): idle dimming, suspend and the lid
- [Login and autologin](login-and-autologin.md): the greeter, and an autologin that starts locked
- [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md): enrolling a finger
- [Security model](../../kdos/03-architecture/security-model.md): the setuid helpers and PAM

<!-- book-nav -->
---

*Part XVI. System administration, chapter 408.* Previous: [407. Login and autologin](login-and-autologin.md) · [Contents](../README.md) · Next: [409. Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md)
