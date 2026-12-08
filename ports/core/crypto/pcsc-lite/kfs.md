## About
pcsc-lite lets programs talk to smart card readers. It implements PC/SC, the standard interface
between a program and a reader, and sits between the two as middleware.

It has two parts. `pcscd` is a daemon, a program that runs in the background. It owns the readers
and loads a driver for each from `/usr/lib/pcsc/drivers`; the USB CCID driver is
[ccid](#port-ccid). `libpcsclite.so` is the library that carries the PC/SC API to programs.
GnuPG's `scdaemon`, [opensc](#port-opensc), [libfido2](#port-libfido2),
[keepassxc](#port-keepassxc), [openconnect](#port-openconnect), [freerdp](#port-freerdp)'s smart
card redirection and the rest call it.

On KDOS the service `47_pcscd` starts the daemon at boot and keeps it running, and readers come
and go through udev, the device manager; see
[Services](../../../../docs/kdos/02-user-guide/administration.md#services).

## Flags
- `-Dlibsystemd=false` — Builds without systemd socket activation or notification. The option has
  no default of its own, so meson takes it as on. KDOS has no systemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)). Even with the
  option off, the build installs a socket and a service unit and a `sysusers.d` file under its
  prefix, and `build.sh` deletes all three.
- `-Dlibudev=true`, `-Dlibusb=false` — Make pcscd learn of readers being plugged in and removed
  from udev, through [eudev](#port-eudev)'s `libudev`, which upstream prefers. libusb hotplug is
  the alternative, and the two cannot both be on.
- `-Dpolkit=true` — Makes pcscd ask polkit, the system's authorisation service, whether a client
  may use PC/SC and each card. pcscd then refuses any client that [polkit](#port-polkit) does not
  grant `org.debian.pcsc-lite.access_pcsc` and `org.debian.pcsc-lite.access_card`. Upstream's
  policy grants both to the active local session, so the person at the machine reaches a reader
  and a login from elsewhere does not. `/etc/polkit-1/rules.d/50-kdos.rules` leaves them at that
  (see
  [What `50-kdos.rules` changes](../../../../docs/kdos/03-architecture/security-model.md#what-50-kdosrules-changes)).
- `-Dusb=true`, `-Dserial=true` — Support USB readers, and serial readers configured by files in
  `/etc/reader.conf.d`.
- `-Dfilter_names=true` — Makes the daemon honour `PCSCLITE_FILTER_IGNORE_READER_NAMES` and
  `PCSCLITE_FILTER_EXTEND_READER_NAMES`, two environment variables that hide readers by name or
  add text to their names. `47_pcscd` reads both from `/etc/default/pcscd` and exports them to the
  daemon.
- `-Dembedded=false` — Keeps logging. The embedded build drops it to save memory and CPU.
- `-Dusbdropdir=/usr/lib/pcsc/drivers`, `-Dserialconfdir=/etc/reader.conf.d`,
  `-Dipcdir=/run/pcscd` — Set the driver directory, the serial-reader configuration directory and
  the directory of the daemon's socket. Each is upstream's default, written out. `build.sh`
  creates the first two in the package, so both exist, owned by pcsc-lite, before any driver or
  reader configuration is installed.

## Notes
`build.sh` also deletes upstream's `/etc/default/pcscd`, whose comment describes `PCSCD_ARGS` as
read by the systemd unit. The base filesystem ships its own `/etc/default/pcscd` in its place. It
holds the four keys upstream's file names, every one commented out:

- `PCSCD_ARGS` for extra daemon arguments;
- the two reader-name filters above;
- `PCSCLITE_HP_DROPDIR` for another driver directory.

`47_pcscd` reads the file as data at every start and never runs it as a shell script; see
[/etc/default/pcscd](../../../../docs/kfs/16-wiki/fingerprint-fido-smartcards.md#etcdefaultpcscd).

`postinstall.sh` creates the `pcscd` system group and account, the ones upstream's `sysusers.d`
file declares. ccid's udev rule gives readers to that group.

`47_pcscd` runs `pcscd --foreground` as root under the supervisor, after `polkitd`. The order
matters because every client is authorised through polkit, and a daemon started before it refuses
them all.
