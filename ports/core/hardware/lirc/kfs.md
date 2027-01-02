## About

LIRC turns an infrared remote control's signals into button names, which Kodi, VLC and other
programs read from `/run/lirc/lircd`. `irexec` runs commands on buttons, and `lircd-uinput` turns
them into key presses.

## Flags

- `--enable-devinput`, `--enable-uinput` — Upstream decides both from the build machine's `/dev`.
- `--with-lockdir=/run/lock` — Also guessed from the build machine.
- `-g0` — Cancels a `-g` in `tools/Makefile.am`.

## Patches

- `0008-fix-event-time-on-32bit.patch` — Reads an event's time in a way that also compiles for 32-bit.
- `0010-lirc-add-include-for-major.patch` — Includes `<sys/sysmacros.h>` for `major()`, as musl needs.
- `musl-gcc14.patch` — Removes `-1` as the value of a `pthread_t`, which is a pointer on musl.

## Notes

**Plugins.** The libusb, FTDI, ALSA and PortAudio plugins have no switch and drop out in silence
when a library is missing. Keep each in `depends`. `build.sh` checks for one of them,
`atilibusb.so`.

**Python.** Upstream leaves `config.py` out of `site-packages`, and `lirc.client` needs it.
`build.sh` installs it and then imports both modules, so bindings that cannot load stop the build.
Keep `py3-keep-client-so.patch`: without it the first `import lirc` deletes `_client.so`.

**systemd.** On an Ubuntu host the configure installs unit files whatever the switch says, so
`build.sh` deletes them.

**`/run/lirc`.** The package cannot own it, and `lircd` does not create it. The init script does.

**`lirc-setup`** is deleted: it downloads every remote's configuration. Put a remote's `lircd.conf`
in `/etc/lirc/lircd.conf.d`.
