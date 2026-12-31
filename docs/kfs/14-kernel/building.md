# Building the kernel

This chapter is for you if you want to know how KDOS turns the kernel's source into the kernel file
the machine boots, or if you are about to change that build. The work is done by the
[linux](#port-linux) [port](../17-appendices/glossary.md#port), the directory that describes how
KDOS builds the kernel. Its [`build.sh`]{.idx} script compiles the kernel and its modules once the
configuration is resolved. A module is a part of the kernel, such as a driver, that is kept in its
own file and loaded when it is needed. The script then places the results in the
[staging tree](../17-appendices/glossary.md#staging-tree), the directory that becomes the package.

The [configuration chapter](configuring.md) covers the choice of kernel options. This chapter
covers the rest of the script:

- the values the build pins, so that two builds carry the same identity;
- the module-signing key it keeps between builds;
- the logo it draws on the panic screen;
- the tools that Rust and BTF need;
- the commands that compile and stage everything.

**Source:** the archive of the [linux](#port-linux) port, and the v4l2loopback and Broadcom `wl`
tarballs beside it\
**Installs into:** `/boot`, `/lib/modules/<version>`, `/usr/include` and `/usr/lib/udev/rules.d`\
**Depends on:** [dwarves](#port-dwarves), built just before it in the same phase, and ports that
earlier phases installed

## Running the build

The kernel is built in `60_kernel`, one [phase](../17-appendices/glossary.md#phase) (stage) of the
KDOS build. The phase installs `dwarves` and then `linux`. Like every package step, each is one
`kpkg install` in the [chroot](../17-appendices/glossary.md#chroot), the system being built,
entered as if it were the root of the machine. [kpkg](../17-appendices/glossary.md#kpkg) is the
KDOS package manager. You run both commands from the top of the repository:

```bash
script/chroot/exec.sh bash -c 'source script/phases/60_kernel/phase.env && kpkg install dwarves'
script/chroot/exec.sh bash -c 'source script/phases/60_kernel/phase.env && kpkg install linux'
```

Each line enters the chroot with `script/chroot/exec.sh`, reads the phase's settings from
`phase.env`, and asks `kpkg` to build and install one port. For `linux`, `kpkg` does this:

1. It unpacks the source.
2. It runs `build.sh` with the working directory at the top of the kernel tree. Two variables are
   set for the script: `PORT_SRC` is the port directory and `PKG` is the staging directory.
3. It runs the port's `postinstall.sh` on the root it installed into.
   [Installing the kernel](installing.md) covers that script.

The whole sequence is in [Anatomy of a kpkg install](../04-chroot/kpkg-install.md).

The `make` calls in `build.sh` take their job count, the number of compile jobs that run at once,
from `MAKEFLAGS`, which `script/env/common.env` sets to `-j$KDOS_JOBS`.

## Pinned build identity

A kernel records when it was built, on which machine, by which account and as which build number.
`uname -v` and `/proc/version` show those values. The kernel's own build system, kbuild, takes
them from the machine and the moment of the build, so two builds of the same source would differ.
The first lines of `build.sh` fix the four values instead:

<!-- kfs:include ports/core/boot/linux/build.sh lines=12-15 pin=47c1e5fe537c -->

### The meaning of the variables

`KBUILD_BUILD_TIMESTAMP`
: The date in the kernel's version string, which `uname -v` and the boot banner show. kbuild
  uses the time of the build unless this is set. `script/env/common.env` sets `SOURCE_DATE_EPOCH`
  for every phase, and the recipe writes that value as a date. Every build of the same tree
  therefore carries the same string.

`KBUILD_BUILD_USER`, `KBUILD_BUILD_HOST`
: The `user@host` part of `/proc/version`. Left unset they are the account and the host name of
  the build container. Both are `kdos`.

`KBUILD_BUILD_VERSION`
: The `#N` at the start of `uname -v`. kbuild otherwise counts it up on every build, in a
  `.version` file in the tree. It is pinned to `1`.

The package is still not byte-identical between two builds of the same tree. Every module carries
an ECDSA signature. ECDSA is a digital signature method, and an ECDSA signature uses a fresh random
number each time it is made, so the signatures differ from build to build. See
[Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

## The module-signing key

Signing tells you which modules were signed with the key the running kernel trusts. The build signs
every module with a private key, and the kernel carries the matching certificate to verify the
signature. The configuration turns module signing on (see
[Options the file does not set](configuring.md#options-the-file-does-not-set)), so the build
needs a [module-signing key]{.idx} to sign with.

Left alone, kbuild generates a new key for every build, and the modules of one build then fail
verification under the kernel of another. Inside the KDOS build, `build.sh` uses one persistent key
instead:

<!-- kfs:include ports/core/boot/linux/build.sh lines=33-43 pin=ba22fa4327c2 -->

`/kdos/build` is the repository's `build/` directory as the chroot sees it. The key therefore lives
on the machine that builds KDOS, at `build/keys/linux-module-signing.pem`. `make clean` and
`make cleanbuild` both keep `build/keys`, so cleaning the build does not throw the key away. Git
ignores all of `build/`, so the private key never enters the repository.

The first build that finds no key writes one with `openssl req`. Its options are:

`-new -x509 -nodes -batch`
: Make a new self-signed certificate, with an unencrypted private key, without asking anything:
  the subject comes from the configuration file.

`-config $PORT_SRC/x509.genkey`
: The request settings, a file in the port directory. Its subject is `O = KDOS`,
  `CN = KDOS kernel module signing key`. Its extensions mark the certificate as a signing key
  that is not a certificate authority. Its `default_bits` is a setting for RSA keys and plays no
  part with `-newkey ec`.

`-newkey ec -pkeyopt ec_paramgen_curve:secp384r1`
: An elliptic-curve key on the P-384 curve, the ECDSA key type [`kdos.config`]{.idx} selects.

`-sha512`, `-days 36500`, `-utf8`
: Sign the certificate with SHA-512, make it valid for a hundred years, and read the subject as
  UTF-8.

`-outform PEM -out "$modkey.new" -keyout "$modkey.new"`
: Write the certificate and the private key into one PEM file, the form `CONFIG_MODULE_SIG_KEY`
  expects. PEM is a text format for keys and certificates.

`umask 077`, then `mv "$modkey.new" "$modkey"`
: The file is readable by its owner alone. It appears under its real name only once it is
  complete, so an interrupted [`openssl`]{.idx} leaves no half-written key for the next build to
  use.

`./scripts/config --set-str CONFIG_MODULE_SIG_KEY "$modkey"` then points the configuration at the
key. This is the one setting the recipe makes outside `kdos.config`. It is made after the
checks of [How the build applies it](configuring.md#how-the-build-applies-it), so they never see
it. The certificate is built into the kernel, and every module installed later is signed with the
key.

A build where `/kdos/build` does not exist, such as one on an installed machine, skips the whole
block. It keeps the default, `certs/signing_key.pem`, which kbuild generates for that build alone.
What the signature does and does not protect is in
[Module signing](../../kdos/03-architecture/security-model.md#module-signing).

## The logo

When the kernel stops on an error it cannot recover from, a panic, it shows a panic screen. KDOS
puts its own logo on that screen, and the build has to supply the image.

`build.sh` copies `kdos-logo-mono.pbm` from the port directory to
`drivers/video/logo/kdos-logo-mono.pbm`, and `kdos.config` names that path in
`CONFIG_LOGO_LINUX_MONO_FILE`. kbuild converts the image into C with its own `pnmtologo` while it
compiles the kernel, so the file has to be in place before `make bzImage`.

The panic screen draws this logo in its top-left corner at one screen pixel per image pixel. It
leaves the logo out where it would overlap the message or the QR code. It takes only a one-bit
logo: it asks for the logo of depth 1, which is the monochrome one. In three cases it has no such
logo and draws a small ASCII-art Tux in its place:

- the logo it gets is of another kind;
- `CONFIG_LOGO` is off;
- DRM, the kernel's graphics subsystem, is loaded as a module rather than built into the kernel.

That is why `kdos.config` sets both `CONFIG_LOGO=y` and `CONFIG_DRM=y`.

The `.pbm` is a committed file, in the plain-text P1 form so that a change to it reads as a diff.
`genlogo-mono.py` beside the recipe cuts it from the KDOS artwork, `kdos.png` at the top of the
repository, and writes it over the committed file:

```bash
ports/core/boot/linux/genlogo-mono.py kdos.png
```

The script needs the Python imaging library (PIL), which is not part of the build container, so it
runs on a host. Nothing in the build runs it. It keeps the penguin and drops the wordmark, which is
unreadable at that size. It draws the mascot's dark line art rather than a filled silhouette, so
the face survives.

## What Rust and BTF need

Two features of the configuration depend on tools outside the kernel source. They exist only when
their tools are present when `olddefconfig` runs. `olddefconfig` is the kernel's `make` target that
completes a configuration file, and it drops the two features without a word when the tools are
missing. `build.sh`'s checks turn that into a failed build
([How the build applies it](configuring.md#how-the-build-applies-it)), and the recipe's `depends`
line names the tools:

Rust (`CONFIG_RUST`)
: Support for kernel code written in the Rust language. The kernel runs
  `scripts/rust_is_available.sh` while it reads its Kconfig files, the files that describe its
  options. The script needs four things:

  - `rustc`, the Rust compiler, new enough for this kernel;
  - [`bindgen`]{.idx}, which generates Rust declarations from C headers, new enough for this
    kernel;
  - the libclang that `bindgen` loads;
  - the source of Rust's `core` library under `rustc --print sysroot`, at
    `lib/rustlib/src/rust/library`.

  The [rust](#port-rust) port builds its `src` component, which installs that source.
  [bindgen](#port-bindgen) and [clang](#port-clang) provide `bindgen` and the libclang.
  `make rustavailable` runs the same script and prints what it found. Without Rust there is no
  QR-code panic screen, which is written in Rust.

BTF (`CONFIG_DEBUG_INFO_BTF`)
: [BTF]{.idx} is a compact description of the kernel's data types, which BPF programs use. A BPF
  program is a small program loaded into the running kernel. BTF is made from the build's DWARF
  [debug information]{.idx} by `pahole`, from the [dwarves](#port-dwarves) port. Kconfig
  reads `pahole`'s version to decide whether BTF can be on at all. BTF also governs Rust: with BTF
  on, `CONFIG_RUST` additionally depends on
  `CONFIG_PAHOLE_HAS_LANG_EXCLUDE`, a `pahole` new enough to leave Rust's compilation units out of
  the BTF it writes. Without BTF there is also no sched_ext and no BPF-based queueing discipline,
  both of which depend on it.

The other dependencies have these jobs:

- `bc`, `bison`, `flex` and `perl` serve kbuild's own tools.
- `elfutils` provides the `libelf` that `objtool` links.
- `openssl` writes the key and signs the modules.
- [`zstd`]{.idx} compresses the kernel image and every module.
- `kmod` and `cpio` are for `postinstall.sh`, which also uses `zstd` to decompress modules.

## Compiling and staging

The rest of `build.sh` does the main work. It compiles the kernel, installs the results into the
staging directory, and removes what must not be packaged:

<!-- kfs:include ports/core/boot/linux/build.sh lines=45-74 pin=752f5d53674e -->

### The meaning of the options

`HOSTCFLAGS="-D__attribute_const__= -D__always_inline=inline"`
: Extra flags for the programs kbuild compiles to run on the build machine. Both names are macros
  that glibc's `<sys/cdefs.h>` defines and musl's headers do not, and the kernel's `linux/swab.h`
  uses them. glibc and [musl](../../kdos/06-reference/glossary.md#musl) are two C libraries, and
  KDOS is compiled against musl. The recipe defines the first macro as nothing and the second as
  `inline`.

`bzImage modules`
: Build the compressed kernel image, `arch/x86/boot/bzImage`, and every module.

`INSTALL_MOD_PATH=$PKG`
: Install the modules under `$PKG/lib/modules/<version>/` rather than on the build root.

`INSTALL_MOD_STRIP=1`
: Strip each module of its debug information as it is installed. BTF needs the full DWARF while
  the kernel is built, and without this option that DWARF would stay in every module. The `.BTF`
  section is not debug information and stays. kbuild signs each module after stripping it, so the
  signature covers the stripped file.

`DEPMOD=/bin/true`
: depmod is the program that writes the index of modules and what each one depends on.
  `modules_install` runs depmod through this variable. `/bin/true` makes that step do nothing, so
  the package carries no `modules.dep` or other module index. `postinstall.sh` builds the index in
  the root the package is installed into.

`M="$v4l2lb"`
: Build, and then install, the first of the two modules the kernel tree does not carry:
  [v4l2loopback]{.idx}, from the recipe's second source, which `kpkg` unpacked beside the kernel
  tree as `$SRC_ROOT/v4l2loopback-<version>`. kbuild compiles an external module against the tree
  it is run in, reading its `.config` and `Module.symvers` and touching nothing in it, so the
  module matches this kernel exactly and is signed with the same key. The install takes the same
  three variables as the kernel's own modules and puts it under `updates/`. Its version is the
  recipe's `_v4l2loopback` helper, which must equal the version of the
  [v4l2loopback-utils](#port-v4l2loopback-utils) port that builds `v4l2loopback-ctl` from the
  same tarball; `testing/preflight.sh` fails while they differ.

`install -Dm644 "$v4l2lb/COPYING" …`
: v4l2loopback's licence, GPL version 2 or later, beside the kernel's own under
  `/usr/share/licenses/linux/`.

`M="$wl"`
: The same for `wl`, [Broadcom's Wi-Fi driver]{.idx} for the BCM4360, BCM4352 and BCM43142, from
  the recipe's third source. The tarball has no directory of its own, so `build.sh` first moves
  its files into `$SRC_ROOT/broadcom-wl` and applies `wl-linux-7.patch`, which brings the 2015
  sources to this kernel. The part of the driver that runs the radio is a binary object Broadcom
  publishes without its source.

`alias=$(modinfo -F alias "$wl/wl.ko")`
: Stops the build when `wl` carries a module alias. Broadcom's own would have udev load it on
  every machine with a wireless card, beside the driver that runs the card.

`install -Dm644 "$wl/lib/LICENSE.txt" …` and `…/70-kdos-broadcom-wl.rules`
: Broadcom's licence, and the udev rule that loads `wl` for those three chips. The module carries
  no alias, so nothing else loads it.

`rm -f "$PKG/lib/modules/$version/build"` and `…/source`
: Both are links into the directory the kernel was built in, which is gone once the package is
  made. A link whose target is gone is a dangling link, and `70_image`'s checks stop the build on
  one.

`cp arch/x86/boot/bzImage $PKG/boot/vmlinuz-kdos`, `cp System.map $PKG/boot/System.map-$version`
: The kernel under one constant name, and its symbol map under a versioned one. Nothing boots
  [`/boot/vmlinuz-kdos`]{.idx} where it lies. The image copies it onto the medium, and on an
  installed machine `kdos-bootctl deploy` copies it to the EFI system partition
  ([ESP](../../kdos/06-reference/glossary.md#esp)).

`INSTALL_HDR_PATH=$PKG/usr headers_install`
: The kernel's user-space API headers, sanitised, into `$PKG/usr/include`. These are the files
  programs compile against to talk to the kernel. They are the same files the bootstrap's
  [Linux API headers](../03-bootstrap/010-linux-headers.md) step wrote from the same source, and
  the package takes them over.

## Contents of linux

**Installed files:**

- `/boot/vmlinuz-kdos`, the kernel;
- `/boot/System.map-<version>`, its symbol map;
- the module tree `/lib/modules/<version>/` (`kernel/`, `updates/v4l2loopback.ko.zst`,
  `updates/wl.ko.zst`, `modules.order`, `modules.builtin` and `modules.builtin.modinfo`; the indexes depmod writes
  appear after `postinstall.sh`);
- the API headers under `/usr/include`;
- the udev rule `/usr/lib/udev/rules.d/70-kdos-broadcom-wl.rules`.

The [linux](#port-linux) port's page lists every file the package owns.

## See also

- [Configuring the kernel](configuring.md): `kdos.config`, the checks and the option tables
- [Installing the kernel](installing.md): `postinstall.sh`, which runs after the package is installed
- [The kernel phase](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-60_kernel): where this phase sits in the build
- [Module signing](../../kdos/03-architecture/security-model.md#module-signing): what the signature means

<!-- book-nav -->
---

*Part XIV. The kernel, chapter 360.* Previous: [359. Configuring the kernel](configuring.md) · [Contents](../README.md) · Next: [361. Installing the kernel](installing.md)
