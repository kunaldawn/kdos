# Languages

<!-- kfs:phase 40_lang -->

`40_lang` installs language modules and developer tools. Everything they depend on is there once
[Part VII](../07-compilers/intro.md) is done, and none of them needs graphics.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends]{.idx} builds them. The build itself does not go shelf by shelf, and the *Phase*
row of each page gives the port's real place.

## What belongs here

<!-- kfs:include script/phases/40_lang/packages.d/buildtools.txt lines=15-17 pin=a5463e187cae -->

A port's subject and its dependencies decide together. A Python module that needs nothing more than the
compilers is here. One that needs GTK is not, because GTK is not installed yet, and its page is in Parts
IX to XI. See
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

Python and Perl themselves, CMake, Meson, Sphinx and git are in [Part VI](../06-foundation/intro.md).

## The list, by shelf

The list is the directory [`script/phases/40_lang/packages.d/`]{.idx term="packages.d"}, with one file
for each shelf:

`toolchain`
: Additions to the compilers: `musl-ldd`, `musl-locales`, `libclc`, `libunwind-nongnu` and
  `crubit`, which writes C++ headers for Rust crates.

`buildtools`, `lang`
: Build tools that few recipes use, such as SCons and GN. Languages: LuaJIT, Duktape, OCaml, and esbuild,
  yarn and `typescript-go` for JavaScript.

`devtools`
: Debuggers and tracers (`strace`, `ltrace`, Valgrind, `bpftool`, `bcc`), language servers
  (`rust-analyzer`, `gopls`, `zls`), and tools such as `just` and `hyperfine`.

`vcs`, `doctools`
: Tools beside git (`tig`, `lazygit`, `gh`, `jujutsu`, `git-lfs`) and for documents (`man-pages`,
  `typst`, `cmark`, `gtk-doc`).

`python`, and the `python-*` shelves
: What a module's build needs, such as `cython` and `maturin`, and then the modules, by subject.

`perl-cpan`
: Perl modules.

## The environment

<!-- kfs:include script/phases/40_lang/phase.env lines=23-26 pin=50eb5ec04ff4 -->

[`PORT_REPO`]{.idx} names the directories kpkg searches for recipes. From this phase on it finds
[KDOS's own programs](../../kdos/05-developer/build-system.md#where-kpkg-looks-for-a-port) under
`src/system` and `src/art`, though this phase builds none.

From here on `chroot.env` also sets the switches that make Rust's [`-sys` crates]{.idx} link the system's
libraries instead of compiling copies:

<!-- kfs:include script/env/chroot.env lines=185-202 pin=27d26b31dbd0 -->

A Rust program then gets a security fix to libgit2, oniguruma, SQLite or zstd without being rebuilt. When
a crate cannot use the system's library, its build stops and names the library:

- **The library is not installed.** Add its port to `depends`.
- **The installed version does not suit the crate.** Move the library's port or this port to a version
  that fits. Adding to `depends` does nothing here.

## Which ports have full pages

Most ports here have a card (see
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)). Most of those with a full page
are Rust and Go tools that carry a [vendor bundle](../17-appendices/glossary.md#vendor-bundle) of their
dependencies.

## See also

- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the five phases in the whole build
- [Phases, package lists and shelves](../../kdos/03-architecture/packaging.md#phases-package-lists-and-shelves): how a phase and a shelf differ
- [Python, Perl, Haskell, Node and OCaml modules](../../kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules): how a module's recipe is written

<!-- book-nav -->
---

*Part VIII. Languages.* Previous: [Part VII. Compilers](../07-compilers/intro.md) · [Contents](../README.md) · Next: [Part IX. System](../09-system/intro.md)
