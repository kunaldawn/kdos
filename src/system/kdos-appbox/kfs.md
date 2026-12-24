## About

`kdos-appbox` runs [alien apps]{.idx}: graphical applications that this tree does not compile.
Each one runs in a [box](../../../docs/kfs/17-appendices/glossary.md#box), a rootless
[podman](#port-podman) container of its own. The program does this work:

- it builds the applications from the catalogue it ships;
- it creates and enters their boxes;
- it writes the launchers that make them appear in the Start menu as if they were native;
- it opens files and links in whatever handles them, boxed or native.

One binary does all of this. It looks at the name it was started under and acts on that:

| Name | What it does |
|---|---|
| `kdos-appbox` | Installs and launches applications |
| `kdos-box` | Manages boxes |
| `xdg-open` | Opens files and links |
| any other name | A shim: a link named after an application, which runs it in its box |

The `kdos app` subcommands run it, every generated launcher calls it, and the session's warm-up
calls it at login.

Under KWin, the desktop's window manager, it is also what confines a box. Each box sees a private
runtime directory of its own as `/run/user/<uid>`. That directory holds:

- the tagged Wayland socket that [kdos-boxsock](#port-kdos-boxsock) serves. A Wayland socket is
  the file a program connects to so that it can show windows;
- a bus filtered by [xdg-dbus-proxy](#port-xdg-dbus-proxy). The bus is D-Bus, the channel desktop
  programs send each other messages on;
- the audio sockets.

It never holds the session's Wayland socket (KWin's `wayland-1`) or `bus`.

The program also writes:

- each boxed launcher, under the id KWin gives the box's windows;
- one KWin window rule per box, which tints its title bar in the box's accent;
- a Dolphin service menu that opens a file in a throwaway box;
- the record that brings a session's boxes back at the next login.

Everything it does is described in [kdos-appbox](../../../docs/kdos/04-programs/kdos-appbox.md).

The port has no upstream source, which means there is no archive to download. `build.sh` compiles
the program's own files in this directory together with the sources of four KDOS libraries:
`libkbase`, `libktui`, `libkcolor` and `libkxdg`. The result is one binary that links no library
outside the C library. See
[How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).

## Flags

- `-std=c11` — Compiles the program as ISO C11, the 2011 edition of the C language standard. The
  flag comes after `$CFLAGS` on the command line, so it replaces the tree's `-std=gnu11`.
  `-D_GNU_SOURCE` beside it keeps the POSIX and GNU declarations of musl's headers visible; musl
  is the C library KDOS uses.

## Notes

**Where the binary goes.** The binary goes to `/usr/local/bin`, and so do its two links.
`/etc/profile` puts `/usr/local/bin` ahead of `/usr/bin` in the search path. That order is the
only thing that makes this `xdg-open` answer before the script of the same name from
[xdg-utils](#port-xdg-utils). The port depends on xdg-utils because it uses that script itself:
when it finds no handler at all for a file or a link, it runs the script as `/usr/bin/xdg-open`.
A `PATH` with `/usr/bin` first gets the xdg-utils script for every link a program opens.

The `xdg-open` link belongs to this package rather than to the `fs/` overlay. That way a root
filesystem never holds the link without the binary that answers to it.

**The catalogue.** The catalogue, `/usr/share/kdos/appstore/catalogue`, is data the program reads.
It ships in this package for the same reason as the link. With the file missing:

- `kdos-appbox catalogue`, `install`, `export` and `import` stop with `cannot read the catalogue`;
- Discover's KDOS backend, which asks `kdos-appbox catalogue`, lists no boxed applications.

Editing the catalogue is editing this port, and it rebuilds it.

**The boot scripts.** `run-media.sh` and `mqueue.sh` install as `/etc/init.d/16_run-media.sh` and
`/etc/init.d/16_mqueue.sh`, which `rcS` runs with `start` at every boot. The first makes
`/run/media`, root's at mode `0755`, which every pack and store box with a shared home binds in
when it is created; crun refuses to start a box whose bind source is missing, and `/run` starts
empty. The second mounts the message queue filesystem at `/dev/mqueue`, which podman binds into a
box with `devices = private` and `ipc = shared`, refusing to create the box without it. Both ship
here rather than in `fs/` because a machine updated in place keeps the `rcS` it was installed
with, and takes this package (see
[Mount points that must be right](../../../docs/kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right)).

**Programs it runs.** Three of its `depends` are programs it runs rather than libraries it links:

- `kdos-boxsock`, for every launch's tagged socket;
- `kdos-boxinit`, which every pack box is created with as its init, the first process in the box;
- `xdg-dbus-proxy`, which the box's keeper runs as its bus. The keeper is one process per running
  box, a helper that stays running beside the box for as long as the box does.

Without `kdos-boxinit` the box does not start. Without `kdos-boxsock` or `xdg-dbus-proxy` the box
starts but no application is launched into it, and the launch names the missing program and says
`the application was not started`. There is no unconfined fallback.

`kbuildsycoca6`, KDE's tool that rebuilds its cache of installed applications, is run after the
launchers are written when it is installed. It is not a dependency: without it the Start menu
sees the launchers when kded next rebuilds its cache.

**Where it is built.** The program is built in the work directory, never in `$PORT_SRC`, which is
the program's directory in the repository. A port under `src/` hashes its whole directory and all
of `src/libs` as its recipe. Editing any of the four libraries, or any other, therefore rebuilds
it. See [the recipe hash](../../../docs/kdos/03-architecture/packaging.md#e--the-recipe-hash).
