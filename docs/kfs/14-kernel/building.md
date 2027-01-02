# Building the kernel

This chapter compiles the kernel and its modules, adds two modules from outside the kernel tree, and
stages the result. The commands are those of the [linux](#port-linux) port's [`build.sh`]{.idx}. They
run after the configuration is made, which [Configuring the kernel](configuring.md) explains.

**Source:** the Linux archive, with the v4l2loopback and Broadcom `wl` tarballs beside it\
**Installs into:** `/boot`, `/lib/modules/<release>`, `/usr/include` and `/usr/lib/udev/rules.d`\
**Depends on:** [dwarves](#port-dwarves), from the same phase, and ports of earlier phases

## Running the build

From the top of the repository, install `dwarves` and then `linux`:

```bash
script/chroot/exec.sh bash -c 'source script/phases/60_kernel/phase.env && kpkg install dwarves'
script/chroot/exec.sh bash -c 'source script/phases/60_kernel/phase.env && kpkg install linux'
```

[Anatomy of a kpkg install](../04-chroot/kpkg-install.md) shows the steps around `build.sh`. `make`
takes its job count from `MAKEFLAGS`, which `script/env/common.env` sets to `-j$KDOS_JOBS`.

## Pinned build identity

A kernel records when, where and by whom it was built, and `uname -v` and `/proc/version` show it.
The script fixes those values, so that two builds of one tree report the same:

<!-- kfs:include ports/core/boot/linux/build.sh lines=12-15 pin=47c1e5fe537c -->

The date is `SOURCE_DATE_EPOCH`, which `script/env/common.env` sets for every phase. The version is
the `#1` in `uname -v`. Two kernel packages still differ in their bytes, because each module's
signature contains a fresh random number. See
[Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages).

## The module-signing key

Every module is signed, and the kernel carries the certificate that checks the signatures. Left
alone, the kernel makes a new key for each build, and the modules of one build then fail the check
under the kernel of another. KDOS keeps one [module-signing key]{.idx}:

<!-- kfs:include ports/core/boot/linux/build.sh lines=33-43 pin=ba22fa4327c2 -->

The key is `build/keys/linux-module-signing.pem` on the machine that builds KDOS. The first build
makes it: an elliptic-curve key on the P-384 curve and a certificate valid for 100 years, named in
`x509.genkey` beside the recipe. Only the file's owner can read it. It gets its real name when it is
complete, so an interrupted run leaves no half-written key.

`make clean` and `make cleanbuild` keep `build/keys`, and git ignores it. Keep it private, and do
not lose it: with a new key, modules of earlier builds load only as unsigned ones do. A build with
no `/kdos/build`, such as one on an installed machine, uses a key made for that build alone.

The last line of the block is the one setting made outside `kdos.config`. What the signature
protects is in [Module signing](../../kdos/03-architecture/security-model.md#module-signing).

## The logo

The panic screen shows the KDOS logo. `build.sh` copies `kdos-logo-mono.pbm` from the port directory
to `drivers/video/logo/`, where `CONFIG_LOGO_LINUX_MONO_FILE` names it. It has to be there before the
kernel is compiled.

The panic screen takes only a one-bit logo, and only when DRM, the graphics subsystem, is built into
the kernel. Otherwise it draws a small Tux in text. That is why `kdos.config` sets `CONFIG_LOGO=y`
and `CONFIG_DRM=y`.

To draw the logo again from the KDOS artwork, run this on a host that has Python's PIL. The build
does not run it:

```bash
ports/core/boot/linux/genlogo-mono.py kdos.png
```

## What Rust and BTF need

Two features exist only when their tools are installed at the moment the configuration is made.
Without the tools the kernel drops them in silence, and
[the recipe's checks](configuring.md#how-the-build-applies-it) then stop the build.

- **Rust** (`CONFIG_RUST`) needs `rustc`, [`bindgen`]{.idx}, the libclang `bindgen` loads, and the
  source of Rust's `core` library. The ports are [rust](#port-rust), [bindgen](#port-bindgen) and
  [clang](#port-clang). The QR code on the panic screen is written in Rust. `make rustavailable`, in
  the kernel tree, says what is missing.
- **BTF** (`CONFIG_DEBUG_INFO_BTF`) needs `pahole`, from [dwarves](#port-dwarves). Without BTF there
  is no sched_ext and no BPF queueing discipline. With BTF on, Rust also needs a `pahole` that can
  leave Rust code out (`CONFIG_PAHOLE_HAS_LANG_EXCLUDE`).

## Compiling and staging

Compile the kernel and its modules, and install the modules into the
[staging tree](../17-appendices/glossary.md#staging-tree):

<!-- kfs:include ports/core/boot/linux/build.sh lines=45-46 pin=4b6ddde5264e -->

`HOSTCFLAGS`
: The kernel's build tools use two macros that glibc's headers define and
  [musl](../../kdos/06-reference/glossary.md#musl)'s do not. This defines them.

`INSTALL_MOD_STRIP=1`
: Removes the debug information that BTF was made from. The BTF stays, and each module is signed
  after it is stripped.

`DEPMOD=/bin/true`
: Writes no module index. The [install hook](installing.md#the-module-index) writes it into the root
  the package goes into.

Build [v4l2loopback]{.idx}, which makes virtual cameras, against the kernel just built:

<!-- kfs:include ports/core/boot/linux/build.sh lines=48-52 pin=58704e316b9b -->

The patch is an upstream commit made after 0.15.4. It clears the frame buffers, which could otherwise
show a reader old kernel memory. The version must equal that of
[v4l2loopback-utils](#port-v4l2loopback-utils), and preflight fails while they differ.

Build `wl`, [Broadcom's Wi-Fi driver]{.idx} for the BCM4360, BCM4352 and BCM43142, the same way:

<!-- kfs:include ports/core/boot/linux/build.sh lines=54-66 pin=819e3451ca2e -->

`wl-linux-7.patch` brings the 2015 sources to this kernel. The part that runs the radio is a binary
object that Broadcom publishes without source. The `alias` check stops the build if the module names
devices itself, because udev would then load it beside the drivers of other wireless cards. Only the
udev rule loads it, for the three chips.

Stage the kernel and its headers:

<!-- kfs:include ports/core/boot/linux/build.sh lines=68-80 pin=956756d5de43 -->

`krel` is the release the kernel reports, and it names the module directory. It is not always the
port's version: Linux 7.4 calls itself `7.4.0`. The `build` and `source` links point into the build
directory and would dangle, and `70_image` stops on a dangling link.

Nothing boots [`/boot/vmlinuz-kdos`]{.idx} where it lies. The image copies it to the medium, and
`kdos-bootctl deploy` copies it to the ESP of an installed machine.

## Contents of linux

- `/boot/vmlinuz-kdos` and `/boot/System.map-<release>`
- `/lib/modules/<release>/`, with the two added modules in `updates/`
- the kernel's user-space headers, in `/usr/include`, which replace those of the
  [bootstrap](../03-bootstrap/010-linux-headers.md)
- `/usr/lib/udev/rules.d/70-kdos-broadcom-wl.rules`
- the licences of the two added modules, in `/usr/share/licenses/linux/`

## See also

- [Configuring the kernel](configuring.md): `kdos.config` and the checks on it
- [Installing the kernel](installing.md): the hook that runs after the package is installed
- [Module signing](../../kdos/03-architecture/security-model.md#module-signing): what the signature means

<!-- book-nav -->
---

*Part XIV. The kernel, chapter 362.* Previous: [361. Configuring the kernel](configuring.md) · [Contents](../README.md) · Next: [363. Installing the kernel](installing.md)
