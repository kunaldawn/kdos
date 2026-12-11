# Users and groups

This page is about the accounts on a KDOS machine. Read it when you want to change a password, add
a second person to the machine, let an account use a piece of hardware, or remove an account.

It covers:

- the account that ships with KDOS;
- how to add, change and remove other accounts;
- which groups an account needs for the hardware;
- which account the machine logs in by itself.

A group is a named set of accounts. A device or a file can be opened to every account in a group.

This page shows the steps. What the [wheel]{.idx} group grants, and why each hardware group
exists, is in the KDOS book's
[Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups) section, which
this page does not repeat.

## Installation

Nothing here needs installing: every tool on this page is part of the shipped system. The table
shows which [port](../17-appendices/glossary.md#port) each one comes from.

| What | Port |
|---|---|
| [`useradd`]{.idx}, `usermod`, `userdel`, `groupadd`, `gpasswd`, [`passwd`]{.idx}, [`chsh`]{.idx}, `su`, `newuidmap`, `newgidmap` | [shadow](#port-shadow) |
| `agetty`, which runs the login prompt on each console | [util-linux](#port-util-linux) |
| [`login`]{.idx}, built against PAM | [util-linux-login](#port-util-linux-login) |
| The **Users** page of System Settings, and the account pictures on the greeter | [plasma-desktop](#port-plasma-desktop), [accountsservice](#port-accountsservice) |
| The automatic login, on the **Login Screen (SDDM)** page | [sddm-kcm](#port-sddm-kcm) |
| `unix_chkpwd`, the [lock screen]{.idx}'s [password]{.idx} check for a process that is not root | [pam](#port-pam) |

PAM (Pluggable Authentication Modules) is the library a program calls to check who is logging in.
Every login goes through PAM: the [greeter](../../kdos/06-reference/glossary.md#greeter)'s, the
consoles' and the lock screen's. See [sudo, PAM and polkit](sudo-pam-polkit.md). The shadow
port's tools do not use it: shadow is built without PAM, so `su` and `passwd` read
[`/etc/shadow`]{.idx} themselves; the port's page says why.

The account files themselves are not from a port. [`/etc/passwd`]{.idx}, [`/etc/group`]{.idx},
`/etc/shadow`, [`/etc/subuid`]{.idx}, [`/etc/subgid`]{.idx} and `/etc/skel` come from the tree's
`fs/` overlay, the directory of files the build copies into the system as they are. A service
account is an account a background program runs as, which nobody logs in to. Ports that need a
service account add it from their `postinstall.sh`
([System accounts](../../kdos/03-architecture/security-model.md#system-accounts)).

Each account also has a runtime directory, `/run/user/<uid>`, where `<uid>` is the account's
numeric id. It is made by [turnstile](../../kdos/06-reference/glossary.md#turnstile)'s PAM module
at the account's first login and removed after its last; see
[Session and environment](session-and-environment.md#the-per-user-services).

The live [medium](../../kdos/06-reference/glossary.md#medium) is the USB stick or disc image KDOS
boots from. On the live medium the desktop account is [`kdos`]{.idx term="kdos (account)"} with
the password `kdos`, and `root` has the same password. The installer asks for the account's name
and password, renames `kdos` to the name given, and locks `root` unless told otherwise; see
[6. Accounts](../../kdos/02-user-guide/installation.md#6-accounts).

## Configuration

The accounts are kept in a handful of plain text files under `/etc`. You rarely edit them by hand,
because the commands under [Usage](#usage) write them for you. This section says what each file
holds, so that you can read one when something looks wrong.

**`/etc/passwd`**, from `fs/etc/passwd`, has one line for each account. Every account but `root`
and `kdos` is a service account with `/sbin/nologin` as its shell, a program that refuses the
login:

<!-- kfs:include fs/etc/passwd -->

**`/etc/group`**, from `fs/etc/group`, has one line for each group. The last field lists the
members; `kdos` is in `wheel` and the hardware groups. `sambashare` (gid 65, the group's numeric
id) is the group whose members may publish a folder as a share; see
[File sharing](file-sharing.md):

<!-- kfs:include fs/etc/group -->

**`/etc/shadow`**, from `fs/etc/shadow`, holds the password hashes. A hash is a scrambled form of
a password that can be checked against what you type but cannot be turned back into the password.
The file holds the live password of `root` and `kdos`, and `!` (no password, no login) for every
service account. Git cannot record its mode (its permission bits), so the build sets it to 600,
which lets only `root` read and write it; see
[The mode of `/etc/shadow`](../../kdos/03-architecture/security-model.md#the-mode-of-etcshadow).

**`/etc/subuid`** and **`/etc/subgid`**, from `fs/etc/subuid` and `fs/etc/subgid`, give each
account a range of user and group ids for rootless containers, which every boxed application runs
in. A rootless container is an isolated set of programs that an ordinary account starts without
administrator rights, and the ids in the range are the ones the programs inside it run under.
They are called subordinate ids. The two files are the same:

<!-- kfs:include fs/etc/subuid -->

**[`/etc/shells`]{.idx}**, from `fs/etc/shells`, lists the shells `chsh` accepts:

<!-- kfs:include fs/etc/shells -->

**`/etc/login.defs`** is shadow's own file. It sets several things:

- The id ranges `useradd` picks from (ordinary ids from 1000, subordinate ids from 100000).
- The hash `passwd` writes: its `ENCRYPT_METHOD` line is commented out, so passwords are hashed
  with SHA-512, shadow's default.
- Mailboxes. The port comments out its `MAIL_DIR` line, so no account keeps a mailbox.
- The mode of a new home. It sets `HOME_MODE 0700`, so the home `useradd -m` creates is readable
  by its owner alone, as the installer makes the first account's; `UMASK` stays `022`.

See the [shadow](#port-shadow) page.

**`/etc/default/useradd`**, from `fs/etc/default/useradd`, holds the defaults `useradd` gives a
new account. It sets two:

- `GROUPS=audio`, so every ordinary account joins the group that carries PipeWire's real-time
  limits ([Audio](audio.md)). This holds whichever tool makes the account: System Settings' Users
  page through AccountsService, Plasma Setup, or `useradd` by hand.
- `CREATE_MAIL_SPOOL=no`.

`useradd -G` replaces the `GROUPS=` list rather than adding to it, so a list given by hand names
`audio` again, and a system account (`useradd -r`) never gets it. AccountsService is patched to
add an administrator's `wheel` after `useradd` for the same reason (see
[accountsservice](#port-accountsservice)). Every other key keeps `useradd`'s compiled default, and
`useradd -D` prints them all:

<!-- kfs:include fs/etc/default/useradd -->

**`/etc/skel`**, from `fs/etc/skel`, is copied into each new home by `useradd -m`. It holds the
shell profiles, the pinned applications and the terminal programs' starting configuration.
Plasma's own settings are not there: a new account reads the KDOS defaults in
`/usr/share/kdos/xdg` until it changes something.

**`/etc/sddm.conf.d/kde_settings.conf`** names the account the machine logs in by itself, if any;
see [Login and autologin](login-and-autologin.md#etcsddmconfd).

## Usage

Most commands in this section change an account file that only `root` may write, so they start
with `sudo`, which runs one command as the administrator. The examples use an account named
`alice`; put your own account's name in its place.

### Changing a password

1. To change your own, run `passwd`.
2. To change another account's, as an administrator, run `sudo passwd <user>`.

Change the live password before anything else, because it is the same on every copy of the live
medium. `sudo kdos doctor` warns while the `kdos` account still has it.

### Adding a desktop user

1. Create the account with a home, the desktop's groups and bash. In the command below, `-m` makes
   the home directory, `-s` sets the login shell and `-G` lists the groups to join. For an
   administrator, as the shipped account is:

   ```bash
   sudo useradd -m -s /bin/bash \
       -G wheel,users,audio,video,render,input,kvm,cdrom,dialout,lpadmin,tty alice
   ```

   For an account that runs the desktop but does not administer the machine, leave `wheel` out of
   the list.

   No group is needed for the desktop itself.
   [elogind](../../kdos/06-reference/glossary.md#elogind) hands the display and the input devices
   to whoever's session is active, and polkit, the service that decides who may carry out an
   administrative action, lets that person suspend, power off and mount removable media.

   You can also make the account in the desktop. System Settings → **Users** → **Add New** makes
   an account in `audio` alone, plus `wheel` for the account type **Administrator**; add the
   hardware groups to it afterwards with `sudo usermod -a -G <groups> alice`.

2. Give it a password:

   ```bash
   sudo passwd alice
   ```

3. Check that `useradd` gave it a range of subordinate ids, which boxed applications need. The
   command prints every line that names `alice` in the two files:

   ```bash
   grep alice /etc/subuid /etc/subgid
   ```

   The first account added after `kdos` gets `alice:265536:65536` in both, the range after
   `root`'s. If either file has no line for it, see [Troubleshooting](#troubleshooting).

4. Make the empty directories the desktop's programs expect. `useradd -m` copies `/etc/skel`,
   which carries only `Desktop` of these; the image build makes the rest in the `kdos` home alone.
   The mail programs need `~/Mail`, and the calendar and address book need their stores under
   `~/.local/share`; none of them creates its directory. `sudo -u alice` runs `mkdir` as the new
   account, so the directories belong to it:

   ```bash
   sudo -u alice mkdir -p /home/alice/{Desktop,Downloads,Documents,Music,Videos,Public,Templates,Projects} \
       /home/alice/{Mail,Pictures/Screenshots,.local/bin,.local/share/applications} \
       /home/alice/.local/share/{calendars,addressbooks}/personal
   ```

5. Log in as the account at the greeter, which lists it at once. Its runtime directory and
   services start with that first login.

### Adding an account to a group

Add an account to a group when it needs what the group grants, such as a device the group owns.
This example adds `alice` to `dialout`:

```bash
sudo usermod -aG dialout alice
```

`-a` adds to the account's groups; without it, `-G` replaces them. The change applies from the
account's next login: `id alice` shows it at once, while `id` in a session started before it does
not.

To take an account out of a group, use `gpasswd -d`. This example takes `alice` out of `wheel`,
to stop it administering the machine:

```bash
sudo gpasswd -d alice wheel
```

### Choosing the account the machine logs in by itself

The machine can log one account in at boot without asking for a password. Set it in System
Settings → **Login Screen (SDDM)** → **Behavior** → **Automatically log in**, with the account and
**Plasma (Wayland)**; see
[Turning autologin on or off](login-and-autologin.md#turning-autologin-on-or-off).

### Locking and removing an account

Locking keeps an account and its files but stops anyone logging in to it with a password. Removing
deletes the account.

1. Lock it, so no password opens it, with the first command. The second unlocks it again:

   ```bash
   sudo usermod -L alice
   sudo usermod -U alice
   ```

2. Remove it with its home directory. If the automatic login names it, turn that off first.
   System Settings → **Users** → **Delete User** does the same, and asks whether to keep the
   files.

   End its processes before `userdel`. Its
   [user services](../../kdos/06-reference/glossary.md#user-service), `ssh-agent` among them, run
   until its last logout, and `userdel` refuses an account with a running process (`user alice is
   currently used by process <pid>`, exit 8). `pkill -u alice` tells every process of the account
   to end, and `userdel -r` removes the account and its home:

   ```bash
   sudo pkill -u alice
   sudo userdel -r alice
   ```

3. Check that no subordinate id range is left for it with `grep alice /etc/subuid /etc/subgid`.

### The root account

`root` is the administrator account. An account in `wheel` administers the machine through
`sudo` with its own password, so `root` itself can stay locked.

- Lock it: `sudo passwd -l root`. The installer does this by default.
- Give it a password: `sudo passwd root`.

Keep at least one account in `wheel` while `root` is locked, or nobody can administer the machine.

### Changing a login shell

The login shell is the program that reads your commands in a terminal. This installs fish and
changes your own to it:

```bash
sudo kdos update install fish
chsh -s /usr/bin/fish
```

The shell must be listed in `/etc/shells` and installed. bash is on the image; [zsh](#port-zsh)
and [fish](#port-fish) are ports that `/etc/shells` lists already.

The session wrapper, the script the greeter runs to start the desktop, makes sure your profile
reaches the desktop whichever shell you choose:

- For bash or zsh, it starts Plasma from a login shell of that shell, which reads that shell's own
  login files.
- For any other shell, fish among them, it reads `/etc/profile` and `~/.profile` itself.

A console or SSH login into fish reads `/etc/profile` through `/etc/fish/conf.d/kdos-profile.fish`,
which the fish package installs.

### On the live medium

Every change on this page is to `/etc` or `/home`, and on the live medium both are in RAM and start
again from the image at every boot. A persistence store keeps them
([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

## Tips

- `tty2`, the second text console, is a plain login prompt for any account, whatever the automatic
  login says. It is the way in when the desktop account's session will not start. `Ctrl+Alt+F2`
  reaches it from the desktop.
- `newgrp dialout` starts a shell with a group just added, without logging out.
- The ranges in `/etc/subuid` and `/etc/subgid` must not overlap, or two accounts' containers
  would share ids. Each line is the account, the first id and the number of ids; the shipped
  ranges are in the file shown under [Configuration](#configuration).

## Troubleshooting

Each entry starts with what you see, then gives the cause and what to run.

**A new account's desktop does not start, or its programs complain about `XDG_RUNTIME_DIR`.** Its
runtime directory is missing, which means turnstile did not run for its login. The first command
shows whether the directory exists, and the second whether the `turnstiled` service is running:

```bash
ls -ld /run/user/$(id -u alice)
service status turnstiled
```

**Boxed applications do not start for one account.** `kdos doctor`, run as that account, warns
`no /etc/subuid entry` in its Containers section. Give the account a range that overlaps no other
line of `/etc/subuid` or `/etc/subgid`:

1. Read both files with the `cat` command below.
2. Find the highest range in either, and work out its end (first id plus count).
3. Start the new range past that end. With only the shipped lines, that is 265536.

```bash
cat /etc/subuid /etc/subgid
sudo usermod --add-subuids 265536-331071 --add-subgids 265536-331071 alice
```

**The lock screen refuses the right password.** `unix_chkpwd` has lost its setuid bit, or the
account is locked; see [Screen lock](screen-lock.md#troubleshooting). The setuid bit is a file
permission that makes a program run as the file's owner, whoever starts it.

**A device answers `Permission denied`.** The account lacks the group that owns it. `ls -l` on
the device node, the file under `/dev` that stands for the device, shows the group. For serial
adapters, cameras and instruments, `kdos doctor`, run as that account, lists the nodes it cannot
open with their groups in its Hardware section. Add the group as
[above](#adding-an-account-to-a-group).

**`userdel` prints `user alice is currently used by process <pid>` and exits 8.** A process of the
account is still running, and `userdel` removes nothing. The process can be a user service of a
login that has not ended, a shell or a lingering account's container. A lingering account is one
whose services keep running while it is not logged in. End them and try again:

```bash
sudo pkill -u alice
sudo userdel -r alice
```

**`sudo` says the account is not in the sudoers file.** It is not in `wheel`; see
[sudo, PAM and polkit](sudo-pam-polkit.md).

**The greeter asks for a password on an installed machine.** That is the installed default. Set
the automatic login if the machine should log in by itself, as described under
[Choosing the account the machine logs in by itself](#choosing-the-account-the-machine-logs-in-by-itself).

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): the live medium's shared password, its automatic logins, and `wheel` being effectively root

## See also

- [Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups): what each group grants
- [System accounts](../../kdos/03-architecture/security-model.md#system-accounts): the service accounts and how ports add them
- [6. Accounts](../../kdos/02-user-guide/installation.md#6-accounts): what the installer asks and rewrites
- [sudo, PAM and polkit](sudo-pam-polkit.md): what `wheel` membership lets an account do
- [Login and autologin](login-and-autologin.md): the greeter and the automatic login
- [Screen lock](screen-lock.md): the lock screen and its PAM stack
- [Live persistence](live-persistence.md): keeping accounts on the live medium

<!-- book-nav -->
---

*Part XVI. System administration, chapter 395.* Previous: [394. Locale and console](locale-and-console.md) · [Contents](../README.md) · Next: [396. Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md)
