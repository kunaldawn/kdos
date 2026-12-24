## About

kde-inotify-survey watches the kernel's inotify limits. inotify is the kernel feature that tells
a program when a file or directory changes. Each thing a program asks to be told about is a
watch, and the kernel caps how many watches and inotify instances one user may hold.

An exhausted limit leaves file managers, Baloo and editors blind to changes. This port has two
parts:

- A kded module, a small background component of the Plasma session. It notices when the
  per-user watch or instance limit is close to exhausted and raises a notification that offers
  to increase it.
- The `kde-inotify-survey` command, which prints which processes hold the watches.

## Flags

- `-include sys/types.h` — Added to `CXXFLAGS`. It makes the compiler read `<sys/types.h>`
  before every source file. `src/survey/entries.h` uses `uid_t` and includes nothing that
  declares it on musl, the C library KDOS is built on. musl's C++ and Qt headers do not bring in
  `<sys/types.h>` as glibc's do, so without the flag `entries.cpp` stops on
  `'uid_t' does not name a type`.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, which kpkg's
  English-only rule would remove from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the warnings that CMake, the build system, prints for the project's own
  developers.

## Notes

Raising a limit changes a kernel setting, and it goes through a KAuth helper,
`kded-inotify-helper`. [kauth](#port-kauth) starts the helper as root over the system bus after
polkit, the service that decides who may perform a privileged action, allows the action
(`auth_admin` for an active session).

The helper writes `/etc/sysctl.d/50-kde-inotify-survey-max_user_watches.conf` or
`…-max_user_instances.conf` and runs `/usr/sbin/sysctl --system`, the `--system` form that
[procps-ng](#port-procps-ng)'s `sysctl` understands. `sysctl` is the program that sets kernel
parameters.

The raised value survives a restart because the boot script `/etc/init.d/10_sysctl.sh` runs the
same `sysctl --system`, which reads `/etc/sysctl.d` before `/etc/sysctl.conf`. A boot that
applied `/etc/sysctl.conf` alone would lose it.

The module runs inside `kded6` from [kded](#port-kded), which the Plasma session starts, so
nothing is watched outside a session.
