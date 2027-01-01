## About

The [Linux kernel]{.idx} is the core of the operating system: the program that starts first,
drives the hardware and runs every other program. This port builds the kernel KDOS boots.

The kernel has thousands of build options, called symbols. KDOS keeps its whole configuration in
one file beside the recipe, `kdos.config`, in the minimal form `make savedefconfig` writes. That
form lists every symbol whose value differs from the kernel's default. The file also spells out
the hardening settings, even where they equal the default.

`build.sh` copies the file to `.config`, the name the kernel build reads, and lets
`make olddefconfig` fill in every other symbol from its default. It then refuses to build a
kernel that differs from what the file says. Two pages of the KDOS book go further:

- [The kernel configuration](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-kernel-configuration)
  describes the three checks and the way to change the file without losing settings.
- [The kernel](../../../../docs/kdos/03-architecture/security-model.md#the-kernel) says what the
  hardening lines remove.

The package installs three things:

- the kernel as `/boot/vmlinuz-kdos`, with its `System.map`, the list of the addresses of
  the kernel's functions and variables;
- the modules under `/lib/modules/<version>`. A module is a part of the kernel, such as a
  driver, kept in its own file and loaded when it is needed;
- the kernel's user-space API headers under `/usr/include`, the C header files a program
  compiles against to call the kernel.

Those headers are the same files the bootstrap's Linux API headers step wrote from the same
source, and this package adopts them.

Nothing boots `/boot/vmlinuz-kdos` where it lies. `70_image` copies it into the ISO. On an
installed machine, `kdos-bootctl deploy` copies it into the root slot's directory on the ESP,
the EFI System Partition, which is the partition the machine's firmware reads boot files from.
A [root slot](../../../../docs/kdos/06-reference/glossary.md#root-slot) is one of the two root
filesystems, A and B, on an installed disk.

The package also carries one module the kernel tree does not have: [v4l2loopback]{.idx}. It makes
virtual video devices: a program writes frames into one, and every other program reads it as a
camera. The module is built from its own tarball, the recipe's second source, against this
kernel's tree in the same build. So it is signed with the same key, and it is installed as
`/lib/modules/<version>/updates/v4l2loopback.ko.zst`. Its control program and udev rule are the
[v4l2loopback-utils](#port-v4l2loopback-utils) port, built from the same tarball. Nothing loads
the module at boot. OBS Studio's virtual camera loads it through `pkexec modprobe`, and how to
load it by hand is in
[Media, colour and time](../../../../docs/kdos/02-user-guide/administration.md#media-colour-and-time).

It carries a second module from outside the tree as well: `wl`, [Broadcom's Wi-Fi driver]{.idx},
from the recipe's third source. Three families of Broadcom chip have no working driver in the
kernel: BCM4360 (many MacBooks from 2013 on), BCM4352 and BCM43142. `wl` runs them. It
is Broadcom's last release, 6.30.223.271 of 2015: C sources around a binary object,
`wlc_hybrid.o_shipped`, that Broadcom publishes without its source. Broadcom's licence lets it be
passed on unmodified, for use with a Broadcom chip; it is installed as
`/usr/share/licenses/linux/broadcom-wl/LICENSE.txt`. The module is
`/lib/modules/<version>/updates/wl.ko.zst`. Only the udev rule `70-kdos-broadcom-wl.rules`, which
this package installs, loads it; see the Notes.

Several of the build dependencies are there for one configuration option each:

- `rust`, `bindgen` and `clang` are what `CONFIG_RUST` needs, and with it the QR-code panic
  screen.
- `dwarves` provides `pahole`, without which there is no BTF. BTF is a compact description of
  the kernel's own types.
- `openssl` writes the module-signing key and signs the modules.
- `zstd` compresses the kernel image (`CONFIG_KERNEL_ZSTD`) and every module as
  `modules_install` writes it (`CONFIG_MODULE_COMPRESS_ZSTD`). `postinstall.sh` uses it again to
  decompress the modules it puts into the initramfs, the small archive of files the kernel
  unpacks into memory and starts from before the real root filesystem is mounted.
- `cpio` is for `postinstall.sh` alone, which lists the image's initramfs and writes the archive
  of this kernel's modules it appends.

## Flags

- `KBUILD_BUILD_TIMESTAMP` — The date that kbuild, the kernel's build system, puts in
  `UTS_VERSION`, the string `uname -v` and the boot banner show. By default it is the moment of
  the build. The recipe writes `SOURCE_DATE_EPOCH` as a date instead, so two builds of the same
  tree carry the same string. See
  [Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages).
- `KBUILD_BUILD_USER` — The `user` of the `user@host` string in `/proc/version` and the boot
  banner. By default it is the output of `whoami`, the name of whoever ran the build. The recipe
  pins it to `kdos`.
- `KBUILD_BUILD_HOST` — The `host` of the same string. By default it is the build machine's host
  name, which in the build container is the container's. The recipe pins it to `kdos`.
- `KBUILD_BUILD_VERSION` — The `#N` at the start of `uname -v`. Without it kbuild takes the
  number from a build counter it keeps in a `.version` file in the tree. The recipe pins it to
  `1`.
- `KCONFIG_WERROR=1` — Makes Kconfig, the kernel's configuration tool, treat its warnings as
  errors. `olddefconfig` then stops on a value a symbol cannot take, or on a selected symbol
  whose dependencies are not met, instead of printing a warning and carrying on.
- `KCONFIG_WARN_UNKNOWN_SYMBOLS=1` — Makes Kconfig warn about every symbol in `kdos.config` that
  this kernel does not have. With `KCONFIG_WERROR` that warning is an error. So a symbol that a
  new kernel release renamed or removed stops the build instead of disappearing from the
  configuration.
- `CONFIG_MODULE_SIG_KEY` — The path of the key that signs the modules.
  `scripts/config --set-str` sets it to `build/keys/linux-module-signing.pem`, but only inside
  the KDOS build, where `/kdos/build` exists. The first build writes the key with the subject in
  `x509.genkey` (an ECDSA P-384 key, valid for a hundred years) and every later build signs with
  the same one. A build anywhere else keeps the kernel's default, a key generated for that build
  alone. See
  [Module signing](../../../../docs/kdos/03-architecture/security-model.md#module-signing).
- `HOSTCFLAGS` — Extra compiler flags for the programs kbuild compiles to run on the build
  machine. Some of them include the kernel's `swab.h`, which uses `__attribute_const__` and
  `__always_inline`. The glibc C library defines both in `<sys/cdefs.h>`.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS builds with,
  has no such header, so the recipe defines the first as nothing and the second as `inline`.
- `INSTALL_MOD_PATH=$PKG` — The prefix `make modules_install` puts in front of `/lib/modules`.
  With it the modules land in the package and not on the build root.
- `INSTALL_MOD_STRIP=1` — Strips each module as it is installed, with `--strip-debug`, which
  removes the debugging information. BTF needs `CONFIG_DEBUG_INFO`, which would otherwise leave
  full DWARF, the standard debugging data, in every module. The `.BTF` section is not a debug
  section and stays, and kbuild signs each module after stripping it.
- `DEPMOD=/bin/true` — Replaces `depmod`, the tool that writes the index of modules.
  `modules_install` runs `scripts/depmod.sh`, which calls `$DEPMOD`. Naming `/bin/true` makes
  that step do nothing, so the package carries no `modules.dep` or other module index.
  `postinstall.sh` runs `depmod -b` against the root the package was installed into.
- `M="$v4l2lb"` — Builds, and then installs, the external module in the directory the second
  tarball unpacked into, `$SRC_ROOT/v4l2loopback-<version>`. It is built against the kernel tree
  just built: its `.config`, its `Module.symvers` and the signing key `CONFIG_MODULE_SIG_KEY`
  names. The install takes the same `INSTALL_MOD_PATH`, `INSTALL_MOD_STRIP` and `DEPMOD` as the
  kernel's own modules. An external module goes under `updates/`, which `depmod` searches ahead
  of the kernel's own directories.
- `M="$wl"` — Builds and installs `wl` the same way, in the directory `build.sh` moves the third
  tarball's files into. That tarball has no directory of its own at the top, so its `Makefile`,
  `lib/` and `src/` land in `$SRC_ROOT` itself.
- `INSTALL_HDR_PATH=$PKG/usr` — Where `make headers_install` writes the sanitised API headers:
  `$PKG/usr/include`.

## Notes

- **[perf](#port-perf) is built from this tarball.** Its recipe carries this one's version and
  hash, and both carry `group = linux`. So `ports/update` offers the kernel and its profiler
  only as one bump.
- **The panic-screen logo is a file the kernel tarball does not have.** `kdos.config` sets
  `CONFIG_LOGO` and points `CONFIG_LOGO_LINUX_MONO_FILE` at
  `drivers/video/logo/kdos-logo-mono.pbm`. The logo's makefile names that path as an input of
  the build, so `build.sh` copies the file there from the port before anything is compiled. The
  `.pbm` is committed. `genlogo-mono.py` regenerates it on a host with PIL, and nothing in the
  build runs the script.
- **Two checks after `olddefconfig` stop the build.** First, every `CONFIG_…=` and
  `# CONFIG_… is not set` line of `kdos.config` must be in the resolved `.config` unchanged.
  Second, `CONFIG_RUST`, `CONFIG_DRM_PANIC_SCREEN_QR_CODE`, `CONFIG_DEBUG_INFO_BTF`,
  `CONFIG_DEBUG_INFO_BTF_MODULES`, `CONFIG_SQUASHFS_ZSTD` and `CONFIG_SQUASHFS_XZ` must be `=y`.
  `olddefconfig` drops an option whose compiler or tool is missing without a word. These checks
  turn a missing `rustc`, `bindgen`, `libclang` or `pahole` into a failed build.
- **Regenerate `kdos.config` inside the chroot**, or anywhere with the same `rustc`, `clang` and
  `pahole`. Elsewhere `olddefconfig` drops `CONFIG_RUST` and BTF, and `savedefconfig` writes a
  file without them. The
  [chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot) is the tree the build itself
  runs in, so it has those tools.
- **The `build` and `source` links are removed** from `lib/modules/<version>/`. Both point into
  the work directory the kernel was built in, which is gone once the package is made. A link
  whose target is gone is a dangling link, and `70_image`'s gates stop the build on one.
- **`postinstall.sh` keeps the boot path consistent.** It is the script that runs after the
  package is installed, and it works on the root it was installed into (`PKG_ROOT`, the inactive
  slot during `kdos update`). In order, it:
  - removes the module trees of kernels that neither run nor sit on the ESP;
  - runs `depmod`;
  - builds `/boot/initramfs-kdos.cpio.gz` from the image's initramfs with this kernel's modules
    appended;
  - runs `kdos-bootctl deploy /`, when it was installed into the running system with the ESP
    mounted.

  Each step and the reason for it is in
  [A new kernel](../../../../docs/kdos/03-architecture/boot-and-init.md#a-new-kernel).
- **A same-version reinstall into the running system stops after `depmod`.** Two things must
  hold. `PKG_OLD_VERSION` (set by kpkgadd) is this `$version-$release`. And this boot's ESP
  directory holds a `vmlinuz` identical to `/boot/vmlinuz-kdos`, beside an initramfs identical
  to the one `kdos-bootctl deploy` would take. That initramfs is `/boot/initramfs-kdos.cpio.gz`,
  or else the image's `/boot/initramfs.cpio.gz` on a root that has none, such as a fresh install.
  The hook then prints `linux <version> is already on the ESP` and builds and deploys nothing.
  That is what a source build's restore of the kernel's development files does to it. A kernel
  rebuilt at the same version differs from the ESP's copy and is deployed.
- **v4l2loopback's version is the helper `_v4l2loopback`.** It must equal the `version` of
  [v4l2loopback-utils](#port-v4l2loopback-utils), with the same `sha256` for
  `v4l2loopback-<version>.tar.gz`, because `v4l2loopback-ctl` speaks the module's control
  interface, which changes between releases. `ports/update` checks only the kernel's own source.
  A new v4l2loopback release is therefore offered as a bump of `v4l2loopback-utils`, and
  `testing/preflight.sh` then fails until this helper and its checksum follow. Every kernel
  release can break an out-of-tree module's build, and this one fails the kernel's build when it
  does.
- **`wl` loads by the rule and by nothing else.** Broadcom's device table matches every wireless
  PCI card of any vendor. An alias made from it would have udev load `wl` on every laptop, beside
  the driver that runs its card, so the patch removes the table's export and `modinfo wl` shows
  no `alias:` line; `build.sh` fails when it does. `70-kdos-broadcom-wl.rules` names the device numbers of the three families
  instead. For such a card it sets the kernel's `driver_override` to `wl` and loads `wl`. The
  override lets no other driver take the card. Without it [bcma]{.idx} does: bcma is the kernel's driver
  for the bus inside Broadcom chips, and it claims several of these numbers although no driver
  behind it can run their radio. `80-drivers.rules` may still load bcma for the card, which then
  binds nothing. The rule cannot prevent that, because eudev refuses to set `MODALIAS`.
- **A kernel bump can stop `wl` from compiling.** `wl-linux-7.patch` brings the 2015 sources to
  Linux 7.4. When a kernel changes cfg80211, its Wi-Fi interface, the patch needs the next of
  Arch Linux's `broadcom-wl-dkms` patches added.
- **`wl` escapes the kernel's own checks of its code.** `objtool`, which the kernel build runs
  over every object to enforce its rules for return thunks, indirect branches and stack traces,
  refuses the binary object, so the patch turns it off for `wl.o`. The binary object therefore has
  none of those defences, and the kernel says so once when `wl` loads: `WARNING: … __warn_thunk`
  in the log, with `Unpatched return thunk in use`. Loading `wl` also marks the kernel tainted. A
  machine without one of the three chips never loads it.
- **`wl` refuses to load under [indirect branch tracking]{.idx}.** IBT is a defence of Intel's
  11th generation and later: an indirect call must land on an `endbr64` instruction. The binary
  object has none, so a call into it would be a kernel BUG, and the task it stopped would keep the
  locks it held, which can take the wired network down too. The module therefore checks first,
  logs `wl: not loaded` and gives up. `ibt=off` on the kernel command line turns the defence off
  for the whole kernel, and `wl` then loads.
- **The package is not byte-identical between builds.** An ECDSA signature uses a fresh random
  number each time, so every module's appended signature differs even with the same key.
