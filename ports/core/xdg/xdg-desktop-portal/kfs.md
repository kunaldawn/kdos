## About
xdg-desktop-portal lets an application that is shut in a sandbox or a box reach the desktop. Such
an application cannot open a file picker, capture the screen, use the camera or open a link by
itself, so it asks a [portal](../../../../docs/kdos/06-reference/glossary.md#portal) to do it.

This port is the portal front end, the program those applications talk to. It owns the name
`org.freedesktop.portal.Desktop` on the session bus, the message bus of one login, and forwards
each request to a backend. In a Plasma session `kde-portals.conf` names the backend for each
request:

- [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde) by default;
- [xdg-desktop-portal-gtk](#port-xdg-desktop-portal-gtk) beside it for Settings;
- KWallet for the Secret portal;
- Plasma's `plasmanotify` backend, from [plasma-workspace](#port-plasma-workspace), for the
  Notification portal.

The front end also names the application behind each request, and the permission store keeps a
grant per application id.

## Notes
**The camera portal and the PipeWire loop.** The camera portal keeps a connection to PipeWire, the
audio and video server. The connection has an event loop, and the portal enters that loop when it
attaches the loop's source to the main context. Upstream leaves the loop only when that source is
finalized. That never happens, because nothing drops the camera's own reference.

`camera-leave-pipewire-loop.patch` leaves the loop and drops the reference in one call, made
before the connection is destroyed. Without it the loop's recursive mutex, a lock, is freed while
the main thread holds it. musl, the C library of KDOS, keeps such a mutex on the holding thread's
robust list, and the next recursive lock on the main thread writes into the freed memory. The
front end then faults in `libc.so` as it exits after losing its bus name or on SIGHUP, and when
PipeWire restarts under it.

The patch does not leave the loop from the source's finalize. On a PipeWire restart the camera
destroys the source from inside that source's own dispatch, and glib keeps a reference until the
dispatch returns. A finalize run then would read the connection the camera has already freed, and
the front end would fault on every PipeWire restart.

**Naming the application that asks.** Upstream reads the application id of a host caller from its
systemd unit, with `sd_pid_get_user_unit()` only. KDOS builds the front end without libsystemd, so
without a patch every host application has an empty id.

`cgroup-app-id.patch` reads the id from the cgroup the caller's process is in. A cgroup is a named
group of processes the kernel keeps. The front end takes the deepest component of the process's
cgroup2 path that is named the way systemd names an application's unit
(`app-<launcher>-<id>-<n>.scope`). Upstream's own unit-name parser parses it. The patch builds that
parser whatever the `systemd` option says, so `-Dsystemd=disabled` stays.

With the patch, a caller still has an empty id unless something placed it in such a scope, and on
KDOS only `kdos-appbox` does:

- Plasma starts an application in the login's own cgroup.
- A box's `app-kdos-<box>-<n>.scope` exists only for a pack box created in a login the user owns,
  whose proxy the box's keeper moves under it. Every other box has none.

Every other caller then shares the empty id and one stored answer; see
[Host applications and boxes reach the portals unidentified](../../../../docs/kdos/06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified).
