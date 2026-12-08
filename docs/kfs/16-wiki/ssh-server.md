# SSH server

An SSH server lets you log in to this machine from another computer and work in a terminal there,
or copy files across. KDOS ships the OpenSSH server, `sshd`, turned off. Two things keep it from
answering the network:

- a marker file that stops it starting at boot;
- the firewall, which drops connections to port 22, the port SSH uses.

This page shows how to turn both on together and describes the files involved. It also covers
logging in with keys instead of a [password]{.idx}, and what to check when a login is refused.

## Installation

You do not have to install anything: `41_system` installs [openssh](#port-openssh) on every image.
The package provides the server `sshd`, the client `ssh`, and the tools `scp`, `sftp`,
`ssh-keygen`, `ssh-agent` and `ssh-copy-id`. This is its `build.sh`, the script that builds it:

<!-- kfs:include ports/core/servers/openssh/build.sh lines=12-33 pin=fb4eaecaa0b1 -->

Two points about how it is built affect how you use it:

- It is built without `--with-pam`. PAM is a system of pluggable modules that a program can call
  to check a login. `sshd` runs no PAM module. It checks passwords itself, against `/etc/shadow`,
  the file that holds the accounts' password hashes.
- `--with-security-key-builtin` lets it take keys held on a FIDO security key, a small hardware
  token.

The service is called `sshd`. [`/etc/init.d/70_sshd.sh`]{.idx} starts it under the supervisor
([ksvc](../../kdos/06-reference/glossary.md#ksvc)), the program that watches a service and
restarts it if it exits. The table shows whether it starts at boot, and what else differs between
a live medium and an installed system:

| | Live medium | Installed system |
|:--|:--|:--|
| [`/etc/service.disabled/sshd`]{.idx} | Present: `sshd` does not start | Present unless the installer's [SSH]{.idx} server choice, or the answer file's `services` key, named `sshd` |
| Port 22 in the firewall | Closed | Closed, whatever the installer's choice |
| Passwords | `kdos` and `root` both have the password `kdos` | The ones given to the installer; root is locked unless one was set |
| Host keys | Made when `sshd` first starts in a session, and kept only in a [persistence]{.idx term="persistence store"} store | Made at the first start on the installed disk. The installer does not copy the live session's keys |

The live medium is the system as it runs when booted from the ISO, before anything is installed.
A host key is the key pair that identifies the server to the clients that connect to it. An answer
file holds the installer's answers for an unattended install; see
[Answer files](../../kdos/04-programs/kinstall.md#answer-files).

The live column is what a booted live medium does. The installed column is what the installer's
Configure step writes to the new disk; it has not yet been confirmed on a booted installed disk.

[mosh](#port-mosh) works over an SSH login. It is not in the base the ISO carries.
`sudo kdos update install mosh` adds it (see [Installing software](updating.md#installing-software)).

## Configuration

You do not have to edit any of these files to turn the server on; the steps are under
[Usage](#usage). This section describes each file so that you know what to edit, and what the
firewall command changes for you.

### /etc/ssh/sshd_config

This file holds the server's settings. It is upstream's file, the one the OpenSSH project ships,
as `make install` writes it; no file in the tree replaces it. Every option in it is commented out
at its default, with two exceptions: `AuthorizedKeysFile`, and the `sftp` subsystem, which
`make install` points at `/usr/lib/openssh/sftp-server`.

Among the defaults:

- password logins are accepted;
- root may log in only with a key (`PermitRootLogin prohibit-password`);
- X11 forwarding is off.

Every option is described in the manual page `sshd_config(5)`.

Keep a copy of this file if you edit it. `kpkgadd`, the command that installs a package file,
places every file a package ships, under `/etc` as everywhere else. Installing openssh again over
a root therefore puts upstream's `sshd_config` back over an edited one. `kpkg check openssh` lists
an edited file as a `config` line; see
[Checking an installed root](../../kdos/03-architecture/packaging.md#checking-an-installed-root).

### /etc/init.d/70_sshd.sh

This is the script that starts and stops the service. It comes from `fs/etc/init.d/`. On a start
it creates the run directory, makes any host key that is missing, and runs `sshd` in the
foreground under the supervisor:

<!-- kfs:include fs/etc/init.d/70_sshd.sh -->

### /etc/service.disabled/sshd

This is an empty marker file, `fs/etc/service.disabled/sshd` in the tree. While it exists,
[`rcS`](../../kdos/06-reference/glossary.md#rcs), the script that starts the services at boot,
skips `70_sshd.sh`. It is the one marker the image ships; see
[the service.disabled reference](../../kdos/06-reference/configuration.md#etcservicedisabledname).

### The firewall's ssh service

A daemon is a program that runs in the background. The daemon `kdos-powerd` treats `ssh` as both
a port and a daemon, so one switch opens the port and starts the server. The comment above the
code that does it, from `src/daemons/kdos-powerd/main.c`, gives the reason:

<!-- kfs:include src/daemons/kdos-powerd/main.c lines=485-493 pin=9d44e95d2ac3 -->

The rule it writes goes into [`/etc/nftables.d/50-kdos-services.nft`]{.idx}; see [Firewall](firewall.md).

### The privilege-separation account

`sshd` drops to the `sshd` account for the work it does before a login, with `/var/lib/sshd` as
its empty directory. The account has no rights of its own, so a fault in that code cannot act as
root. The account comes from `fs/etc/passwd`:

<!-- kfs:include fs/etc/passwd lines=4-4 pin=ed7f3a055b02 -->

### /etc/profile.d/50-ssh-agent.sh

An agent holds your unlocked keys so that `ssh` can use them. This file tells each login shell
where the agent is. The openssh `build.sh` (above) writes it. It exports `SSH_AUTH_SOCK` to
`$XDG_RUNTIME_DIR/ssh-agent.socket` once that socket exists, and starts nothing.

The agent itself is the `ssh-agent`
[user service](../../kdos/06-reference/glossary.md#user-service). It runs from the account's first
login to its last logout, and every login shares it; see
[the user's services](../../kdos/03-architecture/session.md#the-users-services):

<!-- kfs:include fs/etc/kdos/user-services/15_ssh-agent.sh -->

## Usage

### Turning the server on

Your account needs membership of `wheel`, the group of accounts allowed to administer the machine.

1. On the live medium, change both known passwords first. Anyone on the network who reaches
   port 22 can otherwise log in. The first command changes your own password and the second
   changes root's:

   ```bash
   passwd
   sudo passwd root
   ```

2. Open the port and start the server, in one step:

   ```bash
   kdos-power firewall ssh on
   ```

   or switch the `ssh` row on System Settings → **Firewall**. Either removes
   `/etc/service.disabled/sshd`, starts `sshd`, and opens TCP 22.

3. Check that the service runs and the port is open:

   ```bash
   service status sshd
   kdos-power firewall list
   ```

   `service status sshd` answers `[ OK ] sshd  (pid N)`, and the `ssh` row reads `on`.

4. From another machine, run `ssh kdos@<address>`. The first connection shows the host key's
   fingerprint, a short summary of the key. Before you answer `yes`, compare it with the
   fingerprint the KDOS machine itself prints for
   `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub`. That is a line of the form
   `256 SHA256:<hash> root@<hostname> (ED25519)`. If the two match, you are talking to the right
   machine.

The first start makes an RSA, an ECDSA, an Ed25519 and an ML-DSA-44/Ed25519 host key in
`/etc/ssh/`.

An installed system whose installer was asked for the SSH server starts `sshd` at boot and still
drops port 22, so step 2 is needed there too.

### Turning it off

```bash
kdos-power firewall ssh off
```

This closes the port, stops `sshd` and puts the marker back, so the server stays off at the next
boot. `sudo service stop sshd` alone stops it for this boot only.

### Logging in with a key

A key pair replaces the password: the private half stays on the client and the public half goes
on the server.

1. On the client, make a key if you have none:

   ```bash
   ssh-keygen -t ed25519
   ```

   or `ssh-keygen -t ed25519-sk` for one held on a security key; see
   [Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md).

2. Copy its public half to the KDOS machine:

   ```bash
   ssh-copy-id kdos@<address>
   ```

   It appends the key to `~/.ssh/authorized_keys` on the server.

3. Log in with `ssh kdos@<address>`; no password is asked. The server records the login in
   `/var/log/auth.log`, which only root can read (`sudo tail /var/log/auth.log`). The line reads
   `Accepted publickey for kdos from <address> port <n> ssh2: ED25519 SHA256:<hash>`.

### Refusing password logins

With password logins refused, only a key gets in. Do this only after a key login works, and from
a second connection kept open while you change it, so that a mistake does not lock you out.

1. As root, edit [`/etc/ssh/sshd_config`]{.idx} and set:

   ```text
   PasswordAuthentication no
   KbdInteractiveAuthentication no
   ```

2. Check the file for errors:

   ```bash
   sudo sshd -t
   ```

   No output means it is valid.

3. Restart the server so that it reads the file: `sudo service restart sshd`.

4. Keep a copy of the edited file. Installing openssh again replaces it with upstream's, which
   accepts passwords again.

### mosh

`mosh` needs the `ssh` service and its own service open in the firewall.

1. Open both services:

   ```bash
   kdos-power firewall ssh on
   kdos-power firewall mosh on
   ```

   `mosh` opens UDP 60000–61000.

2. From the client, run `mosh kdos@<address>`. It logs in over SSH, then starts `mosh-server` and
   continues over UDP.

## Tips

- `sudo kdos doctor` warns when the `kdos` account still has the shipped password. Run it before
  opening port 22 on an installed machine whose answer file set no password.
- A login shell reached over SSH finds the desktop's session bus, the channel desktop programs
  use to talk to each other, when the desktop is running. The profile points
  `DBUS_SESSION_BUS_ADDRESS` at `$XDG_RUNTIME_DIR/bus` when that socket exists. It also points
  `SSH_AUTH_SOCK` at the account's shared agent, unless the client forwarded its own agent with
  `ssh -A`, which the profile then leaves in place. A command given on the `ssh` line runs
  without the login profile and gets neither.
- `sftp` and `scp` work as soon as `ssh` does; the `sftp` subsystem is in the shipped file.
- `service status ssh` finds `sshd` too, but `service enable` and `disable` need the exact name
  `sshd`.
- A control group is the kernel's way of putting limits on a set of processes. The `tty1` login
  is moved into the account's control group, and a session over SSH is not. A
  [box](../17-appendices/glossary.md#box) started from an SSH session therefore runs without the
  memory limit; see
  [kdos-banner and kdos-getty](../../kdos/04-programs/kdos-command.md#kdos-banner-and-kdos-getty).

## Troubleshooting

**`Connection timed out` from the client.**
The firewall drops port 22. Run `kdos-power firewall list` to see the services, and turn `ssh` on.

**`Connection refused`.**
The port is open and nothing listens on it. Run `service status sshd`, then read the service's
logs:

```bash
cat /run/kdos-init.sshd.log      # what 70_sshd.sh printed at boot
sudo cat /run/kdos-svc.sshd.log  # the supervisor and sshd's own output; root only
```

The first exists only when `sshd` was started at boot; a `service start` or a firewall toggle
prints to the caller instead. The second starts `[KDOS] (sshd) Starting: /usr/sbin/sshd`.

`[SKIP] sshd: /usr/sbin/sshd not found` means openssh is not installed. A config error shows as
`sshd` exiting at once and the supervisor restarting it every five seconds; `sudo sshd -t` names the
line.

**The server is not started at boot.**
`ls /etc/service.disabled/` lists `sshd`, so the marker is in place. Remove it with
`sudo service enable sshd`, or with `kdos-power firewall ssh on`, which also opens the port.

**`Permission denied` with the right password.**
Read `/var/log/auth.log`, where `sshd` logs every attempt. Only root can read it, so use
`sudo tail /var/log/auth.log`. Among the causes:

- Root is refused a password login by `PermitRootLogin prohibit-password`. Log in as your own
  account and use `sudo`.
- An account whose shadow entry is locked has no password to give.

**A key is refused and the password is asked for.**
`sshd` ignores `authorized_keys` that others can write, and logs
`Authentication refused: bad ownership or modes for file /home/<user>/.ssh/authorized_keys` to
`/var/log/auth.log`, which needs `sudo` to read. On the server, run
`chmod 700 ~/.ssh && chmod 600 ~/.ssh/authorized_keys`, which leaves the directory and the file
open to you alone. Also make sure the home directory is not group- or world-writable.

**The client warns that the host key has changed, on the live medium.**
Without a persistence store, every boot of the live medium makes new host keys. Remove the old
entry on the client with `ssh-keygen -R <address>`.

**`sudo` over SSH pauses before it asks for the password.**
The account has a finger enrolled, and `pam_fprintd` waits on the machine's reader first; see
[Fingerprints, FIDO keys and smart cards](fingerprint-fido-smartcards.md).

## Known gaps

- The live medium's known passwords, among the points in
  [Security](../../kdos/06-reference/known-gaps.md#security)
- [A fingerprint unlocks sudo and the lock screen, and nothing else](../../kdos/06-reference/known-gaps.md#a-fingerprint-unlocks-sudo-and-the-lock-screen-and-nothing-else):
  `sudo` over SSH and the reader
- [Kerberos is built and has never been given a ticket](../../kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket):
  openssh is built `--with-kerberos5`, and GSSAPI logins are untried

## See also

- [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service): the firewall's
  named services
- [firewall](../../kdos/04-programs/daemons.md#firewall): how `ssh on` also starts the server
- [Answer files](../../kdos/04-programs/kinstall.md#answer-files): the installer's `services` key
- [What is not protected](../../kdos/03-architecture/security-model.md#what-is-not-protected)
- [Firewall](firewall.md), [Services](services.md), [Login and autologin](login-and-autologin.md),
  [Users and groups](users-and-groups.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 411.* Previous: [410. Firewall](firewall.md) · [Contents](../README.md) · Next: [412. Signing keys and trust](signing-keys-and-trust.md)
