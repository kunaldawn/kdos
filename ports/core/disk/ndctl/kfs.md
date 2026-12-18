## About

ndctl is the set of user-space tools and libraries for the kernel's persistent-memory and CXL memory
subsystems. Persistent memory is memory that keeps its contents when the power is off; an NVDIMM is
a memory module of that kind. CXL (Compute Express Link) is a standard for attaching memory devices
to a machine. The port installs three tools:

- `ndctl` manages NVDIMM regions and namespaces.
- `daxctl` manages DAX devices, which give programs direct access to such memory. That includes
  handing device memory to the kernel as ordinary system RAM.
- `cxl` lists and configures CXL memory devices, ports and regions.

Its libraries are `libndctl`, `libdaxctl` and `libcxl`. In KDOS they are what
[libblockdev](#port-libblockdev), configured `--with-nvdimm`, links.

## Flags

- `-Dversion-tag=$version` — Writes the version into `version.h` directly. Without it the build runs
  `tools/meson-vcs-tag.sh`, which asks `git describe` for the version and falls back to the project
  version only when the source is not a git checkout.
- `-Dsystemd=disabled` — Turns off the systemd support, which is on by default. Left on, it makes
  setup require systemd's and udev's pkg-config files, the small files that tell a build where a
  library is. It also installs `ndctl-monitor.service`, `cxl-monitor.service`, the
  `daxdev-reconfigure@.service` template and `90-daxctl-device.rules`, a udev rule whose only
  action is to ask systemd to start that template for a new DAX device. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)),
  so setup would stop at the missing `systemd.pc`, and none of the files would do anything.
- `-Ddocs=enabled`, `-Dasciidoctor=enabled` — Build the manual pages, and build them with
  [asciidoctor](#port-asciidoctor) rather than asciidoc and xmlto. Both are upstream's defaults,
  stated here. With both enabled, a missing `asciidoctor` is a configure error.
- `-Dlibtracefs=enabled` — On by default. Builds `cxl monitor` and `cxl list --media-errors`. Both
  read kernel trace events, the records the kernel writes as chosen points in its code run, through
  [libtracefs](#port-libtracefs) and [libtraceevent](#port-libtraceevent).
- `-Dkeyutils=enabled` — On by default. Builds NVDIMM passphrase management: `ndctl
  setup-passphrase`, `update-passphrase`, `remove-passphrase` and `load-keys`. These commands store
  the keys in the kernel keyring through [keyutils](#port-keyutils).
- `-Dtest=disabled` — Does not build or install the test programs. This is upstream's default as
  well.
- `-Dbashcompletiondir=/usr/share/bash-completion/completions` — Says where the completion for the
  three tools goes, so that bash can finish their commands when you press Tab. Left empty, meson
  asks bash-completion's pkg-config file and falls back to the same directory. With the directory
  named, the result does not depend on that lookup.

## Patches

- `strerror.patch` — In `util/help.c`, replaces the two `strerror_r(errno, sbuf, sizeof(sbuf))` calls whose result is printed with `%s`, and their buffers, with `strerror(errno)`. The code expects the GNU `strerror_r` of glibc, which returns the message as a `char *`. musl, the C library KDOS uses, has only the POSIX `strerror_r`, which returns an `int` and writes the message into the buffer.
