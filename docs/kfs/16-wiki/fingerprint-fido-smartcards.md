# Fingerprints, FIDO keys and smart cards

Three kinds of hardware can stand in for a password on KDOS, or add to one:

- a fingerprint reader;
- a FIDO2 or U2F security key, which is a small USB device that proves who you are when you touch
  it;
- a [smart card]{.idx} in a reader, which is a chip card that holds certificates and keys.

This page says what each one needs and which files set it up. It then walks through the
procedures that use them: enrolling a finger for [`sudo`]{.idx} and the lock screen, making an SSH
key that lives on a security key, and reaching a smart card's certificates. What each one does
not reach is listed under [Known gaps](#known-gaps).

## Installation

Almost everything here is in the [base](../17-appendices/glossary.md#base) the ISO carries, so it
is present on both the live system and an installed one. The exceptions are the smart-card driver
ccid and opensc. Add either with `sudo kdos update install <port>` (see
[Installing software](updating.md#installing-software)).

The table lists the [ports](../17-appendices/glossary.md#port) behind each kind of hardware, and
what starts the software.

| Hardware | Ports | Started by |
|:--|:--|:--|
| Fingerprint reader | [libfprint](#port-libfprint) (the reader drivers), [fprintd](#port-fprintd) (the daemon, `pam_fprintd.so` and the `fprintd-*` tools) | The [system bus]{.idx}, on the first call to `net.reactivated.Fprint`. It runs `/usr/libexec/fprintd` as root through `dbus-daemon-launch-helper`; there is no service script |
| FIDO2 / U2F key | [libfido2](#port-libfido2) (the library and the `fido2-token`, `fido2-cred` and `fido2-assert` tools); [openssh](#port-openssh), built `--with-security-key-builtin` | Nothing: the key is a USB HID device, opened by the program that uses it |
| Smart card | [pcsc-lite](#port-pcsc-lite) ([`pcscd`]{.idx}), [ccid](#port-ccid) (the driver for USB CCID readers), [opensc](#port-opensc) (`opensc-pkcs11.so` and the `pkcs11-tool` and `opensc-tool` tools), [p11-kit](#port-p11-kit) | [`/etc/init.d/47_pcscd.sh`]{.idx}, at boot, after `41_polkitd` |

Some terms from the table:

- A daemon is a program that runs in the background and serves other programs.
- The system bus is the D-Bus message bus that programs use to call system services. Here it
  starts the fingerprint daemon the first time a program asks for it.
- HID (human interface device) is the USB device class that keyboards and mice belong to. A
  security key is a device of that class too.
- `pcscd` is the daemon that programs go through to talk to a smart-card reader.
- CCID (chip card interface device) is the USB device class for smart-card readers.

[PAM]{.idx} is the Linux framework that decides how a program checks who you are. Each program
has a "stack": a file of steps under `/etc/pam.d`. The [pam](#port-pam) port provides the stacks.
Two of them ask for a finger:

- the one for [sudo](#port-sudo);
- the lock screen's `kde-fingerprint`, from [kscreenlocker](#port-kscreenlocker).

The greeter's and the consoles' logins ask for the password alone. SSH does not use PAM, because
openssh is built without `--with-pam`.

`pcscd` is enabled on both the live medium and an installed system. `service list` shows it as
`pcscd`.

A fingerprint enrolled on the live medium is kept in the overlay's upper layer, which is the part
of the live system that holds your changes. It is gone at power-off unless a persistence store
exists; see
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence).

## Configuration

These are the files that decide how the three kinds of hardware behave. You need to edit one only
when a section below says so. The blocks shown are taken from the files in the source tree.

### /etc/pam.d/sudo

This is the PAM stack that `sudo` follows when it checks who you are. The `sudo` port's
`build.sh` writes it. The first line tries an enrolled finger. The leading `-` on that line makes
PAM skip it when `pam_fprintd.so` is missing:

<!-- kfs:include ports/core/auth/sudo/build.sh lines=37-55 pin=8ee863bc4592 -->

The stack includes a second file, `system-auth`. The `pam` port's `build.sh` writes that one:

<!-- kfs:include ports/core/auth/pam/build.sh lines=36-43 pin=d80101a3032d -->

### /etc/fprintd.conf

This file tells fprintd where to keep enrolled fingerprints. fprintd installs it as upstream
ships it. It holds one setting, `type=file` under `[storage]`, so enrolled prints are files under
`/var/lib/fprint`, one directory per account. The directory does not exist until the first finger
is enrolled.

### /etc/udev/rules.d/70-kdos-fido.rules

udev is the service that sets the owner and permissions of a device when it is plugged in. This
rule file gives every FIDO2 and U2F key to the `dialout` group, so that members of the group can
open a key. It comes from `fs/etc/udev/rules.d/`:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-fido.rules -->

The live medium's `kdos` account is in `dialout`, and so is the account the installer makes from
it. Any other account must join the group before it can use a key. Run
`sudo usermod -aG dialout <user>`, then log in again. The command needs `sudo` because only root
may change an account's groups. The other device rules are in
[The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

### /etc/init.d/47_pcscd.sh

This is the script that starts `pcscd` at boot. It comes from `fs/etc/init.d/`. It first reads
`/etc/default/pcscd`, then runs `pcscd` in the foreground under the supervisor,
[`ksvc`](../../kdos/06-reference/glossary.md#ksvc), which watches a daemon and starts it again if
it stops:

<!-- kfs:include fs/etc/init.d/47_pcscd.sh lines=56-80 pin=a8554e864709 -->

`read_defaults` sits above that block in the script. It parses `/etc/default/pcscd` and does not
source it, which means the file is read as settings and is not run as shell code. The function
does two things:

- It exports `PCSCLITE_FILTER_IGNORE_READER_NAMES`, `PCSCLITE_FILTER_EXTEND_READER_NAMES` and
  `PCSCLITE_HP_DROPDIR` to the daemon.
- It splits `PCSCD_ARGS` into extra arguments after `--foreground`.

A line that is not `KEY=value`, or that names any other key, is reported in
`/run/kdos-init.pcscd.log` and skipped. When you start the service by hand with `service start`,
the report goes to the terminal.

### /etc/default/pcscd

This is where you change how `pcscd` runs, for example to hide a reader. It comes from
`fs/etc/default/`. The file and its keys are pcsc-lite's own, the ones `pcscd(8)` documents.
Every key ships commented out, so out of the box `pcscd` sees every reader under its own name:

<!-- kfs:include fs/etc/default/pcscd -->

pcsc-lite is built `-Dfilter_names=true`, which is what makes `pcscd` read the two filter
variables. A value is taken as written, without its quotes. `$HOSTNAME` is the one expansion.

### /etc/polkit-1/rules.d/50-kdos.rules

polkit is the service that decides whether a person may do a privileged action. `pcscd` asks
polkit about every client and every reader. KDOS's rule file leaves both actions to pcsc-lite's
own defaults, which are `allow_active`. That means:

- the person in the active session at the machine reaches every reader with no password;
- an SSH login, or a session that has been switched away from, reaches none.

The comment at the head of the rule file says so. It is from
`fs/etc/polkit-1/rules.d/50-kdos.rules`:

<!-- kfs:include fs/etc/polkit-1/rules.d/50-kdos.rules lines=38-44 pin=2258ea67bb76 -->

The whole rule file is explained in
[What `50-kdos.rules` changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

### Other files

Two more files matter for smart-card readers.

| File | Provided by | Holds |
|:--|:--|:--|
| `/usr/lib/udev/rules.d/92_pcscd_ccid.rules` | ccid's `build.sh` | Gives CCID readers to the `pcscd` group, which pcsc-lite's `postinstall.sh` creates |
| [`/etc/reader.conf.d/`]{.idx term="/etc/reader.conf.d"} | pcsc-lite's `build.sh` makes it; ccid installs `libccidtwin` in it, every line commented out | Serial readers, which udev cannot find. `libccidtwin` is the template for a Gemalto serial reader: uncomment its `DEVICENAME`, `FRIENDLYNAME` and `LIBPATH` lines and name the port |

## Usage

### Enrolling a finger for sudo

Enrolling a finger lets you touch the reader where `sudo` or the lock screen would otherwise wait
for your password.

Not verified on real hardware: no reader has been through these steps on this system.

1. Check that the reader is seen. With the reader plugged in, list the readers and the fingers
   enrolled for your account:

   ```bash
   sudo fprintd-list "$USER"
   ```

   It prints `found 1 devices` and the device's path, then the account's enrolled fingers. It
   prints `No devices available` when libfprint drives no reader on the machine. Every other
   `fprintd-*` command answers the same way without a reader; `fprintd-enroll` prints
   `Impossible to enroll: GDBus.Error:net.reactivated.Fprint.Error.NoSuchDevice: No devices available`.

2. Enrol a finger. You can do it from System Settings → **Users** → **Configure Fingerprint
   Authentication**, or from Konsole, the terminal program, in the session with the command
   below. fprintd's polkit action lets the person in the active session at the machine enrol
   after typing their own password once:

   ```bash
   fprintd-enroll
   ```

   Touch the reader each time it asks, until it prints `Enroll result: enroll-completed`. Without
   `-f` it enrols `right-index-finger`. To enrol another finger, pass its name, such as
   `-f left-thumb`. The command lists the names it accepts when you give it a wrong one.

3. Check that the reader recognises the finger:

   ```bash
   fprintd-verify
   ```

4. Use it. The next `sudo` waits for a finger on the reader before it asks for the password, and
   the lock screen accepts a finger beside the password. A failed or skipped finger falls through
   to the password.

To remove every print of an account, run `sudo fprintd-delete "$USER"`.

### An SSH key on a security key

SSH is the tool for logging in to another machine over the network. It can use a key pair in
place of a password. With a security key, the private half of the pair stays on the key, and SSH
asks you to touch the key each time it is used.

1. Plug in the key, and check that it is seen:

   ```bash
   fido2-token -L
   ```

   It prints one line per key. When it finds none it prints nothing, with exit status 0. Nothing
   printed with the key plugged in means the account cannot open it; see
   [Troubleshooting](#troubleshooting).

2. Make a key pair whose private half stays on the security key:

   ```bash
   ssh-keygen -t ed25519-sk
   ```

   Touch the key when `ssh-keygen` asks. Add `-O resident` to store the key on the token, so it
   can be loaded on another machine with `ssh-keygen -K`.

3. Copy the public half to the server, as for any key: `ssh-copy-id -i ~/.ssh/id_ed25519_sk.pub
   user@server`.

4. Log in with `ssh user@server`, and touch the key when asked.

The same key type works for logging in to this machine; see
[Logging in with a key](ssh-server.md#logging-in-with-a-key).

### Reaching a smart card

These steps check that the system sees the reader and the card, then use a certificate on the
card.

Not verified on real hardware: no card has been used in a reader on this system.

1. Check that the service runs and sees the reader. The first command reports whether `pcscd` is
   running, and the second lists the readers it knows:

   ```bash
   service status pcscd
   opensc-tool --list-readers
   ```

2. Check that the card is seen. The first command lists the slots, which is the name
   `pkcs11-tool` gives to readers that can hold a card. The second lists what is stored on the
   card:

   ```bash
   pkcs11-tool --list-slots
   pkcs11-tool --list-objects
   ```

   With no reader attached, `opensc-tool` prints `No smart card readers found.` and
   `pkcs11-tool` prints `No slots.`. A login that is not the active session at the machine, such
   as an SSH login or a session switched away from, is refused by `pcscd` and gets the same two
   answers. The refusal appears only in the service's log (see
   [Troubleshooting](#troubleshooting)).

3. Use it. PKCS#11 is the standard interface that programs use to reach keys on a card, and a
   PKCS#11 module is the library that provides it. For SSH, name the module:

   ```bash
   ssh -I /usr/lib/opensc-pkcs11.so user@server
   ```

   GnuTLS programs and openconnect find the card through p11-kit, which loads `opensc-pkcs11.so`
   from its module file; see
   [Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates).

### Hiding or renaming a reader

A dual-interface reader shows up as two readers, one for contact cards and one for
contactless ones. A program that takes the first reader it finds may take the wrong one.
`pcscd` can drop readers by name, and can add text to every reader's name.

1. List the readers' names:

   ```bash
   opensc-tool --list-readers
   ```

2. Open `/etc/default/pcscd` in an editor. `sudoedit` is used because only root may change the
   file:

   ```bash
   sudoedit /etc/default/pcscd
   ```

   To hide readers, uncomment `PCSCLITE_FILTER_IGNORE_READER_NAMES` and set it to a word from the
   name of each reader to hide, with `:` between words. A reader is hidden when its name contains
   any of them.

   To rename readers, uncomment `PCSCLITE_FILTER_EXTEND_READER_NAMES`. Its value is added to
   every name. One such value is `" $HOSTNAME"`, which tells a reader redirected into a remote
   desktop apart from the remote machine's own.

3. Restart the service, which reads the file only when it starts:

   ```bash
   sudo service restart pcscd
   ```

4. Check the result. `opensc-tool --list-readers` leaves out a hidden reader, and `pcscd` logs
   `Reader name "<name>" contains "<word>": ignored` in `/run/kdos-svc.pcscd.log` each time it
   skips one.

## Tips

- `kdos doctor` checks `dbus-daemon-launch-helper`'s setuid bit and its `messagebus` group. The
  setuid bit is the file permission that makes a program run as the file's owner, here root,
  whoever starts it. Without the bit and the group the system bus cannot start fprintd, and no
  fingerprint command works.
- A FIDO key asks for a touch before it signs, so `dialout` membership alone does not let another
  process use it silently.
- `ssh-keygen -t ecdsa-sk` makes an ECDSA key instead, for a token that does not support Ed25519.
- The pcscd service's log is `/run/kdos-svc.pcscd.log`. To make it log at its debug level, set
  `PCSCD_ARGS="--debug"` in `/etc/default/pcscd`, then run `sudo service restart pcscd`. The
  debug level includes every reader it finds and the driver it loads for it.

## Troubleshooting

**`sudo fprintd-list` prints `Failed to get Fprintd manager` or `Impossible to get devices`.**
The system bus could not start the daemon. Run `kdos doctor` and read the
`dbus-daemon-launch-helper` line in the Desktop section. Then check that
`/usr/share/dbus-1/system-services/net.reactivated.Fprint.service` exists.

**`fprintd-enroll` prints `failed to claim device`.**
fprintd's polkit actions allow the active session at the machine. From SSH, or from a session
that has been switched away from, run it as `sudo fprintd-enroll <user>`.

**`sudo` over SSH waits before asking for the password.**
For an account with a finger enrolled, `pam_fprintd` waits on the machine's reader first; see
[A fingerprint unlocks sudo and the lock screen, and nothing else](../../kdos/06-reference/known-gaps.md#a-fingerprint-unlocks-sudo-and-the-lock-screen-and-nothing-else). Wait for it to time out, or remove the account's prints with
`sudo fprintd-delete <user>` if it never uses the reader locally.

**`fido2-token -L` prints nothing, or `ssh-keygen -t ed25519-sk` ends `Key enrollment failed: device not found`.**
Work through these checks:

- Check the account's groups with `id`: it needs `dialout`.
- Check the device node, which is the file under `/dev` that stands for the key.
  `ls -l /dev/hidraw*` should show one owned by group `dialout`, mode `crw-rw----`.
- If the node is `root root`, mode `crw-------`, the rule did not match.
  `udevadm info /dev/hidrawN | grep ID_SECURITY_TOKEN` prints nothing for a device whose HID
  descriptor, the description the device gives of itself, does not declare FIDO. Every other HID
  device, such as a virtual machine's tablet, has such a node.

**`pkcs11-tool --list-slots` reports no slots, or access is denied.**
Work through these checks:

- Run `service status pcscd`; start it with `sudo service start pcscd`.
- Check that the command runs in the active session at the machine, since polkit refuses an SSH
  login and a session switched away from.
  `pkcheck --action-id org.debian.pcsc-lite.access_pcsc --process $$` answers `Not authorized.`
  from either, and `/run/kdos-svc.pcscd.log` shows
  `Process <pid> (user: <uid>) is NOT authorized for action: access_pcsc` and
  `Rejected unauthorized PC/SC client` for every attempt.
- Check that `pcscd` sees the reader: `opensc-tool --list-readers`.

## Known gaps

- [A fingerprint unlocks sudo and the lock screen, and nothing else](../../kdos/06-reference/known-gaps.md#a-fingerprint-unlocks-sudo-and-the-lock-screen-and-nothing-else)
- [Smart cards, drawing tablets and software radios have not met hardware](../../kdos/06-reference/known-gaps.md#smart-cards-drawing-tablets-and-software-radios-have-not-met-hardware)
- No port provides a PAM module for FIDO keys, so a security key cannot log in to the console or
  unlock `sudo`.

## See also

- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules):
  why `dialout`, and why upstream's `plugdev` rules are left out
- [polkit and the authentication agent](../../kdos/03-architecture/security-model.md#polkit-and-the-authentication-agent):
  why fprintd's actions need `sudo`
- [Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates)
- [sudo, PAM and polkit](sudo-pam-polkit.md), [udev and device groups](udev-and-device-groups.md),
  [SSH server](ssh-server.md), [Screen lock](screen-lock.md), [Live persistence](live-persistence.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 409.* Previous: [408. Screen lock](screen-lock.md) · [Contents](../README.md) · Next: [410. Firewall](firewall.md)
