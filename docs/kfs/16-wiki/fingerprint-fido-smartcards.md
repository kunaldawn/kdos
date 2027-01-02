# Fingerprints, FIDO keys and smart cards

This page sets up three things that can stand in for a password:

| Hardware | Unlocks |
|:--|:--|
| A fingerprint reader | `sudo` and the lock screen |
| A FIDO2 or U2F security key | SSH logins, and [`sudo`]{.idx} once you add it |
| A [smart card]{.idx} in a reader | SSH, VPNs and programs that read its certificates |

The login screen and the text consoles always ask for the password.

## Installation

Fingerprints ([fprintd](#port-fprintd), [libfprint](#port-libfprint)), SSH keys on a security key
([libfido2](#port-libfido2), [openssh](#port-openssh)) and the smart card service
([pcsc-lite](#port-pcsc-lite)) are on the image. Install the rest when you need it:

```bash
sudo kdos update install ccid        # the driver for USB smart card readers
sudo kdos update install opensc      # the smart card tools
sudo kdos update install pam_u2f     # a security key for sudo
```

[`pcscd`]{.idx} starts at boot, and looks for drivers only then. After you install `ccid`, run
`sudo service restart pcscd`.

The fingerprint service starts when something asks for it. On the live
medium an enrolled finger is lost at power-off without [persistence](live-persistence.md).

## Configuration

### /etc/pam.d/sudo

This [PAM]{.idx} file tries an enrolled finger first, and then the password. See
[sudo, PAM and polkit](sudo-pam-polkit.md#pam).

### /etc/udev/rules.d/70-kdos-fido.rules

This gives every security key, of any maker, to the group `dialout`. The first account is in it.
Another one joins with:

```bash
sudo usermod -aG dialout <user>
```

### /etc/default/pcscd

The smart card service's settings. Every line ships commented out:

| Key | Does |
|---|---|
| `PCSCD_ARGS` | Extra options, such as `--debug` |
| `PCSCLITE_FILTER_IGNORE_READER_NAMES` | Hides each reader whose name contains one of these words, with `:` between them |
| `PCSCLITE_FILTER_EXTEND_READER_NAMES` | Adds this text to every reader's name. `$HOSTNAME` becomes the host name |
| `PCSCLITE_HP_DROPDIR` | Where the USB drivers are, if not `/usr/lib/pcsc/drivers` |

The file is read and not run as shell code. A line it cannot use is skipped, and named in
`/run/kdos-init.pcscd.log`.

### Who may use a reader

Only the person at the machine reaches a smart card, with no password. An SSH login, or a session
switched away from, is refused.

### Other files

Fingerprints are kept in `/var/lib/fprint`, and a system update carries them over. A **serial** card
reader is not found by itself: uncomment the lines in
[`/etc/reader.conf.d/`]{.idx term="/etc/reader.conf.d"}`libccidtwin`, which ccid installs, and name the
port.

## Usage

### Enrolling a finger for sudo

Use System Settings → **Users** → **Configure Fingerprint Authentication**, or a terminal on the
desktop:

```bash
sudo fprintd-list "$USER"     # finds the reader, and lists your fingers
fprintd-enroll                # your password, then the right index finger, until enroll-completed
fprintd-verify                # try it
```

`fprintd-enroll -f left-thumb` enrols another finger. `sudo` now waits for a finger before it asks for
the password, and the lock screen takes either.

To remove an account's prints, run `sudo fprintd-delete "$USER"`.

### An SSH key on a security key

The private half stays on the security key, and every use needs a touch.

1. Plug the key in. This prints one line for it:

   ```bash
   fido2-token -L
   ```

2. Make the SSH key, and copy its public half to the server:

   ```bash
   ssh-keygen -t ed25519-sk
   ssh-copy-id -i ~/.ssh/id_ed25519_sk.pub user@server
   ```

3. Log in with `ssh user@server`, and touch the key when it blinks.

Use `-t ecdsa-sk` for an older key that refuses `ed25519-sk`. With `-O resident` the SSH key is stored
on the security key, and `ssh-keygen -K` loads it on another machine.

### A security key for sudo

After you install `pam_u2f`, register the key and add a line to `/etc/pam.d/sudo`. **A mistake there
can lock everyone out of `sudo`.** Follow
[A security key for sudo](../../kdos/02-user-guide/administration.md#a-security-key-for-sudo), which
keeps a root shell open while you try it.

### Reaching a smart card

```bash
service status pcscd
opensc-tool --list-readers       # the readers
pkcs11-tool --list-slots         # whether a card is seen
pkcs11-tool --list-objects       # what is on it
ssh -I /usr/lib/opensc-pkcs11.so user@server
```

Programs built on GnuTLS, and `openconnect`, find the card by themselves.

### Hiding or renaming a reader

A reader for both contact and contactless cards shows up twice, and a program may take the wrong one.
To hide one, set a word from its name:

1. Find the name with `opensc-tool --list-readers`.
2. Run `sudoedit /etc/default/pcscd`, and write for example:

   ```text
   PCSCLITE_FILTER_IGNORE_READER_NAMES="Contactless"
   ```

3. Apply it:

   ```bash
   sudo service restart pcscd
   ```

## Tips

- `kdos doctor` checks the helper that starts the fingerprint service. Without it no `fprintd` command
  works.
- For more detail from `pcscd`, set `PCSCD_ARGS="--debug"`, restart it, and read
  `/run/kdos-svc.pcscd.log`.

## Troubleshooting

**`No devices available`.** libfprint has no driver for this reader, or there is none.

**`fprintd-list` prints `Failed to get Fprintd manager` or `Impossible to get devices`.** The
fingerprint service could not start. Run `kdos doctor` and read its `dbus-daemon-launch-helper` line.

**`fprintd-enroll` prints `failed to claim device`.** You are not at the machine. Over SSH, run
`sudo fprintd-enroll <user>`.

**`sudo` over SSH waits before it asks for the password.** It waits for a finger on the machine's own
reader. Wait, or remove the prints with `sudo fprintd-delete <user>`.

**`fido2-token -L` prints nothing, or `ssh-keygen` ends with `device not found`.** Check with `id` that
you are in `dialout`, and that one of the devices belongs to it:

```bash
ls -l /dev/hidraw*
```

**`pkcs11-tool` prints `No slots.`** Check these in turn: that `ccid` is installed and `pcscd` was restarted
after it, that `service status pcscd` says `[ OK ]`, and that you are at the machine. When `pcscd` refuses
a login, `/run/kdos-svc.pcscd.log` says `NOT authorized`.

## Known gaps

- [A fingerprint unlocks `sudo` and the lock screen, and nothing else](../../kdos/06-reference/known-gaps.md#a-fingerprint-unlocks-sudo-and-the-lock-screen-and-nothing-else).
  No reader has been used on this system.
- [A security key unlocks nothing until you add it to a PAM stack](../../kdos/06-reference/known-gaps.md#a-security-key-unlocks-nothing-until-you-add-it-to-a-pam-stack)
- [Smart cards, drawing tablets and software radios have not met hardware](../../kdos/06-reference/known-gaps.md#smart-cards-drawing-tablets-and-software-radios-have-not-met-hardware)

## See also

- [Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates)
- [Logging in with a key](ssh-server.md#logging-in-with-a-key): SSH to this machine
- [udev and device groups](udev-and-device-groups.md), [Screen lock](screen-lock.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 415.* Previous: [414. Screen lock](screen-lock.md) · [Contents](../README.md) · Next: [416. Firewall](firewall.md)
