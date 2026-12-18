# Languages

<!-- kfs:phase 40_lang -->

This part covers `40_lang`, the first of the five userland
[phases](../../kdos/06-reference/glossary.md#phase). A phase is one stage of the build, and
"userland" means the programs and libraries that run above the kernel. Read this part if you are
building KDOS past the compilers. Read it too if you are adding a Python module, a Perl module or a
developer tool and need to know where it goes.

The phase installs language modules and developer tools. What they have in common is that
everything they depend on is in place once [Part VII](../07-compilers/intro.md) is done:

- the `python3-*` and `perl-*` modules
- a few more language implementations
- build helpers, debuggers, tracers and language servers
- documentation tools
- the version-control tools that work beside git

Each of these is a [port](../17-appendices/glossary.md#port): one piece of software as the tree
describes it, with the files that build it.

This introduction has four sections:

- what decides that a port belongs in this phase
- how the phase's list is filed by [shelf](../../kdos/06-reference/glossary.md#shelf), the
  subject a port is filed under
- how the phase's environment differs from the compilers phase's
- which of its ports have a full page

The package pages follow, in one chapter per shelf, in the shelves' own order. Within a shelf, they
are in the order [kpkgdepends]{.idx} builds them. kpkgdepends is the tool that turns a list of
ports into the order they must be installed in.

## What belongs here

Every file of the phase's list opens with the same statement of the rule:

<!-- kfs:include script/phases/40_lang/packages.d/buildtools.txt lines=15-17 pin=a5463e187cae -->

Two things decide a port's phase: its subject, and how far its dependency closure reaches. A
port's [closure]{.idx term="dependency closure"} is everything it depends on, together with
everything those ports depend on in turn.

- A Python module whose closure stops at the compilers is a `40_lang` port.
- A Python module that needs GTK is not, whatever its shelf. A phase may build only on what the
  phases before it installed, and GTK is not installed yet. The `python-gui` modules therefore
  have their pages in Parts IX to XI, beside the libraries they bind.

The rule, with the phase each kind of port goes to, is in
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port). A
check, [`testing/phaseclosure.py`]{.idx term="phaseclosure.py"}, enforces it (see
[Every phase installs exactly its list](../../kdos/05-developer/build-system.md#every-phase-installs-exactly-its-list)).

The ports that every recipe builds with are not here. Perl and Python, the autotools, CMake,
Meson and Ninja, the Python packaging chain under Sphinx, and git itself are
[Part VI](../06-foundation/intro.md)'s. This phase adds to them.

## The list, by shelf

The phase's list names the ports it installs. It is a directory,
[`script/phases/40_lang/packages.d/`]{.idx term="packages.d"}, with one file per shelf. Each file
is named after its shelf: `devtools.txt` holds the `devtools` ports this phase installs. The files
are read in byte order as if they were one list (see
[Package lists](../../kdos/05-developer/build-system.md#package-lists)).

A list can also fix the order of some ports by hand. A [pinned run]{.idx} is a run of ports whose
order a comment in the list pins. In a `packages.d/` directory such runs go in a file called
[`00-order.txt`]{.idx}, which is read before every shelf's file. This phase has no `00-order.txt`
and so no pinned run. Every port's position comes from its dependencies and from where its name
stands in the list.

The chapters below take the shelves in the order of [`ports/shelves`]{.idx}. The ones that carry
the phase are these:

`toolchain`
: Additions to the compilers rather than compilers:

  - `musl-ldd` and `musl-locales` for the C library
  - LLVM's `libclc`
  - `libunwind-nongnu`, which unwinds another process or a core file as well as its own
  - Crubit's `cc_bindings_from_rs`, which writes C++ headers for calling Rust crates

`buildtools`, `lang`
: Build helpers that only some recipes use, such as SCons, GN, `autoconf-archive` and `unifdef`.
  Also the language implementations whose closure ends at the compilers: LuaJIT, Duktape, OCaml,
  and the JavaScript tooling esbuild, yarn and `typescript-go`.

`devtools`
: Three groups of developer tools:

  - debuggers, tracers and analysers: `strace`, `ltrace`, Valgrind, and the BPF tools `libbpf`,
    `bpftool` and `bcc`
  - the language servers `rust-analyzer`, `gopls` and `zls`
  - command-line developer tools such as `just`, `hyperfine` and `difftastic`

`vcs`, `doctools`
: Version-control front ends and extensions (`tig`, `lazygit`, `gh`, `jujutsu`, `git-lfs`), and
  documentation tools: the Linux `man-pages`, `typst`, `cmark`, `discount` and `gtk-doc`.

`python` and the `python-*` shelves
: `python` holds the build backends and extension tooling a module's build runs: `wheel`,
  `cython`, `maturin`, `meson-python`, `scikit-build-core`, `pybind11` and the rest.
  `python-libs`, `python-net`, `python-sci`, `python-dev` and `python-hw` hold runtime modules,
  by subject. The recipes follow the module shape of
  [Canonical build shapes](../../kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).

`perl-cpan`
: CPAN modules beyond the ones Part VI installed.

A chapter lists its ports in build order, but the build does not go shelf by shelf. kpkgdepends
walks the whole list and installs each port after what it depends on. A `python` port can
therefore build before a `devtools` one that comes earlier in the book. The *Phase* row of each
package page gives the port's place in the phase's real order.

## The environment

Each phase has a file of environment variables, the settings its build commands run with. This
phase's is `script/phases/40_lang/phase.env`. The other userland phases' files differ from it only
in the comment that names the phase and in its title and description:

<!-- kfs:include script/phases/40_lang/phase.env lines=23-26 pin=50eb5ec04ff4 -->

The file differs from `31_compilers`' in two ways:

- It has no `LD_LIBRARY_PATH` line.
- It sets [`PORT_REPO`]{.idx}, the list of directories kpkg searches for recipes. kpkg is the
  KDOS package manager, and a recipe is a port's build files. The value names `/kdos/src/system`
  and `/kdos/src/art` beside `/ports/core`. `31_compilers` sets none, so kpkg takes the list in
  `/etc/kpkg.conf`, and the only one of those directories that exists in the
  [chroot](../17-appendices/glossary.md#chroot) is `/ports/core`.

KDOS's own programs can therefore be found from this phase on (see
[Where kpkg looks for a port](../../kdos/05-developer/build-system.md#where-kpkg-looks-for-a-port)).
This phase builds none of them. Parts IX, X, XI and XIII do.

A third difference comes from the shared `script/env/chroot.env`, which every chroot phase
sources. A crate is a Rust package, and a `-sys` crate is one that wraps a C library. From this
phase on the shared file exports the switches for Rust's [`-sys` crates]{.idx}:

<!-- kfs:include script/env/chroot.env lines=185-202 pin=27d26b31dbd0 -->

`BASH_SOURCE[1]` is the path of the `phase.env` that sourced the file. The `case` uses it to keep
the switches out of `20_selfhost`, `30_foundation` and `31_compilers`, and to export them in every
later phase.

With the switches set, a Rust program that would compile its own copy of libgit2, oniguruma,
SQLite or zstd links the system's library instead, found through its pkg-config file. The program
then carries a [`DT_NEEDED`]{.idx} entry for the shared library, the record in a program that
names a shared library it loads when it starts. A security fix to the library reaches the program
without a rebuild.

When a crate cannot use the system's library, its build script fails and names the library. That
happens in two cases, and they have different fixes:

- **The library is not installed.** List its port in the port's `depends`.
- **The crate asks for a version the installed library does not satisfy.** Here `depends` changes
  nothing, because the library is already there. Move the library's port to a version the crate
  accepts, or move the port to a version whose crate accepts the installed library.

## Which ports have full pages

Every port has a page in this book, and its [tier](../17-appendices/glossary.md#tier) decides
which kind. Tier A and Tier B ports get a full page. Every other port has a card, a compact page
of its recipe's facts (see
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)).

No port of this phase is named in `docs/kfs/data/tier-a.txt`, so none is [Tier A]{.idx}. A port
here has a full page when it is [Tier B]{.idx}, and in this phase that is mostly for one reason:
it [vendors]{.idx term="vendoring"} its dependencies. The Rust and Go tools (`rust-analyzer`,
`ruff`, `gh`, `jujutsu` and others) and some Python modules carry a second tarball, a
[bundle]{.idx term="vendor bundle"} of their dependencies made in advance so that the build needs
no network. The recipe's `vendoring =` key names the bundle's kind (see
[Vendoring](../../kdos/05-developer/writing-ports.md#vendoring)).

The other Tier B ports are there for one of three other reasons:

- they carry a patch
- they have a long `build.sh`
- they are dependencies of 20 or more ports, as `python3-wheel`, `python3-cython` and
  `python3-typing-extensions` are of Python modules across the tree

## See also

- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the five phases in the whole journey
- [Phases, package lists and shelves](../../kdos/03-architecture/packaging.md#phases-package-lists-and-shelves): how a phase and a shelf differ
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): the steps every port below goes through
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part IX](../09-system/intro.md): the next phase

<!-- book-nav -->
---

*Part VIII. Languages.* Previous: [Part VII. Compilers](../07-compilers/intro.md) · [Contents](../README.md) · Next: [Part IX. System](../09-system/intro.md)
