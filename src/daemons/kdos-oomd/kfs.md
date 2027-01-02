## About

`kdos-oomd` kills the process that starves the machine of memory, before the desktop freezes. The
kernel's own killer acts only when an allocation fails, which can be long after that. How it
chooses, and its socket, are in [kdos-oomd](../../../docs/kdos/04-programs/daemons.md#kdos-oomd).

## Notes

When you rename a program of the session or add one, add it to the protected list in `main.c`. Until
then it can be killed. The list holds process names cut at 15 characters, such as `kwin_wayland_wr`,
and `kdos-oomd --protected` prints it.

The kernel must have PSI. Without `/proc/pressure/memory`, `/etc/init.d/57_oomd.sh` skips the daemon
and only the kernel's killer is left.

[elogind](#port-elogind) is opened at run time and is not a dependency. Without it the daemon still
works, but only root and `wheel` can use the socket.
