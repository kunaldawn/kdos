## About

[spice-vdagent]{.idx} is the guest agent for a SPICE display: inside a QEMU guest it shares the
clipboard with the viewer (virt-manager, `remote-viewer`) and passes on the viewer's window size and
pointer. It has two halves. `spice-vdagentd`, the system daemon, talks to the host through the
virtio-serial port `/dev/virtio-ports/com.redhat.spice.0`; the init script `58_spice-vdagentd`
starts it only in a QEMU guest that has that port. `spice-vdagent`, the session agent, is started
at every login by `/etc/xdg/autostart/spice-vdagent.desktop`, exits at once where the port does not
exist, and otherwise serves the session's clipboard.

## Flags

- `--with-session-info=systemd` — ask logind which session is active, so the daemon talks to the
  agent of the person at the screen. The library is [elogind](#port-elogind)'s: `configure` looks
  only for `libsystemd`, so `build.sh` passes `LIBSYSTEMD_LOGIN_CFLAGS` and
  `LIBSYSTEMD_LOGIN_LIBS` naming `libelogind`, whose `sd-login.h` is the same interface.
- `--with-init-script=none` — install no init script, systemd unit, socket unit, udev rule or
  tmpfiles entry. The udev rule only starts a systemd socket; the KDOS init script replaces all of
  them.
- `--with-gtk=yes` — with `--with-gtk4=no`: the session agent uses [GTK 3](#port-gtk3) for the
  clipboard. GTK 3's agent always opens an X11 display, so in a Plasma session it works through
  Xwayland, and KWin carries the clipboard between X11 and Wayland programs.
- `--enable-pciaccess` — let the daemon map a guest's display devices to the viewer's monitors
  through [libpciaccess](#port-libpciaccess).
- `--disable-static-uinput` — create the uinput pointer device on demand, which is how the
  viewer's pointer reaches the guest; the init script loads the `uinput` module first.

## Notes

The session agent sets a new window size through X11 (XRandR), which in a Plasma session reaches
Xwayland and not KWin's outputs. The guest's screen follows the viewer's window where the display
device reports the new size to the guest's kernel itself, as `virtio-vga` does; on a QXL display it
keeps its size.
