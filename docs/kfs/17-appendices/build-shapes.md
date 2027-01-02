# Canonical build shapes

Almost every `build.sh` in the tree is one of these shapes, one per build system, changed only where the
project needs it. Each section shows the shape and links to the part of
[Writing ports](../../kdos/05-developer/writing-ports.md#canonical-build-shapes) that explains it. The
[flag glossary](flag-glossary.md) explains each switch.

## What every shape can count on

bash runs `build.sh` in the unpacked source and stops at the first command that fails. These variables are
set:

| Variable | Is |
|---|---|
| `$name`, `$version`, `$release` | The recipe's own values, with every helper it defines |
| `$PKG` | The empty [staging tree](glossary.md#staging-tree). Every shape installs here, never into `/` |
| `$SRC` | The unpacked source, and the working directory |
| `$SRC_ROOT` | The directory above it, where a second tarball is unpacked |
| `$PORT_SRC` | The port's directory, with its patches and [vendor bundle](glossary.md#vendor-bundle) |

They are not exported, so a program the script starts does not see them.
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md#build) shows the script that sets them.

The phase exports the compiler, the release flags, the job count and the settings that make two builds
equal. They come from `script/env/chroot.env`:

<!-- kfs:include script/env/chroot.env -->

So no shape names a compiler, an optimisation level or a job count. To change the flags, extend them:
`export CFLAGS="$CFLAGS -Wno-error"`. A plain assignment would drop the hardening. See
[The release flags](../../kdos/05-developer/writing-ports.md#the-release-flags).

When the script is done, kpkg tidies the staging tree, checks it and packs it. No recipe does
[any of that](../../kdos/05-developer/writing-ports.md#what-kpkg-does-around-buildsh) itself.

## autotools

For a project with a `configure` script. [pv](#port-pv) and [acl](#port-acl) use it:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=445-447 pin=1455cb9a0681 lang=bash -->

`--sysconfdir=/etc` is there because a recipe built outside the chroot phases does not read the site file
that sets it, `script/env/config.site`. See [autotools](../../kdos/05-developer/writing-ports.md#autotools).

## meson

For a project with a `meson.build`:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=460-463 pin=f119190e4a66 lang=bash -->

- **`--libdir=lib`** keeps the package out of `lib64`, which the
  [package lint](glossary.md#package-lint) refuses.
- **`--buildtype=release`** is needed because meson's default is a debug build.
- **Each `-D` option** is spelt as in the project's `meson_options.txt` or `meson.options`. meson stops on
  one it does not know.

The `meson` and `ninja` that run are the tree's wrappers in `script/bin/`. The first stops a setup from
downloading a missing subproject, and the second adds the job count. See
[meson](../../kdos/05-developer/writing-ports.md#meson).

## cmake

For a project with a `CMakeLists.txt`. This form builds with make:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=484-489 pin=d390ab3f3189 lang=bash -->

Most ports use Ninja, as the KDE Frameworks do. This is [karchive](#port-karchive):

<!-- kfs:include ports/core/kf6/karchive/build.sh -->

- **`-DCMAKE_POLICY_VERSION_MINIMUM=3.5`** lets the tree's CMake 4 accept a project written for an older
  one.
- **Release** adds `-O3 -DNDEBUG` after the exported flags, so assertions are off.
- **A misspelt option** is only a warning. Read the log.
- **`KDE_INSTALL_LIBDIR=lib`** is for KDE projects, which choose `lib64` by themselves.

See [cmake](../../kdos/05-developer/writing-ports.md#cmake) and
[KDE Frameworks, Plasma and Gear](../../kdos/05-developer/writing-ports.md#kde-frameworks-plasma-and-gear).

## cargo

For a Rust program. Its crates come from a [vendor bundle](../01-preparing/sources.md#vendor-bundles), with
no network:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=505-511 pin=56bff5f813e7 lang=bash -->

The `RUSTFLAGS` line is required, and preflight checks it. Without it the program is linked statically, and
a crate that uses a system library fails to link or carries a private copy. `cargo build` installs nothing,
so the recipe copies the program. See [rust](../../kdos/05-developer/writing-ports.md#rust).

## go

For a Go program, also from a vendor bundle:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=545-548 pin=945a281da9a7 lang=bash -->

`-ldflags "-s -w"` leaves out the debug information, which kpkg would not strip, and preflight checks it.
A recipe that sets `GOFLAGS` extends the exported value. See [go](../../kdos/05-developer/writing-ports.md#go).

## Python, with pip

Most Python ports are one line. This is [python3-calver](#port-python3-calver):

<!-- kfs:include ports/core/python/python3-calver/build.sh -->

A package that needs something no port has takes it from a vendor bundle. The bundle of
[python3-jinja2](#port-python3-jinja2) holds `flit_core`, the tool that builds it:

<!-- kfs:include ports/core/python-libs/python3-jinja2/build.sh -->

- **`--no-index`** keeps pip off the network, and **`--find-links=vendor`** points it at the bundle.
- **`--no-deps`** installs this package alone.
- **`--no-build-isolation`** builds with the tools already installed as ports. `python3-jinja2` leaves it
  out, so pip takes `flit_core` from the bundle.
- **`--ignore-installed`**, with `--root=$PKG`, keeps pip from removing the copy installed in the build
  system.

See [The three Python keys](../../kdos/05-developer/writing-ports.md#the-three-python-keys).

## qmake

For a Qt project with a `.pro` file:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=573-576 pin=3c09c3145853 lang=bash -->

qmake reads no flags from the environment, so the three `QMAKE_*_RELEASE` variables carry them.
`INSTALL_ROOT` is its name for the staging directory. See
[qmake](../../kdos/05-developer/writing-ports.md#qmake).

## Perl modules

For a module with a `Makefile.PL`. Most `perl-*` ports are exactly this script, here
[perl-authen-sasl](#port-perl-authen-sasl)'s:

<!-- kfs:include ports/core/perl-cpan/perl-authen-sasl/build.sh -->

`INSTALLDIRS=vendor` installs under `vendor_perl`, and leaves `site_perl` for modules you install yourself.
The `find` lines delete `.packlist` and `perllocal.pod`, which the install writes, and the directories that
leaves empty. Two packages with a `perllocal.pod` would conflict. A module with C code takes perl's own
compiler settings, so the recipe adds no flags.

## Plain make

For a project with only a makefile:

<!-- kfs:include docs/kdos/05-developer/writing-ports.md lines=629-631 pin=88831e0ba377 lang=bash -->

Export the flags; do not pass them to `make`. A variable on its command line replaces what the makefile
itself adds, such as `-fPIC`. The exception is a makefile that assigns `CFLAGS` outright. See
[make-only](../../kdos/05-developer/writing-ports.md#make-only).

## Install only

For a font, a script or data that needs no build. This is all of [font-carlito](#port-font-carlito):

<!-- kfs:include ports/core/fonts/font-carlito/build.sh -->

`install -m` sets the mode, `-D` creates the directories above the file, and `-d` creates a directory. The
recipe does not run `fc-cache`: kpkgadd rebuilds the font cache. See
[Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes).

## Other build systems

Writing ports also has [zig](../../kdos/05-developer/writing-ports.md#zig),
[java](../../kdos/05-developer/writing-ports.md#java),
[SCons and waf](../../kdos/05-developer/writing-ports.md#scons-waf-and-other-build-tools), and
[Haskell, Node and OCaml](../../kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).
The checks in [Every port](../../kdos/05-developer/writing-ports.md#every-port) hold for all of them.

## See also

- [Flag glossary](flag-glossary.md): the switches the recipes use most
- [Writing ports](../../kdos/05-developer/writing-ports.md): the whole recipe format
- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): what runs around a `build.sh`

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 454.* Previous: [Part XVII. Appendices](intro.md) · [Contents](../README.md) · Next: [455. Flag glossary](flag-glossary.md)
