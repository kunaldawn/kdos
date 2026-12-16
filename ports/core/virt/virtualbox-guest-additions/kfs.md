## About

[virtualbox-guest-additions]{.idx} is the user-space half of VirtualBox's Guest Additions, built
from the VirtualBox source. The kernel half is the kernel's own: [linux](#port-linux) builds
`vboxguest`, the guest device, `vboxsf`, the shared-folder filesystem, and `vmwgfx`, the driver of
the VMSVGA graphics controller, so no module is built here.

The init script `58_vboxservice` starts two daemons, only in a VirtualBox guest. `VBoxService`
keeps the guest's clock with the host's, gives the host the guest's name, addresses, OS and
logged-in users as guest properties, answers the host's guest control, and mounts the shared
folders marked *Auto-mount* at `/media/sf_<name>`, owned by root and the group `vboxsf`, which
`postinstall.sh` creates and puts the desktop account in, the one the root's `passwd` numbers
1000 (`kdos` in the image, the owner on an installed machine). `VBoxDRMClient`, started only on the
VMSVGA controller, tells the host the guest can follow its window, so *Auto-resize Guest
Display* is offered, and hands each size the host asks for to `vmwgfx`, which reports it to KWin
as the output's preferred mode, as QEMU's virtio GPU does. None of this has been run in a
VirtualBox guest; see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-virtualbox-guest-has-no-drag-and-drop-or-seamless-mode).

The session half is `VBoxClient --clipboard`, which `/etc/xdg/autostart/vboxclient.desktop` starts
at every login through `/usr/libexec/vboxclient-session`. That script starts nothing where there is
no `/dev/vboxuser`, which only a VirtualBox guest has. `mount.vboxsf` mounts a shared folder by
hand (`mount -t vboxsf <name> <dir>`), and `VBoxControl` reads and writes guest properties.

## Flags

- `--only-additions` — `configure` checks only the toolchain, kBuild and `makeself` and writes
  `VBOX_ONLY_ADDITIONS`, instead of looking for every library the VirtualBox host needs.
- `--disable-kmods` — no kernel modules; the kernel's own drivers are used.
- `--with-kbuild=/usr/share/kBuild` — `configure` takes `kmk` from
  `<dir>/bin/linux.amd64` when it is there, and otherwise from `PATH`. The source tree's own
  `kBuild/bin` holds prebuilt glibc binaries that cannot run here; naming the installed
  [kbuild](#port-kbuild)'s directory, which has no `bin`, sends it to `/usr/bin/kmk`.
- `--nofatal` — a check that fails, such as the one for `makeself`, which only packs upstream's
  `.run` installer, does not stop `configure`.
- `VBOX_ONLY_ADDITIONS=1` — `kmk` builds the Guest Additions alone.
- `VBOX_NO_LEGACY_XORG_X11=1` — no X.Org video and mouse drivers: there is no X.Org server.
- `VBOX_WITH_PAM=` — no `pam_vbox` module, which logs a person in with credentials the host
  passes.
- `VBOX_WITH_TESTCASES=` — no test programs.
- `VBOX_WITH_ADDITIONS_SHIPPING_AUDIO_TEST=` — no `VBoxAudioTest`, the audio test tool upstream
  ships with the Guest Additions, which would need ALSA's headers to build and is of use only to
  VirtualBox's own test runs.
- `TOOL_YASM_AS=yasm` — assemble with [yasm](#port-yasm) from `PATH`, not from a tools directory
  upstream's build machines have.
- `VBOX_PATH_DOCBOOK_DTD=/usr/share/xml/docbook/xml-dtd-4.5` — where
  [docbook-xml](#port-docbook-xml) keeps the DocBook 4.5 DTD. IPRT compiles the help text of its
  ISO maker from a DocBook manual page, which [libxslt](#port-libxslt)'s `xsltproc` turns into a C
  header with `--nonet`; upstream's default is Debian's path.
- `VBoxService_INCS.linux=/usr/include/utmps` — with `VBoxService_LIBS.linux`: `VBoxService`
  reads the logged-in users through [utmps](#port-utmps), because musl's utmpx functions are stubs
  and it would report nobody.
- `KBUILD_VERBOSE=2` — `kmk` prints each command it runs under its one-line summary, so the build
  log shows the compiler and linker lines a failure needs.

## Notes

Each `kmk` variable on the command line overrides the makefiles' own assignment, so the build
needs no `LocalConfig.kmk` in the source tree. `build.sh` unsets `GNUMAKEFLAGS` before `kmk`
runs, for the reason in [kbuild](#port-kbuild)'s notes.

The Guest Additions build their own copy of IPRT, VirtualBox's runtime, and link it statically
into each program, with VirtualBox's own compiler flags: the tree's `CFLAGS` and `LDFLAGS` do not
reach it. The build also compiles the OpenSSL VirtualBox carries in `src/libs`, which no shipped
program links. The programs need no C++ runtime, because IPRT supplies `new` and `delete`, and
link the C library and nothing else from the system, but `VBoxControl`, which also links
[zlib](#port-zlib), and `VBoxService`, which links utmps. VirtualBox's templates compile with `-g`
and strip only into the `.run` installer upstream packs, so `build.sh` strips the debug
information from the installed programs; they are linked with `-z relro` and without `-z now`,
which the package lint reports as a warning. Every program includes
`include/iprt/linux/symvers.h`, which pins glibc symbol versions and undefines `_FORTIFY_SOURCE`;
`musl.patch` keeps the pins to glibc.

`VBoxClient` loads libX11, libXt, libXmu, libXrandr and libwayland-client with `dlopen()` rather
than linking them, so the package's recorded needs name none of them, and the recipe names
`wayland` in `runtime`. `--session-type=wayland` in `vboxclient-session` takes the Wayland
clipboard at once. Left to detect the session, `VBoxClient` connects to both the Wayland and the X
display, finds both in a Plasma session, and chooses Wayland only because `DESKTOP_SESSION` names
Plasma. It shares the clipboard through `ext_data_control_v1`, which KWin offers to every client
that is not sandboxed. Its drag and drop and seamless mode exist only for
X11 and are not started. Guest control authenticates a host's request through PAM, which IPRT also
loads with `dlopen()`; `pam` is in `runtime` for that.

`/dev/vboxuser` is mode 0666 by `60-vboxguest.rules`, as upstream's installer makes it: every
session's `VBoxClient` opens it. Without the rule both device nodes are root's, `0600`.
