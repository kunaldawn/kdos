## About
MiniDLNA serves your music, pictures and video to televisions and players on the local network. The
service runs once `/etc/minidlna.conf` exists. The `dlna`
[firewall name](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service) opens it.

## Flags
- `-fcommon` — the source defines the same variables in several files, and the link fails without it.
- `ac_cv_lib_avahi_client_avahi_threaded_poll_new=no` — there is no switch for avahi, and configure would
  use it when installed. Players find the server without it.
- `--with-db-path=/var/lib/minidlna` — the directory that `postinstall.sh` gives to the `minidlna`
  account.
- `--with-log-path=/var/log/minidlna` — the default is `/var/log`, which the account cannot write.
- `--with-os-name=KDOS` — with `--with-os-url`, is what players show about the server.

## Patches
- `ffmpeg7.patch` — reads the channel count from the field that new FFmpeg has; from Arch Linux.
- `libav-fix.patch` — drops `@LIBAVUTIL_LIBS@`, which configure never fills in, from a test program's link line.

## Notes
Run `autoreconf -fi` after the patches, because `libav-fix.patch` changes `Makefile.am`.

`postinstall.sh` reads the account's numbers from `$PKG_ROOT/etc/passwd`, so that an install into another
root gives the directories to the right account.
