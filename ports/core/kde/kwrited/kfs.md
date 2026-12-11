## About

kwrited receives the messages that `write` and `wall` send to a user and shows each one as a
desktop notification. `write` prints a message on another user's terminal, and `wall` prints one
on the terminal of every logged-in user.

To be reached by them, kwrited opens a pseudo-terminal, which is a terminal that exists only in
software. It registers that terminal in utmp, the system's record of who is logged in and on which
terminal, as one of the user's logins. A program writing to every terminal of that user then
writes to it too.

Plasma starts kwrited from the XDG autostart entry `kwrited-autostart.desktop`, which asks for
startup phase 1 (`X-KDE-autostart-phase=1`).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compile none of the interface translation catalogues in `po/`,
  the files that hold the interface text in each language. kpkg removes every non-English
  catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D BUILD_AS_EXECUTABLE=ON` — Build kwrited as the program `/usr/bin/kwrited` rather than as a
  kded module, a plugin loaded into KDE's background service. The configure forces this whenever
  [kpty](#port-kpty) lacks libutempter, as the `kpty` port does. Naming the flag keeps the package
  the same shape when the kpty it builds against has utempter, where the default is the module.
  See Notes.
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Notes

With libutempter, [kpty](#port-kpty) registers a terminal through utempter's helper and kwrited can
be a kded module. The `kpty` port is built without utempter, so kwrited is a program of its own,
`/usr/bin/kwrited`.

Upstream's install makes that program setuid root (`chown root`, `chmod u+s`) so that it can write
its utmp entry. A setuid-root program runs with root's rights whoever starts it. `build.sh` clears
the setuid and setgid bits after the install. The reason is that kpty writes the entry with the C
library's `pututxline()`, which in musl, the C library KDOS uses, does nothing. The bit would make
kwrited a setuid-root program and register nothing.

The result is that kwrited runs and receives no message: `wall` from [util-linux](#port-util-linux)
reads the utmp records through [utmps](#port-utmps), and kwrited's terminal is not among them.

kwrited can receive messages once kpty writes its records through utmps. `utmps-utmpd` accepts a
record only from root or from a client running with the daemon's own group. kwrited then needs its
setuid bit, or a setgid bit for that group, and the list of
[setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries) names
it.
