## About
KDE's terminal and the default one of the session. It is also the terminal panel inside
[dolphin](#port-dolphin) and [kate](#port-kate).

## Flags
- `-D INSTALL_ICONS=ON` — Off by default. Its menu entry's icon, `utilities-terminal`, then resolves under
  every icon theme.
- `-D WITH_LIBSSH=ON` — Import hosts from `~/.ssh/config`, through [libssh](#port-libssh).

## Notes
The session's default terminal and its profiles are set in KDOS's `kdeglobals` and `konsolerc`, not in this
package.
