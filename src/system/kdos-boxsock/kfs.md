## About

kdos-boxsock gives each launcher of a box its own [Wayland socket]{.idx}, so KWin always knows
which box a window comes from. It

1. binds the socket in the box's private runtime directory, `$XDG_RUNTIME_DIR/kdos/box/<box>/`;
2. hands it to KWin through the `security-context-v1` protocol, tagged with the launcher's id as
   the app id, the box as the instance id and the engine `io.kdos.appbox+private` or
   `io.kdos.appbox+tagged`;
3. prints `ready <path>`;
4. stays alive, holding the descriptor that keeps the tag valid.

Every client that connects on that socket is tagged by KWin itself and never sees the tag, so it
cannot forge or drop it. KWin's sandbox filter and its grants (read by the instance id from the
box's profile), the window's application id, the box's title-bar colour rule and the sandbox badge
all read that tag.

`kdos-appbox` starts one before it runs a launcher in a box and points the program's
`WAYLAND_DISPLAY` at the socket. When kdos-boxsock prints `error <reason>` instead, the box does
not start and the reason is what the person sees.

It is a program of its own for two reasons: `kdos-appbox run` replaces itself with the container
command, so it cannot hold the descriptor for the box's lifetime, and `kdos-appbox` links no
Wayland library. It is box infrastructure beside `kdos-appbox` and the boxes' init, and links no
toolkit. Its arguments, its lock and its exit codes are in
[The daemons](../../../docs/kdos/04-programs/daemons.md#kdos-boxsock).

## Notes

- **It compiles in libkbase and links `wayland-client`.** The build compiles `main.c` with the
  protocol code `wayland-scanner` generates and `src/libs/libkbase/*.c`, for `kb_name_ok`, the one
  name rule `kdos-appbox` checks a box name with; a private copy could accept a name the box was
  never created under.
- **The protocol comes from wayland-protocols' `staging/` directory**, found through
  `pkg-config --variable=pkgdatadir wayland-protocols`. The scanner writes the client header and
  the `private-code` glue into the work directory, and `-I.` is what lets `main.c` include the
  header.
- **The compile line passes `-std=gnu11 -D_GNU_SOURCE`**, which libkbase's sources need, as every
  program that compiles them passes. `main.c` defines `_GNU_SOURCE` itself as well, guarded by
  `#ifndef`, so the define on the command line is not a second definition under
  `testing/selftest.sh`'s `-Werror`.
- **The socket's path has to fit a Unix socket address**, 108 bytes:
  `$XDG_RUNTIME_DIR/kdos/box/<box>/wl[.<stem>]@<display>`. A box name long enough to overflow it
  is refused with that reason rather than bound under a shortened name the box could not find.
- **A launcher id differs from its box's name by at most one dot-separated component.** It is the
  box's name itself, the box's name plus one more component (a box with several launchers), or the
  box's name less its last component (a throwaway box, `<launcher-id>.tw<n>`, whose windows are its
  application's). A launcher id further from its box is refused, because the id is the window's
  identity in the Task Manager and KWin's rules.
- **The lock is outside the private directory**, at `$XDG_RUNTIME_DIR/kdos/box/.<box>.wl…lock`,
  so nothing running in the box can take it and keep the socket from being served.
