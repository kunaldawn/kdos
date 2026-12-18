# The build foundation

<!-- kfs:phase 30_foundation -->

This part covers `30_foundation`. A [phase](../17-appendices/glossary.md#phase) is one stage of
the build, and this one installs the tools and libraries that every later
[recipe](../17-appendices/glossary.md#recipe) builds with. A recipe is the set of build files for
one [port](../17-appendices/glossary.md#port), and a port is one piece of software as the tree
describes it.

Read this part if you are following the build phase by phase. It also helps when a port fails
because a build tool or base library it expected is missing, or behaves differently than you
assumed.

The phase installs:

- the build systems: make, pkgconf, the autotools, CMake, Meson and Ninja;
- Perl and Python, with the modules their build backends need;
- the documentation tools;
- the base libraries for compression, TLS, networking, XML and text;
- the system's own foundation: init, the device manager, accounts and login records.

It also rebuilds, as full packages, the rest of the userland the bootstrap installed by hand.
The bootstrap is the earlier phase `10_bootstrap`. Userland means the programs that run outside
the kernel. Here it is the basic command-line tools, such as the shell and the file utilities.

The sections below explain three things:

- the pinned run that opens the phase's list of ports, and why its order matters;
- the points at which the build environment changes during the phase;
- what the phase provides, grouped by what a later recipe gets from it.

The package pages follow, in chapters by shelf. A
[shelf](../17-appendices/glossary.md#shelf) is the category directory a port lives in,
`ports/core/<shelf>/<name>/`. The chapters are in the shelves' own order, and within a shelf the
pages are in the order [kpkgdepends]{.idx} builds them. kpkgdepends is the tool that turns a list
of ports into the order they must be installed in.

## One question decides the phase

`30_foundation` and [Part VII](../07-compilers/intro.md)'s `31_compilers` together install
everything needed to rebuild KDOS from KDOS. One question splits them: does a port need one of the
large compilers?

A port goes here when nothing in its [dependency closure]{.idx} does. A port's dependency closure
is the port's dependencies, their dependencies, and so on down. The list's own header says so:

<!-- kfs:include script/phases/30_foundation/packages.txt lines=12-20 pin=070fbee3dda2 -->

A script checks the rule: [`testing/phaseclosure.py`]{.idx term="phaseclosure.py"}, which
[preflight]{.idx term="preflight.sh"} runs. It fails in two cases:

- a dependency pulls a port into the phase that the list does not name;
- a [shelf heading]{.idx}, the comment that opens one shelf's section of the list, names a port an
  earlier phase installs.

See
[Every phase installs exactly its list](../../kdos/05-developer/build-system.md#every-phase-installs-exactly-its-list).

## The environment

Each phase has a file, `phase.env`, that sets the environment variables its steps run with. This
phase's environment is `chroot.env`, the environment file that the phases running inside the
[chroot](../17-appendices/glossary.md#chroot) share, with one line added before it. The chroot is
the root being built, `build/fs`, entered as `/`. The added line is in
`script/phases/30_foundation/phase.env`, after the `CHROOT=1` every chroot phase sets:

<!-- kfs:include script/phases/30_foundation/phase.env lines=23-27 pin=8a104b58a662 -->

The added line sets [`LD_LIBRARY_PATH`]{.idx}. That variable lists directories for the
[dynamic loader]{.idx term="dynamic linker"} to search. The dynamic loader is the program that
finds and loads the shared libraries a program needs when it starts. The line gives it `/usr/lib`,
`/usr/local/lib`, `/usr/lib64` and `/usr/local/lib64` to search, followed by whatever the variable
already held.

Unlike `20_selfhost`, this phase keeps `chroot.env`'s `CC=gcc` and `CXX=g++`. These two variables
name the C and C++ compilers a build uses. From here on every port is compiled by the `gcc`
package that [Part V](../05-selfhost/intro.md) installed. How the environment reaches each step is
in [The phase environment](../04-chroot/entering.md#the-phase-environment).

## The pinned run

The phase's [package list](../17-appendices/glossary.md#package-list) opens with names written
ahead of the first shelf heading. They are the phase's [pinned run]{.idx}: ports that must be
installed, in this order, before anything else in the phase is built.

<!-- kfs:include script/phases/30_foundation/packages.txt lines=22-69 pin=f8262cba4212 -->

They come first because recipes use them without naming them in `depends`, the line of a recipe
that lists the ports it needs. For example:

- a configure script calls `pkg-config` through `PKG_CHECK_MODULES`;
- a `build.sh` runs `autoreconf`, `meson` or `cmake`;
- libtool's configure runs `file` on a test object to learn its ABI;
- every `build.sh` runs in bash with the GNU userland.

A port further down the list that needs one of them finds it installed, whatever its `depends`
line says.

Three properties of the run matter when it is read:

**It is serial.** Under [`kdosbuild --port-jobs`]{.idx term="--port-jobs"}, which builds several
ports side by side, the run is the phase's [serial prefix]{.idx}. It builds one port at a time, and
nothing after it starts until its last port is installed (see
[Building a package phase by level](../../kdos/05-developer/build-system.md#building-a-package-phase-by-level)).

**It brings its dependencies with it.** kpkgdepends puts each port's dependencies ahead of it, so
the run's names install far more than themselves:

- `file` depends on zlib, bzip2, xz, zstd and libseccomp;
- `python3` depends on, among others, libffi, mpdecimal, SQLite, Expat, OpenSSL, gdbm and
  util-linux;
- CMake depends on OpenSSL, nghttp2, libarchive, libuv and `python3-sphinx`, because its configure
  is given `--sphinx-man` and builds its manual pages with Sphinx.

Most of the compression and TLS libraries, the whole Python packaging chain under Sphinx,
util-linux and utmps are therefore built inside the run, before any shelf section starts. The
package pages follow this order: each page sits where its port is actually built in the resolved
order, not where the list names it.

**It re-lists earlier ports.** `fortify-headers`, `musl`, `gcc`, `binutils`, `m4`, `tar`,
`diffutils`, `gawk`, `ncurses`, `readline` and `zlib` were installed by `20_selfhost`. A name an
earlier phase installed from the same recipe is skipped, so on an unchanged tree they cost nothing.
When one of their recipes has changed, the port rebuilds at this point, before anything in the
phase uses it.

Naming a port that an earlier phase already installs is called a [re-list]{.idx}. It is allowed
only in a pinned run; under a shelf heading it fails the
[closure check]{.idx term="phaseclosure.py"}.

Two ports of the run need a word of their own:

- [pkgconf](#port-pkgconf) is configured and built with [muon](#port-muon), an implementation of
  Meson in C whose `bootstrap.sh` needs only a C compiler. That lets muon be built before any
  `pkg-config` exists. pkgconf's `depends` names muon, and muon's names [scdoc](#port-scdoc), so
  both are installed ahead of pkgconf.
- [bash](#port-bash) is built here as a package for the first time: no phase before this one lists
  it. The port installs `bash` and its `sh` link over the copies the bootstrap left in `/usr/bin`
  (`/bin` is a link to `usr/bin`), and from then on owns them.

## When the environment changes

The environment is not the same from the first port of the phase to the last. Two blocks of
`script/env/chroot.env` check whether a program is installed. Every
[step](../17-appendices/glossary.md#step) (here, the install of one port) sources `chroot.env`
afresh, so the phase's environment changes part-way through, at the first step after each program
is installed:

- **Ninja.** Once [ninja](#port-ninja) has installed `/usr/bin/ninja`, every later step has
  [`script/bin`]{.idx} first on `PATH`, the list of directories the shell searches for a command.
  That directory holds two wrappers, small scripts that stand in front of the real program:
  - its `ninja` adds [`-j$KDOS_JOBS`]{.idx term="KDOS_JOBS"} to a call that names no job count (or,
    when the build shares a jobserver, hands ninja the jobserver instead), then runs
    `/usr/bin/ninja`. A jobserver is one pool of job slots that the build tools of several ports
    draw from;
  - its `meson` adds [`--wrap-mode=nodownload`]{.idx term="--wrap-mode=nodownload"} to every
    `meson setup` that chooses no wrap mode, so a subproject the source does not carry fails the
    configure by name instead of reaching for the network. Until the meson port is installed, it
    answers as a missing command.

  Before ninja is installed the wrappers stay off the `PATH`. A `ninja` wrapper with no
  `/usr/bin/ninja` behind it would make a configure probe pick a generator that cannot run.
- **ccache.** ccache is a compiler cache: it keeps the output of a compilation and reuses it when
  the same compilation is asked for again. Once [ccache](#port-ccache) is installed, every later
  CMake project is compiled through it, by way of `CMAKE_C_COMPILER_LAUNCHER` and
  `CMAKE_CXX_COMPILER_LAUNCHER`, with its cache in [`build/ccache`]{.idx}. CMake projects built
  before it, CMake itself among them, are compiled directly. Setting `KDOS_CCACHE=0` turns the
  cache off for the whole build. What the cache keys on and why a hit is byte-identical are in
  [The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache).

## What the phase provides

After the pinned run, the list is written in sections, one per shelf, each under a heading of the
form `# <shelf> — <description>`. The groups below are not those sections. They cut across the
shelves and sort the ports by what a later recipe gets from them.

### Build systems and build helpers

- from the pinned run: make, `file`, muon, pkgconf, libtool, autoconf, automake, m4, bison, flex,
  CMake, Meson and Ninja;
- from the `buildtools` shelf: [ccache](#port-ccache), [intltool](#port-intltool) and
  [itstool](#port-itstool);
- from `toolchain`: the assemblers [yasm](#port-yasm) and [nasm](#port-nasm), the generators
  [swig](#port-swig) and [gperf](#port-gperf), and the ELF tools [elfutils](#port-elfutils) and
  [patchelf](#port-patchelf). ELF is the file format of Linux programs and libraries.

### Perl, Python and Lua

[perl](#port-perl) and [python3](#port-python3) come from the pinned run. The other shelves add:

- **`python`**: the build backends a Python port's `pyproject.toml` names (setuptools, pip,
  flit-core, packaging, setuptools-scm, poetry-core, hatchling) and the modules they need.
- **`python-libs`**: Pygments, docutils, MarkupSafe, Jinja2, PyYAML and Sphinx, which
  documentation builds run. Jinja2 is also here because some C projects generate source from Jinja
  templates at build time; the list's own comment names libplacebo's shaders.
- **`perl-cpan`**: [perl-xml-parser](#port-perl-xml-parser), which intltool needs, with the modules
  it builds on.
- **`lang`**: [lua](#port-lua) (5.5) and [lua54](#port-lua54) (5.4), installed side by side with
  every path of the second one versioned, plus the four `lua54-*` modules without which Prosody
  does not start.

### The documentation toolchain

The `doctools` shelf holds:

- [texinfo](#port-texinfo) for info manuals;
- [mandoc](#port-mandoc), which reads the manual pages on the image;
- [help2man](#port-help2man), [doxygen](#port-doxygen) and [asciidoc](#port-asciidoc);
- [xmlto](#port-xmlto) with [docbook-xml](#port-docbook-xml), [docbook-xsl](#port-docbook-xsl) and
  [sgml-common](#port-sgml-common);
- [scdoc](#port-scdoc).

With [libxml2](#port-libxml2) and [libxslt](#port-libxslt) from `formats`, and Sphinx above, these
are the tools a port's own documentation build calls.

A build does not always survive without them. The list's comment on `help2man` notes that a
Makefile rule piping `$(PROG) --help` into it exits 127 when it is missing, and takes the build
with it.

### Init, devices, accounts and login records

The `base` and `auth` shelves hold the system's foundation:

- [sysvinit](#port-sysvinit), PID 1 and the commands that talk to it. PID 1 is the first process
  the kernel starts.
- [skalibs](#port-skalibs) and [utmps](#port-utmps), the utmp and wtmp service over musl. utmp and
  wtmp are the records of who is logged in and of past logins, and musl is the C library KDOS is
  built on. coreutils, sysvinit, util-linux and shadow are built against utmps, which the pinned
  run installs ahead of all four.
- [util-linux](#port-util-linux), [kmod](#port-kmod) and [eudev](#port-eudev), the device manager,
  which depends on both.
- [shadow](#port-shadow), the account tools, configured `--with-acl` and linked against utmps.
- The libraries they link from `base-libs`: [attr](#port-attr), [acl](#port-acl),
  [libcap](#port-libcap), [libcap-ng](#port-libcap-ng) and [libffi](#port-libffi), and
  [libseccomp](#port-libseccomp) from `containers`.
- [ca-certificates](#port-ca-certificates), the certificate store TLS clients read.
- [cyrus-sasl](#port-cyrus-sasl), the SASL mechanism loader, client side only.
- [openldap](#port-openldap), whose `libldap` serves curl's `ldap://` URLs and dirmngr's directory
  lookups.

What these are on a running system is in
[Boot and init](../../kdos/03-architecture/boot-and-init.md). Why utmps is required of every
reader and writer of the login records is in
[Login records](../../kdos/03-architecture/boot-and-init.md#login-records).

### The rest of the bootstrap's userland

The bootstrap installed a minimal userland by hand. `20_selfhost` rebuilt part of it (tar,
diffutils, gawk, m4 and the toolchain). This phase rebuilds the rest as ports:

- [coreutils](#port-coreutils), [grep](#port-grep), bash and make from the pinned run;
- [patch](#port-patch), [findutils](#port-findutils), [sed](#port-sed) and [gzip](#port-gzip) from
  the `base` shelf;
- xz from the `archiver` shelf.

Each port installs over the bootstrap's files and adopts them. Several gain what the bootstrap
build left out: coreutils is built against ACLs, extended attributes, libcap and utmps, and grep
with `--enable-perl-regexp` against PCRE2.

[which](#port-which), [less](#port-less) and [bc](#port-bc) join them as programs the bootstrap
did not have.

[The base userland](../../kdos/03-architecture/packaging.md#the-base-userland) says which package
owns each command-line name and gives the constraints on coreutils' configure line.

### The musl shims

[]{.idx term="musl shims"}musl leaves out some interfaces that glibc, the GNU C library, carries
and that ports expect. These ports supply them as libraries of their own:

| Port | What it supplies |
|---|---|
| [libintl](#port-libintl) | The gettext runtime, `libintl`: musl does not carry it in libc, and the gettext port is built `--disable-nls` |
| [argp-standalone](#port-argp-standalone) | glibc's `argp` argument parser |
| [musl-fts](#port-musl-fts) | `fts(3)`, the file-tree walk |
| [musl-obstack](#port-musl-obstack) | glibc's `obstack` allocator |
| [musl-rpmatch](#port-musl-rpmatch) | `rpmatch(3)`, the yes/no answer matcher |
| [musl-utils](#port-musl-utils) | The `getconf`, `getent` and `iconv` programs, from Alpine's musl package, which musl's own source does not carry |

[elfutils](#port-elfutils) depends on argp-standalone, musl-fts, musl-obstack and musl-rpmatch.
`musl-utils` is in the pinned run, with the rest of the userland every `build.sh` runs in.

### Libraries

The remaining sections install the libraries a large part of the tree links:

- **Compression and archives**: bzip2, xz, lz4, zstd, LZO, libarchive, Brotli.
- **Cryptography**: OpenSSL, with [openssl3](#port-openssl3) beside it as a runtime-only second
  version.
- **Networking**: nghttp2, ngtcp2, nghttp3, libidn2, libpsl, libssh2, curl, libuv, c-ares.
- **Formats and text**: Expat, libyaml, libxml2, libxslt, PCRE2.
- **Databases**: gdbm, SQLite.
- **Internationalisation**: libunistring, gettext, ICU.
- mpdecimal, which Python's `_decimal` module links.

The `vcs` shelf adds [git](#port-git) and [libgit2](#port-libgit2). cargo and cargo-c link libgit2
in `31_compilers`, and every Rust port's `git2` crate would otherwise compile it from a bundled
copy.

How two versions of one library live side by side, as `openssl3` and `lua54` do, is in
[A second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## When the phase is over

When the phase finishes:

- Every program a bootstrap step installed has been built again as a port, except kpkg and
  kinstall, which no phase rebuilds. The Linux API headers wait for the `linux` port of
  `60_kernel`.
- The tree can configure, compile and document a project in any of the common build systems, with
  the C, C++ and Fortran compilers of `20_selfhost`.
- It has no LLVM, no Rust, no Go and no Haskell yet; [Part VII](../07-compilers/intro.md) adds
  them.

A [snapshot](../17-appendices/glossary.md#snapshot) is an archive of a completed phase's result,
which a later build can restore and continue from. Snapshots are off by default. In a run that
writes them (`kdosbuild --snapshot`, or S in the startup picker), the phase's [snapshot]{.idx} is
the restore point in front of Part VII. A failure among the compilers restores this tree instead
of building this phase again (see
[Snapshots](../../kdos/05-developer/build-system.md#snapshots)).

## See also

- [The foundation and the compilers](../../kdos/05-developer/how-kdos-is-built.md#the-foundation-and-the-compilers-30_foundation-and-31_compilers): both phases in the whole journey
- [Package lists](../../kdos/05-developer/build-system.md#package-lists): pinned runs and shelf headings
- [Part V](../05-selfhost/intro.md): the ports this phase re-lists
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part VII](../07-compilers/intro.md): the next phase

<!-- book-nav -->
---

*Part VI. The build foundation.* Previous: [Part V. Self-hosting](../05-selfhost/intro.md) · [Contents](../README.md) · Next: [Part VII. Compilers](../07-compilers/intro.md)
