# Users and groups

This page adds, changes and removes accounts. System Settings → **Users** does most of it in a window.
What `wheel` and the hardware groups grant is in
[Administration](../../kdos/02-user-guide/administration.md#users-and-groups).

## Installation

Everything is on the image. [shadow](#port-shadow) provides [`useradd`]{.idx}, `usermod`, `userdel`,
`gpasswd`, [`passwd`]{.idx}, [`chsh`]{.idx} and `su`. [plasma-desktop](#port-plasma-desktop) and
[accountsservice](#port-accountsservice) provide the Users page.

On the live medium the desktop account is [`kdos`]{.idx term="kdos (account)"}, and its password and
`root`'s are both `kdos`. The installer gives the account your name and
[password]{.idx}, and locks `root` unless you ask it not to.

## Configuration

The commands below write these files for you:

| File | Holds |
|---|---|
| [`/etc/passwd`]{.idx} | One line for each account. The ones with `/sbin/nologin` belong to services |
| [`/etc/group`]{.idx} | The groups, and who is in each |
| [`/etc/shadow`]{.idx} | The password hashes (SHA-512), readable by root alone. `!` means that no password opens the account |
| [`/etc/subuid`]{.idx}, [`/etc/subgid`]{.idx} | The range of ids each account's [boxes](../17-appendices/glossary.md#box) and containers use |
| [`/etc/shells`]{.idx} | The login shells `chsh` accepts |
| `/etc/default/useradd` | `GROUPS=audio`, which every new account joins. Sound breaks up under load without it |
| `/etc/login.defs` | Ids start at 1000, and a new home is private (mode 0700) |
| `/etc/skel` | What is copied into a new home |

## Usage

### Changing a password

```bash
passwd                  # your own
sudo passwd alice       # someone else's
```

**Change the live password first.** It is the same on every copy of KDOS. `sudo kdos doctor` warns
while the account `kdos` still has it.

### Adding a desktop user

1. Make the account. Leave `wheel` out for a person who does not administer the machine:

   ```bash
   sudo useradd -m -s /bin/bash \
       -G wheel,users,audio,video,render,input,kvm,cdrom,dialout,lpadmin,tty alice
   sudo passwd alice
   ```

   Keep `audio` in the list, because `-G` replaces the default one. The desktop itself needs no group.

2. Check that the account has its range of ids. Both files must name it:

   ```bash
   grep alice /etc/subuid /etc/subgid
   ```

3. Make the folders that `/etc/skel` does not carry. The mail, calendar and address book programs need
   theirs:

   ```bash
   sudo -u alice mkdir -p /home/alice/{Desktop,Downloads,Documents,Music,Videos,Public,Templates,Projects} \
       /home/alice/{Mail,Pictures/Screenshots,.local/bin,.local/share/applications} \
       /home/alice/.local/share/{calendars,addressbooks}/personal
   ```

4. Log in. The login screen lists the account at once.

An account made on the Users page is in `audio` only, and in `wheel` if you chose **Administrator**.
Add the hardware groups afterwards.

### Adding an account to a group

```bash
sudo usermod -aG dialout alice       # add
sudo gpasswd -d alice wheel          # take out
```

**Do not forget `-a`.** Without it, `-G` takes the account out of every other group. The change applies
from the account's next login.

### Choosing the account the machine logs in by itself

See [Turning autologin on or off](login-and-autologin.md#turning-autologin-on-or-off).

### Locking and removing an account

```bash
sudo usermod -L alice       # no password opens it
sudo usermod -U alice       # unlock it
```

To remove an account, end its programs first. **`-r` deletes its home directory:**

```bash
sudo loginctl terminate-user alice
sudo pkill -u alice
sudo userdel -r alice
```

If the machine logs that account in by itself, turn that off before you remove it.

### The root account

`root` can stay locked while somebody is in `wheel`, because `sudo` asks for that person's own
password. **With `root` locked and nobody in `wheel`, no one can administer the machine.**

```bash
sudo passwd root            # give root a password
sudo passwd -l root         # lock it, as the installer does
```

[Single-user mode](init-and-runlevels.md#single-user-mode) needs root's password, so set one if you
want that way in.

### Changing a login shell

```bash
sudo kdos update install fish        # or zsh
chsh -s /usr/bin/fish
```

It applies at the next login. The shell must be installed and listed in `/etc/shells`, which already
names bash, [zsh](#port-zsh) and [fish](#port-fish). With bash and zsh the desktop also reads the
shell's own login files. With any other shell it reads `/etc/profile` and `~/.profile`.

### On the live medium

Accounts and homes are in memory there, and start again from the image at every boot.
[Persistence](live-persistence.md) keeps them.

## Tips

- `newgrp dialout` starts a shell with a group you have just joined, with no new login.
- The ranges in `/etc/subuid` and `/etc/subgid` must not overlap, or two accounts' containers share
  ids.

## Troubleshooting

**Boxed applications do not start for one account.** `kdos doctor`, run as that account, says
`no /etc/subuid entry`. Find the highest range in either file (first id plus count) and start the new
one past it. The range below is free only if `kdos` and `root` are the only names in both files:

```bash
cat /etc/subuid /etc/subgid
sudo usermod --add-subuids 265536-331071 --add-subgids 265536-331071 alice
```

**A new account's desktop does not start, or programs complain about `XDG_RUNTIME_DIR`.** Its runtime
directory is missing. Check the service that makes it:

```bash
ls -ld /run/user/$(id -u alice)
service status turnstiled
```

**`userdel` says `user alice is currently used by process <pid>`**, and exits 8. Nothing was removed.
End the account's programs as above and try again.

**A device answers `Permission denied`.** Join the group that owns it; see
[udev and device groups](udev-and-device-groups.md).

**The lock screen refuses the right password.** See [Screen lock](screen-lock.md#troubleshooting).

**`sudo` says the account is not in the sudoers file.** It is not in `wheel`; see
[sudo, PAM and polkit](sudo-pam-polkit.md).

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): the live medium's published password, and
  `wheel` being effectively root

## See also

- [6. Accounts](../../kdos/02-user-guide/installation.md#6-accounts): what the installer asks
- [System accounts](../../kdos/03-architecture/security-model.md#system-accounts): the services' accounts
- [Login and autologin](login-and-autologin.md), [sudo, PAM and polkit](sudo-pam-polkit.md), [Screen lock](screen-lock.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 400.* Previous: [399. Locale and console](locale-and-console.md) · [Contents](../README.md) · Next: [401. Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md)
