# Screen lock

The [screen lock]{.idx} covers every screen and asks for your password before it shows the session
again. KWin runs it, through [kscreenlocker]{.idx}.

## Installation

| Port | Provides |
|---|---|
| [kscreenlocker](#port-kscreenlocker) | The lock screen, the **Screen Locking** page, and the PAM stacks `kde` and `kde-fingerprint` |
| [powerdevil](#port-powerdevil) | The timers that dim and turn off the screen |
| [elogind](#port-elogind) | The signal to lock before the machine sleeps, and `loginctl lock-session` |
| [pam](#port-pam) | `unix_chkpwd`, the setuid helper that checks the password |

## Configuration

### When the screen locks

The screen locks after 10 minutes. On mains power it dims after 5 and turns off after 15, and sooner on
battery. For the first 5 seconds of the lock, a key or a move unlocks it without a password. The machine
always wakes locked. KDOS's settings are in `/usr/share/kdos/xdg/kscreenlockerrc` and `powerdevilrc`;
yours are in `~/.config/kscreenlockerrc` and win. The picture is the accent's wallpaper, dimmed (on
`paper`, lightened), until you choose another.

**A virtual machine and the live medium never lock on a timer.** The live account's password is `kdos`.
`Meta+L` and the lock on waking work there too.

### The PAM stacks

The lock screen checks a password against `/etc/pam.d/kde` and, at the same time, a finger against
`/etc/pam.d/kde-fingerprint`. Smart cards, FIDO keys and faces do not unlock it.

### An autologin that starts locked

On an encrypted machine with one account that logs in by itself, the session
[starts behind the lock screen](login-and-autologin.md#the-pam-stacks).

## Usage

### Locking and unlocking

Press `Meta+L`, use the Lock button of the Application Launcher, or type:

```bash
loginctl lock-session
```

Type the account's password and press `Enter`, or touch the fingerprint reader. **Switch User** goes to
the login screen and leaves this session locked.

### Changing when the screen locks

Open System Settings → **Screen Locking**. Set the minutes under **Lock screen automatically**, the time
without a password under **Delay before password required**, and **Lock after waking from sleep**. Then
press **Apply**.

### Keeping the screen on for a while

Turn on **Manually block sleep and screen locking** in the battery applet, or run
`kdos toggle stay-awake`. The applet also lists the programs, such as a video player, that hold the lock
off.

## Tips

- If the lock screen dies, the session stays locked. Press a key to start it again.
- `sudo loginctl lock-sessions` locks every session on the machine.

## Troubleshooting

**The correct password is refused.** Log in on `tty2` with it. If that fails too, the password is wrong.
If it works, check the helper:

```bash
ls -l /usr/sbin/unix_chkpwd     # -rwsr-xr-x root: setuid
sudo grep -E 'kscreenlocker|unix_chkpwd' /var/log/messages | tail
```

Without the setuid bit every unlock fails.

**The lock screen will not go away.** Unlock it from another console:

1. Press `Ctrl+Alt+F2` and log in as the same user.
2. Find the session, and unlock it:

   ```bash
   loginctl list-sessions
   loginctl unlock-session <id>
   ```

3. Press `Ctrl+Alt+F1`.

**The screen does not lock after the timeout.** A program holds it off; the battery applet names it.

**The machine wakes unlocked.** Turn **Lock after waking from sleep** back on.

## Known gaps

- [Plasma Keyboard's Enter does not unlock the lock screen](../../kdos/06-reference/known-gaps.md#plasma-keyboards-enter-does-not-unlock-the-lock-screen)

## See also

- [Locking, idle and power](../../kdos/02-user-guide/desktop.md#locking-idle-and-power)
- [Power management](power-management.md),
  [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 414.* Previous: [413. Login and autologin](login-and-autologin.md) · [Contents](../README.md) · Next: [415. Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md)
