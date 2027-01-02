## About
kdos-boxsock gives each launcher of a box its own [Wayland socket]{.idx}, and has KWin mark every window that
comes through it. KWin reads the mark for the box's permissions, its title-bar colour and its badge.

[kdos-appbox](#port-kdos-appbox) starts one for each launcher, because it cannot hold the socket open itself.
Its arguments and exit codes are in [The daemons](../../../docs/kdos/04-programs/daemons.md#kdos-boxsock).

## Notes
- **Check the box name with libkbase's `kb_name_ok`.** A rule of its own could accept a name that kdos-appbox
  does not.
- **Keep the `#ifndef` around `_GNU_SOURCE` in `main.c`.** The command line defines it too, and
  `testing/selftest.sh` turns the warning into an error.
- **The socket's path must fit in 108 bytes.** A longer box name is refused. Do not shorten the name: the box
  would not find its socket.
- **A launcher id may differ from its box's name by one part after a dot, no more.** The id is the window's
  identity in the Task Manager and in KWin's rules.
- **The lock stays outside the box's private directory.** Inside, a program in the box could take it and
  stop the socket.
