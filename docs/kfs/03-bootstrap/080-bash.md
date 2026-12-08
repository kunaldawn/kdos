# Bash

Bash is the GNU shell: the program that reads commands, typed at a prompt or written in a script,
and runs them. The rest of the build depends on it in three ways:

- Every recipe's `build.sh` is a bash script.
- kpkg, the KDOS package manager, runs each `build.sh` with bash.
- Configure scripts run under `/bin/sh`, which on KDOS is bash too.

`080_bash.sh` is the step that puts this shell into the new system. It cross-compiles bash: the
compiler runs on the build machine, and the shell it produces runs on KDOS. The source is the
tarball of the [bash](#port-bash) port. The step links bash against the
[readline](070-readline.md) and [ncurses](040-ncurses.md) already in `build/fs`, and makes `sh` a
link to it.

**Source:** the archive of the [bash](#port-bash) port, without its patch series\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.5 SBU

## Installation of bash

The step unpacks the port's tarball and builds in a `build` directory inside it:

<!-- kfs:include script/phases/10_bootstrap/080_bash.sh lines=24-46 pin=d5499a5633a8 -->

As with readline, only the tarball is unpacked. The bash recipe also carries the upstream patch
series beside it (`bash<ver>-NNN`, numbered from 001), and this build does not apply it.

### The meaning of the configure options

`configure` is the script in the bash source that prepares the build. Each option below changes
what it sets up.

`--host=$KDOS_TARGET`
: Build for KDOS with the cross compiler. No `--build` is given, so the build machine is guessed
  by bash's own `config.guess`, and configure concludes it is not cross-compiling (see
  [Part III](intro.md#the-shape-of-a-step)).

`--prefix=/usr`
: The shell is installed as `/usr/bin/bash`. `/bin` is a link to `usr/bin`, so `/bin/bash` names
  the same file.

`--with-curses`
: Take the terminal-capability functions from the curses library, which here is ncurses, and not
  from a separate termcap library.

`--enable-readline`
: Build the interactive line editor in. Bash does this by default. The switch makes the
  dependency on the previous step explicit.

`--with-installed-readline`
: Link the readline in `/usr/lib`. Without it, bash would compile the copy it carries in
  `lib/readline`.

`--without-bash-malloc`
: Use musl's `malloc` and not the allocator bash ships. musl is the C library of KDOS, and
  `malloc` is its function for handing out memory. With this switch the shell allocates memory
  the way every other program in the root does.

`--disable-nls`
: Build no message catalogues, the files that hold a program's messages in other languages. The
  bash port builds them and kpkg prunes them from its package. A copy installed here would be
  adopted by no package, meaning no package would ever claim it as its own file, so it would
  outlive every install.

### Removing the HTML manuals

The `rm` deletes `bash.html` and `bashref.html`, which the install writes under
`/usr/share/doc/bash`. kpkg prunes HTML manuals from every package (see
[Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)).
The bash port therefore never installs them again, and these copies would be adopted by no
package (see [Part III](intro.md#what-the-bootstrap-leaves-behind)).

### The `sh` link

`ln -sv bash sh` runs in `build/fs/usr/bin` and creates a symbolic link named `sh` that points
to `bash`. From then on `/usr/bin/sh` runs bash. So does `/bin/sh`, through the merged `/bin`
link. A `#!/bin/sh` script and a configure script both reach it.

The step then removes the source and touches `build/mark/bootstrap/bash`. That file is the mark
that tells a later run this step is done.

## Built again later

No phase before `30_foundation` lists bash. That phase builds the [bash](#port-bash) port, which
adopts [`bash`]{.idx} and the `sh` link left here, so both become files the package owns.

Compared with this step, the port build works as follows:

- It applies the upstream patch series in order before configuring.
- It adds `-DSYS_BASHRC='"/etc/bash.bashrc"'` to `CFLAGS`, so an interactive shell reads the
  system-wide `/etc/bash.bashrc`. An interactive bootstrap shell reads no system-wide bashrc.
- It passes the same four switches as this step, without `--disable-nls`.
- It installs `bash` and the `sh` link under `/bin`, the same directory as `/usr/bin` on the
  merged layout, and is compiled with the chroot's
  [release flags](../../kdos/05-developer/writing-ports.md#the-release-flags).

## See also

- [Readline](070-readline.md), the step before this one, and [Binutils](090-binutils.md), the step
  after it
- [The bash port](#port-bash): its version, source and contents
- [What a port build is](../../kdos/05-developer/how-kdos-is-built.md#what-a-port-build-is): how
  kpkg runs a `build.sh` with this shell

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 24.* Previous: [23. Readline](070-readline.md) · [Contents](../README.md) · Next: [25. Binutils](090-binutils.md)
