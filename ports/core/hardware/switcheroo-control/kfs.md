## About

switcheroo-control is for machines with more than one GPU (graphics processor), such as a laptop
with a discrete graphics card beside the one built into the processor. It is a small service on
the system bus, the D-Bus message bus that serves the whole machine, under the name
`net.hadess.SwitcherooControl`. It tells a launcher three things: which GPUs the machine has, which
of them is discrete, and which environment variables start a program on each. KIO's "run on the
discrete GPU" and `switcherooctl launch` read it.

The port also installs two files for udev, the service that reacts to hardware appearing:

- a udev rule that tags each discrete GPU. For amdgpu, nouveau and xe cards it runs a small probe
  that asks the kernel driver through [libdrm](#port-libdrm);
- a hardware-database file that names Intel's GPUs.

The probes are why the port is built in `42_graphics` rather than with the other hardware services
in `41_system`.

## Flags

- `-Dsystemdsystemunitdir=/usr/lib/systemd/system` — The directory where upstream installs its
  systemd unit. Left empty, meson asks `systemd.pc` for the directory and stops, since KDOS has no
  systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
  With the directory named, the unit is installed there and `build.sh` deletes it from the package.
- `-Dhwdbdir=/usr/lib/udev/hwdb.d`, `-Drulesdir=/usr/lib/udev/rules.d` — The directories where the
  hardware-database file (`30-pci-intel-gpu.hwdb`) and the rule (`30-discrete-gpu.rules`) go. They
  are named directly rather than read from `udev.pc`.
- `-Dlibdrm=enabled`, `-Dlibdrm_amdgpu=enabled`, `-Dlibdrm_nouveau=enabled`, `-Ddrm_xe=enabled` —
  Build the three probe programs, `switcheroo-control-check-discrete-amdgpu`, `-nouveau` and `-xe`.
  Each option is `auto` upstream, which builds a probe only when its library or header is found.
  `enabled` makes each a requirement, so the build stops when one is missing.
- `-Dgtk_doc=false`, `-Dtests=false` — Build no API documentation and run no tests. Both are
  upstream's defaults.

## Notes

`/etc/init.d/44_switcheroo-control.sh` is the boot script that `build.sh` writes into the package.
It starts the daemon under the supervisor only on a machine with two or more GPUs. To count them,
it looks at the `card*` entries under `/sys/class/drm` that have a `device`, and skips the
connector entries, whose names contain a dash. With one GPU there is nothing to choose between,
and the service skips (see
[Services that skip themselves](../../../../docs/kdos/02-user-guide/administration.md#services-that-skip-themselves)).
