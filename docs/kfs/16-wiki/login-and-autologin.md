# Login and autologin

[SDDM]{.idx} shows the login screen on `tty1` and starts your desktop. This page turns
[autologin]{.idx} on or off, and helps when a login does not reach the desktop. What happens after the
login is in [Session and environment](session-and-environment.md).

The live medium logs the `kdos` account in by itself. An installed machine shows the login screen,
unless you asked the installer for something else.

## Installation

Every image has all of it:

| Part | From |
|---|---|
| The login screen | [sddm](#port-sddm), with the theme [kdos-sddm-theme](#port-kdos-sddm-theme) |
| `kdos-dm`, which starts SDDM and gives a text login when it cannot | the base filesystem |
| The Login Screen page of System Settings | [sddm-kcm](#port-sddm-kcm) |
| The text login on `tty2` | [util-linux-login](#port-util-linux-login) |
| The first-boot wizard, on a machine set up for someone else | [plasma-setup](#port-plasma-setup) |

## Configuration

### /etc/sddm.conf.d/

SDDM reads `/usr/lib/sddm/sddm.conf.d/`, then this directory in the order of the names, then
`/etc/sddm.conf`. The last value of a key wins.

- `00-kdos.conf` is KDOS's: the Wayland login screen, the theme, and accounts from uid 1000 to 60000.
- [`kde_settings.conf`]{.idx term="/etc/sddm.conf.d/kde_settings.conf"} holds the automatic login. The
  Login Screen page and the installer write it. This is the live medium's:

<!-- kfs:include fs/etc/sddm.conf.d/kde_settings.conf -->

`Relogin=true` logs the account in again after a logout. With no `[Autologin]` group, SDDM shows the
login screen.

### The PAM stacks

`/etc/pam.d/sddm` checks a password login, and `sddm-autologin` lets an automatic one through. The
second refuses every account below uid 1000 except the first-boot wizard's. See
[The login stacks](../../kdos/03-architecture/security-model.md#the-login-stacks).

**An autologin can start locked.** When you ask the installer for autologin, it also writes
`LockOnStart=true` to `/etc/kdos/autologin-xdg/kscreenlockerrc`, unless you chose no password after the
disk passphrase. The desktop then comes up behind the lock screen. Only an automatic login reads that
directory.

### Other files

| File | Holds |
|---|---|
| `/etc/inittab` | What starts on `tty1`, `tty2` and the serial port |
| `/var/lib/AccountsService/icons/<user>` | An account's picture, set on the Users page |
| `/var/lib/sddm/` | The last user and session, and the login screen's look |
| `/etc/plasma-setup-done` | Keeps the first-boot wizard away. Without it the wizard opens at every boot |

## Usage

### Turning autologin on or off

1. Open System Settings → **Login Screen (SDDM)** → **Behavior**.
2. Tick **Automatically log in**, and choose the account and **Plasma (Wayland)**. To turn it off,
   untick it. Leave **Log in again immediately after logging off** unticked on a machine you walk away
   from.
3. Press **Apply**. It works from the next boot.

By hand, edit `/etc/sddm.conf.d/kde_settings.conf` as root. This logs `alice` in, and deleting the
group turns autologin off:

```ini
[Autologin]
User=alice
Session=plasma
```

**Anyone who starts such a machine is logged in.**

### Choosing autologin when installing

The installer offers it only with one account and an encrypted root, where the disk passphrase stands
in front of the desktop.

### Logging in on the recovery console

`tty2` is always a text login. Use it when the desktop does not come up.

1. Press `Ctrl+Alt+F2`.
2. Log in as yourself, or as `root` if root has a password.
3. Go back with `Ctrl+Alt+F1`.

Your own services start with this login if they are not running, and
[it can reach a running desktop](session-and-environment.md#reaching-a-running-session-from-tty2-or-ssh).

### Logging in on the serial console

Connect to the first serial port, `ttyS0`, at 115200 baud. An installed system asks for a login. **The
live medium gives a root shell with no password.**

### Adding an account that can log in

Add it on System Settings' **Users** page, or as [Users and groups](users-and-groups.md) shows. The
login screen lists it at once.

### Single-user mode

For a root shell with no desktop, choose `KDOS <version> (single user)` in an installed system's boot
menu. It asks for root's password, which the installer leaves locked. Set one while the machine works,
with `sudo passwd root`. The live medium's menu has no such entry. See
[Single-user and emergency mode](../../kdos/03-architecture/boot-and-init.md#single-user-and-emergency-mode).

## Tips

- `loginctl list-sessions` shows every session, the login screen's included.
- Any key skips the animation of [the login banner](../../kdos/03-architecture/boot-and-init.md#the-login-banner).

## Troubleshooting

**`tty1` shows a text login instead of the login screen.** SDDM or its account is missing, or SDDM
stopped three times within a minute. The logs say which:

```bash
sudo grep kdos-dm /var/log/messages
sudo tail -n 40 /var/log/sddm.log
```

Log in and out there to try SDDM again.

**The screen stays black after the splash, and `tty2` answers.** SDDM runs, but its screen does not
draw. Read `/var/log/sddm.log`. The previous boot's is `sddm.log.old`.

**The login screen comes back after the password.** The desktop ended as it started. Read
`~/.local/share/sddm/wayland-session.log`, and see
[Session and environment](session-and-environment.md#troubleshooting).

**The machine still logs in by itself.** Another file sets it. Find it:

```bash
grep -rn -A3 Autologin /etc/sddm.conf.d /etc/sddm.conf
```

**The wallet asks for a password after an autologin.** It opens with the password you type at the
login screen, and you typed none. Log in with a password, or give the wallet an empty one in
KWalletManager.

## Known gaps

- [The login screen runs on a Wayland greeter upstream calls experimental](../../kdos/06-reference/known-gaps.md#the-login-screen-runs-on-a-wayland-greeter-upstream-calls-experimental)
- [A login that typed no password leaves the wallet locked](../../kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)
- [A greeter that keeps failing is not seen by `kdos-dm`](../../kdos/06-reference/known-gaps.md#a-greeter-that-keeps-failing-is-not-seen-by-kdos-dm)
- [Without automatic login, a desktop that breaks only after a login is not rolled back](../../kdos/06-reference/known-gaps.md#without-automatic-login-a-desktop-that-breaks-only-after-a-login-is-not-rolled-back)

## See also

- [The display manager](../../kdos/03-architecture/boot-and-init.md#the-display-manager): how SDDM is started
- [The session](../../kdos/03-architecture/session.md): from the login screen to the desktop
- [Screen lock](screen-lock.md), [sudo, PAM and polkit](sudo-pam-polkit.md), [Desktop troubleshooting](desktop-troubleshooting.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 413.* Previous: [412. sudo, PAM and polkit](sudo-pam-polkit.md) · [Contents](../README.md) · Next: [414. Screen lock](screen-lock.md)
