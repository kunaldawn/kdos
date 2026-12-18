## About

turnstile is the part of `systemd --user` that Plasma needs, and nothing else. It starts a
user's background services when that user first logs in and stops them when the user has logged
out everywhere.

Its daemon, `turnstiled`, counts each user's logins across SDDM, the text consoles and anything
else that runs the PAM module `pam_turnstile`. PAM is the library a login program uses to check a
password and set a session up, through modules listed in a configuration file.

- At the first login `turnstiled` creates `/run/user/<uid>`, the user's runtime directory, and
  starts that user's service manager through a *backend*.
- At the last logout it stops the services and removes the directory, unless the user lingers,
  which means the user's services are kept running after logout.
- The PAM module holds the login until the backend reports its services ready, then exports
  `XDG_RUNTIME_DIR` and `DBUS_SESSION_BUS_ADDRESS` into the session.

On KDOS the backend is `ksvc`, the script `/usr/lib/turnstile/ksvc`, which runs the scripts in
`/etc/kdos/user-services/` under `ksvc`, the KDOS program that supervises services. Those scripts
look after:

- the session bus at `$XDG_RUNTIME_DIR/bus`;
- the account's `ssh-agent`;
- PipeWire, WirePlumber and `pipewire-pulse`;
- `mpd` once it is configured;
- the user's timers;
- the stop of the user's boxes at the last logout.

Every account from uid 1000 gets them, and so does `plasma-setup`, the system account the
first-boot wizard runs in. The greeter's `sddm` account gets the session bus alone, and other
system accounts get nothing.

Both the backend script and `/etc/turnstile/turnstiled.conf` come from the tree's `fs/` overlay,
not from this port. `turnstiled` itself runs as root under `ksvc` from an init script. See
[No systemd init, units or service manager](../../../../docs/kdos/01-philosophy/principles.md#no-systemd-init-units-or-service-manager).

## Flags

- `--libexecdir=/usr/lib` — Sets the directory for helper programs. `turnstiled` runs a backend
  named `<backend>` as `<libexecdir>/turnstile/<backend>`, so the KDOS backend is
  `/usr/lib/turnstile/ksvc`.
- `-Ddinit=disabled`, `-Drunit=disabled` — Installs neither upstream backend nor its
  configuration. KDOS runs neither service manager; its backend is the `ksvc` script.
- `-Dmanage_rundir=true` — Compiles in `manage_rundir = yes`. With it `turnstiled` creates
  `/run/user/<uid>` at a user's first login and removes it at the last, and the PAM module
  exports `XDG_RUNTIME_DIR`. [elogind](#port-elogind) is built not to manage the directory, so
  turnstile is its one owner. Without this flag, and with elogind's runtime-directory code
  patched out, a login gets no runtime directory and KWin, the greeter's included, does not
  start. Lingering also works only with it on.
- `-Dstatedir=lib/elogind` — Sets the state directory, relative to `/var`, whose `linger`
  subdirectory `turnstiled` reads. A file named after a user there keeps that user's services
  running after the last logout (`linger = maybe`). elogind writes
  `/var/lib/elogind/linger/<user>` when `loginctl enable-linger` runs, so this flag makes the
  two read the same directory. turnstile keeps nothing else there.
- `-Dlibrary=disabled` — Builds no `libturnstile`, the client library for asking `turnstiled`
  about sessions. Nothing in the tree links it.
- `-Dman=true` — Builds the manual pages `turnstiled(8)`, `pam_turnstile(8)` and
  `turnstiled.conf(5)` with [scdoc](#port-scdoc).

## Patches

The last logout's clear of the runtime directory leaves every mount point in it alone
(`rundir-mounts.patch`). KDOS's pack daemon composes each box's root as an overlay, a file system
made of layers, under `/run/user/<uid>/kdos/boxes/<box>/root`. The overlay's upper directory is
the box's persistent state in the user's home. A clear that descended into the overlay would
write a whiteout, the marker that records a deletion, for every file of the box.

A login that arrives while the previous manager is stopping waits for that manager to exit and
for the next one to report ready (`stopping-manager-readiness.patch`). Upstream releases it on
the stopping manager's readiness when that manager was still coming up as the last session
closed. SDDM's automatic login after `loginctl terminate-user` lands there: Plasma starts on
the session bus that is being stopped, `kded6` and `plasmashell` lose it, and the screen stays
black. The same patch closes a stopped manager's unreported readiness pipe when the next one
starts, since an event on it would otherwise make `turnstiled` exit. The patch is to be offered
upstream.

`session-socket-cloexec.patch` opens the connection `pam_turnstile` makes to `turnstiled`, which
is the login, close-on-exec. A close-on-exec connection is closed in any program its holder
starts, so that program does not inherit it. `turnstiled` counts a login as ended only when the
last copy of that connection closes. Without the flag every program the PAM caller executes
inherits one: SDDM's session, Plasma and every process started from it, a box's
`kdos-appbox keeper`, `conmon` and `podman exec` included. A box or any other process from the
session still running at Log Out then holds the login open, and the last logout never stops the
user services or clears `/run/user/<uid>`.

With the flag only the PAM caller holds the login. `sddm-helper` opens the PAM session and then
forks and executes the session, and closes the PAM session when the session process exits.
util-linux `login` opens it, forks the shell and closes it when the shell exits. A PAM caller
that executes the session in its own process, with no parent left to call `pam_close_session`,
would end the login at once; no PAM stack on KDOS that loads `pam_turnstile` belongs to one. The
X server probe socket the module opens is made close-on-exec as well. The patch is to be offered
upstream.

`turnstiled` stops a lingering user's service manager when it is itself told to stop
(`linger-stop-on-term.patch`). On `SIGTERM` it closes every login's connections and exits once
every manager has been reaped. Closing the connections stops only a login that does not linger,
and a lingering user with no login has no connection to close, so upstream never signals that
user's manager and waits on it until it is killed. At shut down `rcK` stops `65_turnstiled` with
a grace of sixty seconds: without the patch a lingering user makes every shut down sit out the
whole grace, after which the user's services are killed by `killprocs` with none of their own
stops run. With it the backend's `stop` runs for that user as at a last logout, and `turnstiled`
exits once it returns. The patch is to be offered upstream.

## Notes

The recipe deletes `/etc/turnstile/turnstiled.conf`, which the build generates from its options.
KDOS's own copy is in `fs/` and sets `backend = ksvc`, `manage_rundir = yes`,
`export_dbus_address = yes` and `linger = maybe`. A copy in the package would be installed over
it, because packages are installed after `fs/` is synced.

`default_backend` is not passed. It changes only the generated file, and `turnstiled`'s own
built-in backend is `dinit` whatever the build says. Without KDOS's file every login would
therefore try to run a `dinit` backend that does not exist. The runtime-directory default does
reach the daemon, through `-Dmanage_rundir=true`.

`/etc/pam.d/turnstiled` is upstream's. It is the PAM stack of the session `turnstiled` opens for
the user's service manager. It includes `pam_elogind`, so elogind sees that session. It also
includes `pam_limits`, so the realtime and memory-lock limits in `/etc/security/limits.d` reach
PipeWire, which the backend starts inside it, and not only the login shell.

`turnstiled` waits for the backend's readiness report for at most `login_timeout` seconds. It
then ends the user's service manager and closes the user's session connections. A backend that
never reports ready therefore shows up as a login that hangs for that long and then has no user
services.
