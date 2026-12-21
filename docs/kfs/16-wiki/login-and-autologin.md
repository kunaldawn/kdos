# Login and autologin

You reach the desktop through [SDDM]{.idx}, the display manager. A display manager is the program
that shows the login screen (its *[greeter](../../kdos/06-reference/glossary.md#greeter)*) and
starts your session once you have logged in. The greeter runs on its own copy of
[KWin](../../kdos/06-reference/glossary.md#kwin), the program that draws the windows, on the first
console, `tty1`. A console is one of the full-screen terminals the kernel provides. They are named
`tty1`, `tty2` and so on, and you switch between them from the keyboard.

Read this page if you want the machine to log in by itself, if you want it to stop doing so, or if
your login does not reach the desktop. It covers:

- which programs make up the login;
- the files that decide whether the machine shows the greeter or logs somebody in by itself;
- how to turn [autologin]{.idx} on and off;
- the recovery console on `tty2` and the serial console;
- what to do when a login does not reach the desktop.

What happens after the login is on [Session and environment](session-and-environment.md).

## Installation

You do not install anything to get a login. Every image has the login path, and nothing on it is
optional.

Three terms come up throughout the page. PAM (Pluggable Authentication Modules) is the library
that login programs call to check who you are and to set up your session. A PAM *stack* is the
list of modules PAM runs, in order, for one such program. A *uid* is the number the system knows an
account by.

The table lists each piece of the login path, where it comes from and what it does.

| Piece | From | What it does |
|---|---|---|
| `/usr/local/sbin/kdos-dm` | the base filesystem | `/etc/inittab` starts it on `tty1`. It makes the greeter account's home, takes the locale from `/etc/locale.conf` and runs `sddm`. When SDDM is missing or exits three times within a minute, it puts a password prompt on `tty1` instead, never an autologin |
| `sddm`, `sddm-helper`, `sddm-greeter-qt6` | [sddm](#port-sddm) | The display manager, the helper that opens each PAM session, and the greeter. The greeter runs as the `sddm` account (uid 64) on `kwin_wayland` |
| The KDOS greeter theme | [kdos-sddm-theme](#port-kdos-sddm-theme) | The theme `kdos`, matched to the splash and the lock screen |
| The Login Screen page | [sddm-kcm](#port-sddm-kcm) | System Settings → **Login Screen (SDDM)**, where you set the theme, autologin and the session's defaults |
| PAM's `system-login` stack and `/bin/login` | [pam](#port-pam), [util-linux-login](#port-util-linux-login) | Every login is a PAM login. `pam_turnstile` makes the runtime directory (`/run/user/<uid>`, where a user's running programs keep their temporary files) and starts the user's services, and `pam_elogind` registers the session |
| `pam_kwallet5` | [kwallet-pam](#port-kwallet-pam) | Opens the user's wallet with the password typed at the greeter |
| `kdos-getty` | [kdos-tools](#port-kdos-tools) | Wraps `agetty`, the program that shows the login prompt, on `tty2`. It loads the console font and palette, then hands over |
| [plasma-setup](#port-plasma-setup) | | The first-boot wizard of an OEM install, which logs in as its own account to make the first real one. An OEM install is one that makes no account, so that the first person to start the machine sets it up |

The live medium logs the `kdos` account in by itself. An installed machine shows the greeter
unless the install asked for autologin.

## Configuration

### /etc/inittab

`/etc/inittab` is the file that tells `init`, the first program the system runs, which programs to
start. These are its two console lines. The first starts the display manager on `tty1`, and the
second puts a login prompt on `tty2`:

<!-- kfs:include fs/etc/inittab lines=24-53 pin=beed372541c6 -->

`init` starts `kdos-dm` only once [`rcS`](../../kdos/06-reference/glossary.md#rcs), the script
that brings the system up, has returned. The boot
[splash](../../kdos/06-reference/glossary.md#splash) stops drawing synchronously at the end of
`rcS` and leaves its settled frame on screen. The greeter's compositor, its copy of KWin, then
replaces that frame with its first one, so the compositor never races the boot splash for the
display.

SDDM's log is `/var/log/sddm.log`, one boot per file. The previous boot's log is in
`/var/log/sddm.log.old`.

### /etc/sddm.conf.d/

This directory holds SDDM's settings. SDDM reads `/usr/lib/sddm/sddm.conf.d/` first, then this
directory in name order, then `/etc/sddm.conf`. When a key appears more than once, its last value
wins.

`00-kdos.conf` is KDOS's own file. It sets:

- a Wayland greeter;
- the KDOS session wrapper and no X sessions (see
  [Session and environment](session-and-environment.md#how-sddm-starts-the-session));
- the accounts from uid 1000 up;
- the theme.

This part comes from `fs/etc/sddm.conf.d/00-kdos.conf`:

<!-- kfs:include fs/etc/sddm.conf.d/00-kdos.conf lines=76-89 pin=8cac08410de7 -->

[`kde_settings.conf`]{.idx term="/etc/sddm.conf.d/kde_settings.conf"} is the one home of
`[Autologin]`, the group of keys that decides whether somebody is logged in automatically. The
installer writes this file, and so does the Login Screen page of System Settings. It overrides
`00-kdos.conf`. The image ships the live medium's copy, from
`fs/etc/sddm.conf.d/kde_settings.conf`:

<!-- kfs:include fs/etc/sddm.conf.d/kde_settings.conf -->

`Relogin=true` logs the account in again when its session ends. Switch User still shows a greeter,
on a free virtual terminal (another name for a console), through [sddm](#port-sddm)'s
`sddm-switch-user-greeter.patch`.

An install replaces the file. What it writes depends on the machine:

- on a single-account machine with an encrypted root that asked for autologin, the file has the
  new account's `[Autologin]` and `Relogin=false`;
- everywhere else, the file has no `[Autologin]` group, so the machine shows the greeter.

### The PAM stacks

The PAM stacks decide what each kind of login checks and what it sets up. `sddm` installs three
stacks of its own, from `ports/core/auth/sddm/build.sh`:

<!-- kfs:include ports/core/auth/sddm/build.sh lines=40-74 pin=048145511062 -->

Each stack serves one kind of login:

- `sddm` is a password login.
- `sddm-autologin` is a login with no password. It is refused for any uid under 1000 except the
  OEM wizard's `plasma-setup`.
- `sddm-greeter` is the greeter's own session. `pam_turnstile` is `required` there because the
  greeter's KWin will not start without a runtime directory.

Both user stacks include `system-login`, from `ports/core/auth/pam/build.sh`. `/bin/login` on the
consoles uses it as well:

<!-- kfs:include ports/core/auth/pam/build.sh lines=65-74 pin=4157cc080085 -->

**An autologin can start locked.** `XDG_CONFIG_DIRS` is the list of directories where programs
look for system-wide settings. `sddm-autologin` puts `/etc/kdos/autologin-xdg` first in
`XDG_CONFIG_DIRS` for an automatic login and for nothing else, ahead of `/etc/xdg`; the live and
virtual-machine overlays the session adds go in front of it. The image ships no such directory.

The installer makes the directory on the encrypted single-account machine that asked for
autologin. It puts a `kscreenlockerrc` of `[Daemon] LockOnStart=true` there, so the session comes
up behind the lock screen and the disk passphrase alone does not open the desktop. Answering the
installer's "no password after the disk passphrase" leaves the directory out.

### Other files

A few more files and directories take part in the login:

| File | Holds |
|---|---|
| `/var/lib/sddm/` | The greeter account's home: the last user and session, the greeter's output settings, and its look in the machine's accent (`.config/kdeglobals`, `plasmarc`, `kcminputrc` and `kdos-background.png`). The image ships it with the default accent's look. `kdos-dm` makes it at every start when it is missing |
| `/etc/locale.conf` | The language the greeter speaks; see [Locale and console](locale-and-console.md) |
| `/etc/kdos/xkb.conf` | The greeter's keyboard layout, read by its KWin through locale1 |
| `/var/lib/AccountsService/icons/<user>` | An account's picture on the greeter, set on the Users page |
| `/etc/plasma-setup-done` | Present on every machine whose install made an account. When it is absent, setup is pending and every boot arms the first-boot wizard again, since the wizard removes its autologin file as it starts |

## Usage

### Turning autologin on or off

Autologin logs an account in when the machine starts, with no greeter and no password. To change
it in System Settings:

1. Open System Settings → **Login Screen (SDDM)** → **Behavior**.
2. To turn autologin on, tick **Automatically log in**, then pick the account and
   **Plasma (Wayland)** as the session. To turn it off, untick it. Leave **Log in again
   immediately after logging off** unticked on a machine somebody leaves.
3. Press **Apply**. The page asks for an administrator's password and writes
   `/etc/sddm.conf.d/kde_settings.conf`. The change applies at the next boot, or the next time
   SDDM starts.

You can make the same change from a shell. Edit `/etc/sddm.conf.d/kde_settings.conf` as root. An
`[Autologin]` group with `User=<account>` and `Session=plasma` logs that account in. A file with
no such group shows the greeter.

### Choosing autologin when installing

The installer offers autologin only on a single-account install with an encrypted root. There the
disk passphrase stands in front of the desktop. See
[6. Accounts](../../kdos/02-user-guide/installation.md#6-accounts) in the installation guide.

### Logging in on the recovery console

`tty2` is a plain login prompt with no autologin. It is kept as the way in when the desktop on
`tty1` does not come up.

1. Press `Ctrl+Alt+F2` from the desktop or the greeter, or `Alt+F2` at a text console.
2. Log in as your own account, or as `root` if root has a password.
3. Go back to the desktop with `Ctrl+Alt+F1`.

A login on `tty2` starts no desktop. It is a session of
[elogind](../../kdos/06-reference/glossary.md#elogind), the service that keeps track of who is
logged in, like any other. It therefore starts the user's services when they are not already
running, and it reaches a running desktop session's bus (see
[Session and environment](session-and-environment.md#reaching-a-running-session-from-tty2-or-ssh)).

### Logging in on the serial console

A serial console lets you log in from another computer over a serial cable.

1. Connect to the machine's first serial port, `ttyS0`. The `S0` line gives `agetty` the rates
   115200, 38400 and 9600.
2. On the live medium you get a root shell with no password. On an installed system you get a
   login prompt, because the installer removes `--autologin root` from the installed copy of
   `inittab`.

`serial-getty` sleeps instead of starting `agetty` when no UART (the serial port's hardware)
answers at `ttyS0`. A machine without a serial port therefore does not respawn a failing getty.

### Adding an account that can log in

System Settings → **Users** adds an account and sets its password, its picture and whether it is
an administrator. It does this through AccountsService.

From a shell, use shadow's tools, as [Users and groups](users-and-groups.md) shows. The first
command creates the account `alice` with a home directory, the listed groups and `/bin/bash` as
its shell. The second sets its password. Both need `sudo` because only root may change accounts:

```bash
sudo useradd -m -G wheel,audio,video,render,input -s /bin/bash alice
sudo passwd alice
```

The greeter offers the account at once, because SDDM lists every account from uid 1000 to 60000.

### Single-user mode

Single-user mode is for repairing a machine. In it, `init` runs `sulogin` on the console, which
opens a root shell, and starts no other login prompt and no desktop.

On an installed system, boot the menu's `KDOS <version> (single user)` entry, or run
`sudo telinit S` on a running machine. The live medium's menu has no single-user entry.

`sulogin` asks for root's password. On an installed system root's password is locked unless one
was set in the installer, and `sulogin` gives no shell to a locked root. Set a password first with
`sudo passwd root`. The rules are in
[Single-user and emergency mode](../../kdos/03-architecture/boot-and-init.md#single-user-and-emergency-mode).

## Tips

- `sudo kdos doctor` reports, in its Security section, whether the `kdos` account still has the
  shipped password `kdos`. The section appears only when `/etc/shadow` is readable, so run it with
  `sudo`.
- `loginctl list-sessions` lists every session elogind knows, the greeter's included, and shows
  which one is active.
- `who`, `w` and `last` read the records `utmpd` and `wtmpd` keep.
- The login banner on a console is `kdos-banner`, run from `/etc/bash.bashrc`. Setting
  `KDOS_NO_ANIM=1` prints it without animation. See
  [The login banner](../../kdos/03-architecture/boot-and-init.md#the-login-banner).

## Troubleshooting

**`tty1` shows a text password prompt instead of the greeter.** `kdos-dm` fell back to the prompt
for one of three reasons: SDDM is not executable, there is no `sddm` account, or SDDM exited three
times within a minute. Log in there or on `tty2` and read why. The first command shows what
`kdos-dm` wrote to the system log, and the second shows the last 40 lines of SDDM's own log:

```bash
sudo grep kdos-dm /var/log/messages
sudo tail -40 /var/log/sddm.log
```

Logging out of the prompt starts `kdos-dm` again, which tries SDDM at once, unless three of its
exits are still inside the minute. Then the prompt comes back until the minute has passed.

**The screen stays black after the splash, and `tty2` answers.** SDDM is running and its greeter
is not drawing. SDDM restarts a failing greeter itself, which `kdos-dm` cannot see. Read
`/var/log/sddm.log` for the greeter's errors. A greeter's KWin with no runtime directory, or one
refused the display, says so there. `loginctl list-sessions` should show a session of the `sddm`
user on `seat0`.

**The greeter comes back after the password.** The password was accepted and the session did not
start. The reason is in `~/.local/share/sddm/wayland-session.log`; see
[Session and environment](session-and-environment.md#troubleshooting).

**The machine logs in by itself although autologin was turned off.** Another file in
`/etc/sddm.conf.d/` or `/etc/sddm.conf` carries an `[Autologin]` group, and a later one wins. This
command searches those files and prints each match with the three lines after it:
`grep -rn -A3 Autologin /etc/sddm.conf.d /etc/sddm.conf`.

**The wallet asks for a password after an autologin.** The wallet is KDE's store for saved
passwords. `pam_kwallet5` opens the wallet with the password typed at the greeter, and an
autologin types none. Give the wallet an empty password in KWalletManager, or log in with a
password.

## Known gaps

- [The login screen runs on a Wayland greeter upstream calls experimental](../../kdos/06-reference/known-gaps.md#the-login-screen-runs-on-a-wayland-greeter-upstream-calls-experimental)
- [A login that typed no password leaves the wallet locked](../../kdos/06-reference/known-gaps.md#a-login-that-typed-no-password-leaves-the-wallet-locked)
- [A greeter that keeps failing is not seen by `kdos-dm`](../../kdos/06-reference/known-gaps.md#a-greeter-that-keeps-failing-is-not-seen-by-kdos-dm)
- [Without automatic login, a desktop that breaks only after a login is not rolled back](../../kdos/06-reference/known-gaps.md#without-automatic-login-a-desktop-that-breaks-only-after-a-login-is-not-rolled-back)

## See also

- [The session](../../kdos/03-architecture/session.md): what happens from the greeter to the desktop
- [The console](../../kdos/03-architecture/boot-and-init.md#the-console): `tty2` and the text consoles
- [Session and environment](session-and-environment.md), [Screen lock](screen-lock.md),
  [Users and groups](users-and-groups.md), [sudo, PAM and polkit](sudo-pam-polkit.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 409.* Previous: [408. sudo, PAM and polkit](sudo-pam-polkit.md) · [Contents](../README.md) · Next: [410. Screen lock](screen-lock.md)
