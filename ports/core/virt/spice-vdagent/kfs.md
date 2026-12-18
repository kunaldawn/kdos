## About

[spice-vdagent]{.idx} is the guest agent for a SPICE display. SPICE is a protocol for showing a
virtual machine's screen in a viewer program's window, and the guest is the system running inside
the virtual machine. Inside a QEMU guest the agent shares the clipboard with the viewer
(virt-manager, `remote-viewer`) and passes on the viewer's window size and pointer.

It has two halves:

- `spice-vdagentd` is the system daemon, a program that runs in the background for the whole
  machine. It talks to the host through the virtio-serial port
  `/dev/virtio-ports/com.redhat.spice.0`, a channel QEMU gives the guest. The init script
  `58_spice-vdagentd` starts it only in a QEMU guest that has that port.
- `spice-vdagent` is the session agent, which runs as the person who is logged in.
  `/etc/xdg/autostart/spice-vdagent.desktop` starts it at every login. It exits at once where the
  port does not exist, and otherwise serves the session's clipboard.

## Flags

- `--with-session-info=systemd` — ask logind, the service that keeps track of login sessions, which
  session is active, so the daemon talks to the agent of the person at the screen. The library is
  [elogind](#port-elogind)'s. `configure` looks only for `libsystemd`, so `build.sh` passes
  `LIBSYSTEMD_LOGIN_CFLAGS` and `LIBSYSTEMD_LOGIN_LIBS` naming `libelogind`, whose `sd-login.h` is
  the same interface.
- `--with-init-script=none` — install no init script, systemd unit, socket unit, udev rule or
  tmpfiles entry. KDOS does not run systemd, and the udev rule only starts a systemd socket, so the
  KDOS init script replaces all of them.
- `--with-gtk=yes` — together with `--with-gtk4=no`, make the session agent use
  [GTK 3](#port-gtk3) for the clipboard. GTK 3's agent always opens an X11 display. In a Plasma
  session it therefore works through Xwayland, the X server KWin runs for X11 programs. KWin hands
  the Wayland clipboard to Xwayland only while an X11 window has the focus, so a copy made in a
  Wayland program does not reach the host
  ([known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-copy-in-a-spice-guest-reaches-the-host-only-from-an-x11-window)).
- `--enable-pciaccess` — let the daemon map a guest's display devices to the viewer's monitors
  through [libpciaccess](#port-libpciaccess).
- `--disable-static-uinput` — create the uinput pointer device on demand. uinput is the kernel
  module that lets a program create an input device, and this device is how the viewer's pointer
  reaches the guest. The init script loads the `uinput` module first.

## Notes

The session agent sets a new window size through X11 (XRandR), and in a Plasma session that
request reaches Xwayland and not KWin's outputs, the screens KWin itself draws to. The guest's
screen follows the viewer's window where the display device reports the new size to the guest's
kernel itself, as `virtio-vga` does. On a QXL display it keeps its size.
