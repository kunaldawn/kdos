## About

`kdos-boxinit` is process 1 inside a pack box and a store box, in place of distrobox's init.
Process 1 is the first process a container starts, and the container lives only as long as it
does. The two kinds of box are explained under
[box](../../../docs/kdos/06-reference/glossary.md#box) in the glossary.

In order, `kdos-boxinit`

1. writes a user and group matching yours into the box, and creates the home directory;
2. writes the box's `xdg-open` and `asound.conf`, so links and sound reach the host;
3. sets the search path and `HOME`;
4. prints the `container_setup_done` marker the launcher waits for;
5. stays alive, reaping orphaned processes.

What each step is for is in [The box](../../../docs/kdos/03-architecture/packs-and-boxes.md#the-box).

The same program, run as `kdos-boxinit --launch <uid> <gid> <pid>[,<pid>…] <program> …`, starts
one application in a box with a process namespace of its own. kdos-appbox runs it as the box's root
for every launch into such a box, with the box's four tray pids. It makes the application's process
with `clone3()` at the first of those pids no process holds, takes your gid and uid in it, runs the
application and exits with its status. The pids, and why a tray icon needs them, are in
[The tray pids](../../../docs/kdos/04-programs/kdos-appbox.md#the-tray-pids).

The package installs one file, `/usr/libexec/kdos/kdos-boxinit`. It is not run on the host.
[kdos-appbox](#port-kdos-appbox) bind-mounts it read-only into the box at
`/usr/libexec/kdos-boxinit`, which makes the host's file visible inside the box, and names it as
the container's entrypoint, the program the container starts with. See
[What a pack box is created with](../../../docs/kdos/04-programs/kdos-appbox.md#what-a-pack-box-is-created-with).
A store box is created the same way over its image. Only a development box that distrobox makes
from somebody else's image runs distrobox's own init.

## Flags

- `-static-pie` — Links a static, position-independent executable. Static means the binary
  carries all the library code it needs and asks for no loader, the program that finds a binary's
  shared libraries when it starts. The binary comes from the host but runs inside a box whose
  `/usr` is Debian's, and a binary linked against the host's musl would look there for its loader
  and not find it.
- `-I"$LIBS/libkbase"`, `"$LIBS"/libkbase/*.c` — Compiles libkbase into the binary. It is the one
  library the program uses; see
  [How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).
  The search path the program exports is libkbase's `KB_BOX_PATH`. kdos-appbox puts the same
  string in front of every command it runs through `podman exec`, because `podman exec` does not
  inherit process 1's environment. One definition keeps the two from disagreeing.
- `-std=gnu11`, `-D_GNU_SOURCE` — The first names the C dialect, which the tree's `CFLAGS`
  already names. The second is the macro that exposes the C library's GNU and POSIX extensions.
- `-O2`, `-Wall`, `-Wextra` — The tree's optimisation level, named again, and the compiler's
  common and extra warnings.

## Notes
It is a process 1, with process 1's obligations. If it exits, the container goes with it.
It must also keep reaping: a process that has exited stays in the kernel's process table as a
zombie until its parent collects it, and orphaned processes fall to process 1. If it stops
reaping, every application that exits leaves a zombie until the process table fills.

As `--launch` it is not process 1: it is the exec podman waits for, and stays as the
application's parent, passing on `SIGTERM`, `SIGHUP`, `SIGUSR1` and `SIGUSR2`. Its child drops
`CAP_CHECKPOINT_RESTORE` from its bounding set before it takes your ids, and exits 126 rather than
run the program as root when it cannot take them.

The pid is named through `clone3()`'s `set_tid`, which needs `CAP_CHECKPOINT_RESTORE` in the user
namespace that owns the box's process namespace and nothing else: no writable `/proc/sys`. The
kernel takes the pid in the same call that makes the process, so no other process of the box can
take it in between, and answers `EEXIST` while a process holds it, which moves the launch to the
next pid. A refusal of another kind (`EPERM` without the capability, `ENOSYS` under a seccomp
filter that blocks `clone3()`, as Docker's default one does) falls back to a plain `fork()` with a
warning. The child of a raw `clone3()` is not `fork()`'s: the C library's record of the thread is
still the parent's, so the child makes system calls and the exec and calls nothing that reads it.

It runs as the box's root. It takes the box's name and the account it writes from its
environment: kdos-appbox passes `KDOS_BOX`, `KDOS_BOX_USER`, `KDOS_BOX_UID`, `KDOS_BOX_GID` and
`KDOS_BOX_HOME` when it creates the box. `KDOS_BOX_SHELL` is read too, but nothing passes it, so
the account's shell is `/bin/bash`. It runs no shell and builds no command line from those values.

`container_setup_done`, printed unbuffered on standard output, is the contract with the launcher,
which reads it out of podman's log. It is printed only after the account records are written.
Printed earlier, it would let a launch run a program in a box that has no such user yet.
