# SSH server

KDOS ships the OpenSSH server turned off, with its port closed in the firewall. One command turns both on.
This page also covers logging in with a key, refusing passwords, and what to check when a login fails.

## Installation

[openssh](#port-openssh) is on every image: the server `sshd`, and `ssh`, `scp`, `sftp`, `ssh-keygen`,
`ssh-agent` and `ssh-copy-id`. [mosh](#port-mosh) is not:

```bash
sudo kdos update install mosh
```

The service is `sshd`, started by [`/etc/init.d/70_sshd.sh`]{.idx}. It makes the host keys at its first
start, and the installer never copies the live medium's.

## Configuration

| File | Holds |
|---|---|
| [`/etc/ssh/sshd_config`]{.idx} | The server's settings, upstream's file. Passwords are accepted, root may log in only with a key, and X11 forwarding is off. `sshd_config(5)` lists the rest |
| [`/etc/service.disabled/sshd`]{.idx} | Nothing. While it exists, the server does not start at boot |
| `~/.ssh/authorized_keys` | The keys that may log in to your account |
| `/etc/profile.d/50-ssh-agent.sh` | Points `SSH_AUTH_SOCK` at the agent that [all your logins share](../../kdos/03-architecture/session.md#the-users-services), unless the client forwards its own with `ssh -A` |

Keep a copy of `sshd_config` if you edit it: installing openssh again puts upstream's file back, which
accepts passwords.

`sshd` checks a [password]{.idx} against `/etc/shadow` itself and uses no PAM module.

## Usage

### Turning the server on

1. On the live medium, change both passwords first. The accounts `kdos` and `root` both have the password
   `kdos`, and anyone who reaches the port can log in:

   ```bash
   passwd
   sudo passwd root
   ```

2. Start the server and open TCP 22, now and at every boot. You must be a member of `wheel`:

   ```bash
   kdos-power firewall ssh on
   ```

   The `ssh` switch on System Settings → **Firewall** does the same.

3. Print the host key's fingerprint and the machine's address:

   ```bash
   ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub
   ip -br address
   ```

4. On the other machine, run `ssh <user>@<address>`. Answer `yes` only if it shows the same fingerprint.

If you chose the [SSH]{.idx} server in the installer, `sshd` already starts at boot, but the port is still
closed. Step 2 opens it.

### Turning it off

```bash
kdos-power firewall ssh off
```

This closes the port, stops the server and keeps it off at the next boot.

### Logging in with a key

On the other machine, make a key and copy its public half here:

```bash
ssh-keygen -t ed25519
ssh-copy-id <user>@<address>
ssh <user>@<address>
```

Use `-t ed25519-sk` for a key kept on a [security key](fingerprint-fido-smartcards.md).

### Refusing password logins

Do this only once a key works, and keep a second connection open, so that a mistake does not lock you out.

1. Edit the file with `sudoedit /etc/ssh/sshd_config` and set:

   ```text
   PasswordAuthentication no
   KbdInteractiveAuthentication no
   ```

2. Check it, then restart the server. No output from the first command means the file is good:

   ```bash
   sudo sshd -t
   sudo service restart sshd
   ```

### mosh

mosh keeps a session alive when the network changes. It logs in over SSH and then uses
UDP 60000–61000, so open both names:

```bash
kdos-power firewall ssh on
kdos-power firewall mosh on
```

Then run `mosh <user>@<address>` on the other machine.

## Tips

- `sudo kdos doctor` warns while the `kdos` account still has the shipped password.
- `service enable` and `disable` need the exact name `sshd`.
- A [box](../17-appendices/glossary.md#box) with a memory, CPU or process limit does not start over SSH. Start it
  [from the desktop](../../kdos/06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).

## Troubleshooting

**`Connection timed out`.** The firewall drops the port: run `kdos-power firewall ssh on`.

**`Connection refused`.** The port is open and the server is not running. Look at the service, its log and its
settings:

```bash
service status sshd
sudo cat /run/kdos-svc.sshd.log
sudo sshd -t
```

**The server does not start at boot.** Run `sudo service enable sshd`.

**`Permission denied` with the right password.** The server records each attempt:

```bash
sudo tail /var/log/auth.log
```

Root cannot log in with a password; use your own account and `sudo`. A locked account has no password at all,
as root has on an installed system unless you gave it one.

**A key is refused and the password is asked for.** `sshd` ignores a key file that others can write. On this
machine, run:

```bash
chmod go-w ~
chmod 700 ~/.ssh
chmod 600 ~/.ssh/authorized_keys
```

**The client warns that the host key has changed.** A live medium without a
[persistence store]{.idx term="persistence store"} makes new keys at each boot. If that is the reason, run
`ssh-keygen -R <address>` on the client.

**`sudo` over SSH waits before it asks for the password.** It waits for the machine's
[fingerprint reader](fingerprint-fido-smartcards.md) first.

## Known gaps

- [Security](../../kdos/06-reference/known-gaps.md#security): the live medium's known passwords
- [Kerberos is built and has never been given a ticket](../../kdos/06-reference/known-gaps.md#kerberos-is-built-and-has-never-been-given-a-ticket):
  logins with a ticket are untried

## See also

- [Opening a service](../../kdos/02-user-guide/administration.md#opening-a-service): the other firewall names
- [Firewall](firewall.md), [Services](services.md), [Users and groups](users-and-groups.md), [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 417.* Previous: [416. Firewall](firewall.md) · [Contents](../README.md) · Next: [418. Signing keys and trust](signing-keys-and-trust.md)
