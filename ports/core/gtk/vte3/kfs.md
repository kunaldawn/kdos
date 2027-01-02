## About
VTE is GNOME's terminal widget, built here for both GTK 3 and GTK 4. [geany](#port-geany),
[virt-manager](#port-virt-manager), [remmina](#port-remmina) and [qemu](#port-qemu)'s GTK window use it;
[Konsole](#port-konsole) does not.

## Flags
- `--wrap-mode=nodownload` — Builds simdutf and fast_float from the tarball's copies, and downloads nothing.
- `-Dgnutls=true` — Without it every terminal opens with a warning that its history is written to disk
  unencrypted.
- `-Dicu=true` — Character sets other than UTF-8.
- `-D_systemd=false` — On by default, it puts each child program in a systemd scope.
- `-Dapp=false` — No test terminals; they are on by default.
- `-Dglade=false` — Glade is not a port.

## Patches
- `fix-W_EXITCODE.patch` — Defines `W_EXITCODE`, which musl's `<sys/wait.h>` lacks.
