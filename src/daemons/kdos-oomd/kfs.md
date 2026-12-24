## About

`kdos-oomd` kills the process that is starving the machine of memory before the desktop freezes.
It is a daemon, a program that runs in the background. The kernel has an out-of-memory killer of
its own, but that one fires only when an allocation fails, which on a machine with swap can be
long after the session stopped responding.

The daemon waits for the kernel to tell it that programs are stalling for want of memory. It
writes a trigger into the kernel's memory-pressure file (Pressure Stall Information,
[PSI](../../../docs/kdos/06-reference/glossary.md#psi)), `/proc/pressure/memory`, and
sleeps until the kernel reports a stall. A stall alone kills nothing; memory must also be short:

- `MemAvailable` at most a tenth of `MemTotal`, or
- `MemAvailable` at most a quarter of `MemTotal` with swap exhausted (`SwapFree` at most 2% of
  `SwapTotal`).

It then kills one process, chosen by these rules:

- first, the largest process in a box over its declared memory budget;
- otherwise, preferably a boxed one;
- never KWin, plasmashell, the login, the audio session or the other programs the session is made
  of.

It frees the victim's memory at once with `process_mrelease()`. It scans for a victim at most
once every ten seconds, counted from a firing that finds memory short. How it chooses, and its
socket, are in [kdos-oomd](../../../docs/kdos/04-programs/daemons.md#kdos-oomd).

The port is KDOS's own C, with no upstream source. `build.sh` compiles `main.c` with the sources
of `libkbase` and `libkproc` and nothing else. The daemon reads the process table from `/proc`
itself. `libkproc` does two jobs for it: it names the box a process belongs to, by walking its
parent chain up to podman's `conmon`, and it moves the `/proc` root for the `--fixture` mode,
which points every `/proc` read at a recorded tree. See
[How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).

## Notes

The daemon needs PSI in the kernel. `/etc/init.d/57_oomd.sh` skips it at boot when
`/proc/pressure/memory` is not writable, and the machine then has only the kernel's own killer.

It is installed under one name only, with no client link. Its socket, `/run/kdos-oomd.sock`,
answers `ping`, `status` and `protected` from three kinds of caller: root, members of `wheel`,
and a user with an active session at the machine. Nothing in the protocol names a process.
`kdos-oomd --explain <user>` says which of the three admits a user.

The daemon learns whether a session is active from elogind's answer, `sd_uid_get_state()`. It
does not link `libelogind.so.0` from [elogind](#port-elogind) at build time. It opens the library
when the first caller outside root and `wheel` connects. elogind is therefore not a dependency:
without it the daemon still starts and kills, and only that third tier is closed.

The protected programs are matched by process name, against a list compiled into `main.c`. Any
name that begins with `pipewire` is protected as well. A process name is the executable's name
cut at 15 characters, so each entry is the cut form (`kwin_wayland_wr`, `kscreenlocker_g`,
`polkit-kde-auth`); `kdos-oomd --protected` prints the list. A session program that is renamed,
or a new one added to the session, is a candidate victim until the list names it. Any other
process is spared only when its `oom_score_adj` is -500 or lower, a value only root can set and
which its children inherit.
