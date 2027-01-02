## About

turnstile starts a user's services at the first login and stops them at the last logout. It also
makes `/run/user/<uid>`. The services are in
[Session](../../../../docs/kdos/03-architecture/session.md#the-users-services).

## Flags

- `-Dmanage_rundir=true` — [elogind](#port-elogind) is patched not to make the runtime directory.
  Without this nobody does, and KWin does not start.
- `-Dstatedir=lib/elogind` — Read the `linger` directory that `loginctl enable-linger` writes.
- `-Ddinit=disabled`, `-Drunit=disabled` — The backend is the `ksvc` script in `fs/`.
- `-Dlibrary=disabled` — No port uses the client library.

## Notes

- **`turnstiled.conf` is deleted** because the one in `fs/` sets `backend = ksvc`. A copy in the
  package would be installed over it. The built-in backend is `dinit`, so every login would then
  fail to start services.
- **A backend that never reports ready** holds each login for `login_timeout` seconds.
- **`rundir-mounts.patch`.** Without it the last logout deletes the files of every box that is still
  mounted in the runtime directory.
- **`session-socket-cloexec.patch`.** Without it any program left from the session keeps the login
  open, and the services never stop.
- **`stopping-manager-readiness.patch`.** Without it, a login right after a logout starts Plasma on
  a bus that is stopping, and the screen stays black.
- **`linger-stop-on-term.patch`.** Without it a lingering user holds every shutdown for sixty
  seconds.
- **`/etc/pam.d/turnstiled`** is upstream's. It must keep `pam_limits`, or PipeWire gets no real-time
  priority.
- The last three patches are to be offered upstream.
