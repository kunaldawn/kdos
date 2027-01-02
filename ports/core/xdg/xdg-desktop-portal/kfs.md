## About

An application in a sandbox or a box asks a
[portal](../../../../docs/kdos/06-reference/glossary.md#portal) to open a file, capture the screen or
use the camera. This port is the program it asks. It hands each request to the backend that
`kde-portals.conf` names, mostly [xdg-desktop-portal-kde](#port-xdg-desktop-portal-kde).

## Notes

- **Keep `cgroup-app-id.patch` while systemd is off.** Without it no host program has an application
  id. Most still have an empty one and share one stored answer; see
  [known gaps](../../../../docs/kdos/06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified).
- **Keep `camera-leave-pipewire-loop.patch` on musl.** Without it the portal crashes when PipeWire
  restarts, and as it exits.
- **[bubblewrap](#port-bubblewrap) must be there at configure.** Its path is compiled in, for checking
  images and sounds.
