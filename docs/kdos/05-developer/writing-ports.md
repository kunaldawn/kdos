# Writing ports

A [port](../06-reference/glossary.md#port) is the recipe for one package: what it is called, where
its source comes from, and the commands that build it. The tree holds about 2,500 under
`ports/core`, and KDOS's own programs under `src/` use the same format. This chapter is the
reference for that format. Read [the worked example](#worked-example-frotz) and
[Adding a port](#adding-a-port-end-to-end) first, and the rest when a port needs it.

When a build fails, go to [Build troubleshooting](build-troubleshooting.md).

## Anatomy of a port

A port is a directory:

```text
ports/core/games-rpg/frotz/
├── kpkgbuild                  metadata: parsed, never run
├── build.sh                   the build: ordinary bash
├── postinstall.sh             optional: runs on the target at install
├── *.patch                    optional: applied by build.sh
├── kfs.md                     optional: why the flags and patches are what they are
└── frotz-2.55.tar.gz          the source: fetched, not in git
```

You write `kpkgbuild` and `build.sh`. `make fetch` puts the source beside them, and its `sha256 =`
line in the recipe says which bytes it must be.

Any other file the build needs, such as a licence text or a configuration file, can sit in the
directory too, and `build.sh` reads it from `$PORT_SRC`. Everything there except `kfs.md` is part of
the [recipe hash](../03-architecture/packaging.md#e--the-recipe-hash), directly or through its
`sha256 =` line, and a changed hash rebuilds the port. So does a stray editor backup: keep the
directory clean.

### Shelves, and how a port is found

`games-rpg` is the port's **shelf**, the subject it is filed under. `ports/shelves` is the closed
list of them. [Choosing a shelf](#choosing-a-shelf) has the rules.

A port's identity is its bare name. `name =` equals the directory's name, one name is one port
across every shelf and every `src/` area, and `depends` lines, package lists and commands never
spell the shelf. Moving a port is one `git mv ports/core/<old>/<name> ports/core/<new>/`, and it
rebuilds nothing. Only a `.gitignore` pattern that spells the old path has to follow, and preflight
names it.

`kpkg` searches the repositories in `PORT_REPO`, at most eight, in order. In each it tries
`<repo>/<name>/` and then `<repo>/<shelf>/<name>/`. The first repository with the name wins, and a
name found twice inside one repository is an error. Each phase sets its own `PORT_REPO`:

| Phases | `PORT_REPO` |
|---|---|
| `20_selfhost`, `30_foundation`, `31_compilers` | `/ports/core` |
| `40_lang` to `44_apps`, `60_kernel` | `/ports/core /kdos/src/system /kdos/src/art` |
| `50_desktop` | `/ports/core /kdos/src/system /kdos/src/art /kdos/src/desktop /kdos/src/daemons` |

### A port of KDOS's own

KDOS's own programs live at `src/<area>/<name>/`, where the area is `system`, `art`, `desktop` or
`daemons`. Such a recipe has no `source =` line. `$SRC` starts empty, and `build.sh` compiles out of
`$PORT_SRC`, as `kdos-theme` does:

```bash
LIBS="$PORT_SRC/../../libs"

gcc $CFLAGS -O2 -std=gnu11 -D_GNU_SOURCE -Wall -Wextra \
	-I"$LIBS/libkbase" -I"$LIBS/libkcolor" -I"$PORT_SRC" \
	-o kdos-theme \
	"$PORT_SRC"/*.c \
	"$LIBS"/libkbase/*.c "$LIBS"/libkcolor/*.c -lpng -lm $LDFLAGS

install -Dm755 kdos-theme "$PKG/usr/bin/kdos-theme"
```

The recipe hash of these ports also covers the whole of `src/libs`, so an edit to any library
rebuilds every one of them. A Qt piece uses CMake; see
[Writing desktop software](writing-desktop-software.md#the-buildsh).

### A meta port

A meta port installs a group of ports under one name. It has no source, its `build.sh` is the banner
alone, and its `depends` names the group. `kde-all` is one:

```ini
name        = kde-all
version     = 1
release     = 1
description = All of KDE: the Plasma session and every KDE Gear application, as the two metas kde-plasma and kde-gear
homepage    = https://github.com/kunaldawn/kdos
license     = MIT
depends     = kde-plasma kde-gear
```

KDE has eleven: `kde-plasma`, eight `kde-gear-*` metas (one per kind of application), `kde-gear` for
those eight, and `kde-all`. They are listed in the `meta` section of `50_desktop`. Two rules:

- A `depends` line names at most 128 ports, so a longer group is split.
- Every Gear application no other port depends on is named by exactly one `kde-gear-*` meta.
  Preflight checks this.

## kpkgbuild

Every recipe file opens with the KDOS banner, copied verbatim from any other recipe. Preflight fails
a `kpkgbuild`, `build.sh` or `postinstall.sh` without it. Then come `key = value` lines. This is
frotz's, with its checksum shortened:

```ini
name        = frotz
version     = 2.55
release     = 1
source      = $name-$version.tar.gz::https://gitlab.com/DavidGriffith/frotz/-/archive/$version/frotz-$version.tar.gz
sha256      = a8c4c4d7…  frotz-2.55.tar.gz
description = Z-machine interpreter — Infocom-era interactive fiction in a terminal
homepage    = https://661.org/proj/if/frotz/
license     = GPL-2.0-or-later
depends     = ncurses pkgconf
```

`kpkg` reads the file with its own parser and never executes it. Blank lines and lines starting with
`#` are skipped. A file without `name`, `version` or `release` is refused as `not a recipe`.

### Keys the package manager reads

`kpkg` itself needs only `name`, `version` and `release`. Preflight also refuses a recipe without
`description`, `homepage` or `license`. Only `source`, `sha256` and `pypackages` may repeat.

| Key | Means |
|---|---|
| `name` | The package name |
| `version` | Upstream's version, with no hyphen: write `1.9.0-Jumbo-1` as `1.9.0.jumbo1` and keep upstream's form in a helper |
| `release` | The recipe's own revision; see below for when to raise it |
| `source` | A URL, a `filename::url` pair, or a file name beside the recipe |
| `sha256` | `<64 hex>  <filename>`, one line per source, vendor bundle or other hashed file |
| `description` | One line, the same text as the port's row in [the ports catalogue](../06-reference/ports-catalogue.md) |
| `homepage` | Upstream's home page |
| `license` | An SPDX expression, such as `GPL-2.0-or-later` or `MIT OR Apache-2.0` |
| `depends` | The ports that must be installed before this one builds: one line, at most 128 names |
| `replaces` | Packages whose paths this one may take over |
| `runtime` | Ports loaded by name at run time that no file of the package shows |
| `facet_dev` | Globs of files that belong to the development [facet](../03-architecture/packaging.md#facets) |
| `vendoring` | `rust`, `go`, `python`, `haskell` or `node`; see [Vendoring](#vendoring) |
| `pypackages` | An explicit list of Python packages to vendor |
| `secdb` | The port's name in the security database, when it differs |
| `bench`, `bench_setup` | A command `kdos march` times, and one to run once before it |

**`release`.** Raise it when the recipe hash cannot see a reason to rebuild, such as an edited file
under `fs/`, and in every consumer of a library whose soname changed. Between two releases, also
raise it in every changed port under `src/`, and in any other port whose package now differs at the
same version. A machine with one slot updates a package only when its version or release moved.
`ports/kept-v0.5` lists the changed ports whose previous build still serves.

**`license`.** `kpkg` copies a licence text from the top of the source. `build.sh` installs one that
lives elsewhere: `install -Dm644 <file> "$PKG/usr/share/licenses/$name/<file>"`. A port on the ISO
whose licence is a `LicenseRef-` id, or a Creative Commons NC or ND one, stops `make sitecheck`
until that id is in `LICENCE_LIMITS` or `LICENCE_READ` in `script/site/mksite.py`.

**`depends`.** A second `depends` line is ignored, and a line of more than 128 names is refused.

**`replaces`.** Without it, `kpkgadd` refuses a path another package owns. Use it only when this
package is meant to supersede those files, and name the other package in `depends` too, because that
package is refused if it installs second. A path claimed by accident is fixed by not installing it.
See [Who owns a file](../03-architecture/packaging.md#who-owns-a-file).

**`runtime`.** Use it for a plugin found in a directory, a library opened with `dlopen()` or a
Python module the scan misses. It is not a dependency: a port that must also be installed first goes
in `depends` too. A port listed in `ports/buildonly` reaches a machine only when the scan finds the need
or this line names it. See [Run-time needs](../03-architecture/packaging.md#run-time-needs).

Write `description`, `homepage`, `license`, `depends`, `replaces`, `runtime`, `facet_dev`, `secdb`
and the `bench` keys without `$` references: they are read literally.

### Keys other tools read

`kpkg` treats these as helpers. Another tool gives each its meaning:

| Key | Read by | Means |
|---|---|---|
| `vendordir` | `ports/fetch` | The directory the vendoring tool runs in, when it is not the top of the source |
| `vendorsync` | `ports/fetch` | More Cargo manifests for the same bundle, relative to `vendordir` |
| `hsplan` | `ports/fetch` | The bootstrap plan that is the [Haskell](#the-haskell-bundle) dependency set |
| `pyrequirements` | `ports/fetch` | `no`: `requirements.txt` is not the dependency set |
| `pyruntime` | `ports/fetch` | `no`: do not vendor run-time dependencies |
| `npmflags` | `ports/fetch` | Words added to `npm install` |
| `group` | `ports/update`, preflight | Ports bumped together; `plasma` and `gear` also place a port in a KDE release set |
| `series` | `ports/update` | The version line the port stays on, such as `21` or `5.4` |
| `devseries` | `ports/update` | `odd-minor`, `preview-minor` or both: how upstream numbers development releases |
| `watch` | `ports/update` | Where upstream lists its releases |

### Recipe helpers

Any other key is a helper, a variable for your own use. A recipe holds at most 32. Put them between
`release` and `source`: each value is expanded as it is read, so a helper sees `$version` and the
helpers above it, and a reference to a later one expands to nothing. Helpers reach `build.sh` as
shell variables.

```text
$var   ${var}   ${var#p}   ${var##p}   ${var%p}   ${var%%p}
${var/a/b}      ${var//a/b}            ${var:off:len}
```

`#` and `%` take `*` and `?`; the needle of `/` is literal. There is no command substitution.
`${version//./}` drops the dots, and `v${version:0:1}.x` makes the kernel's directory name.

### Sources, and what each one becomes

| Source | Saved as |
|---|---|
| The first URL, with an archive extension | `<name>-<version>.<ext>`, whatever the URL says |
| A later URL | The URL's file name |
| `filename::url` | `filename` |
| A bare file name | Looked for beside the recipe |

| Source | Before `build.sh` runs |
|---|---|
| The first, a tarball | Unpacked into `$SRC`, its top directory stripped |
| A later tarball | Unpacked into `$SRC_ROOT`, beside `$SRC`, not stripped |
| Anything else, `.zip` and `.tar.zst` included | Copied into `$SRC` as it is |

List the archive with `tar -tf` before you write the recipe. Four layouts need care:

- **Several entries at the top level.** The strip mangles them. Unpack it yourself, with a
  `tar x… $PORT_SRC/…` line in `build.sh`.
- **Paths that begin with `./`.** The strip removes only the `.`, so `cd` into the directory below.
- **A later tarball whose top directory is `<name>-<version>`.** It unpacks over the first source
  without a message.
- **A submodule.** A release archive carries its directory empty. Add the submodule as a later
  `source`, or make it a port.

### Checksums

Every source needs a `sha256 =` line, matched by file name and not by position. Before unpacking,
`kpkg` checks every line whose file is present, a vendor bundle's included. A wrong file stops the
build with `sha256 MISMATCH for <file>`, and a source with no line stops it with
`No sha256 for <file> in the recipe`.

`KDOS_ALLOW_UNVERIFIED=1` lets one unhashed build through while you bring a port up, but only where
you run `kpkg` by hand: on a KDOS system or in a `script/chroot/enter.sh` shell. `make build` cannot
pass it, and preflight refuses a recipe that names it.

`kpkg` looks for a source in the port directory and then in `/var/cache/kpkg/sources`
(`SOURCE_DIR` in `/etc/kpkg.conf`).

## build.sh

`build.sh` turns the unpacked source into files under `$PKG`. `kpkg` sources it in bash under
`set -e`, in `$SRC`. A failing command stops the build; a failure in the middle of a pipeline does
not, and an unset variable expands to nothing. The output goes to `build/logs/<phase>/`.

| Variable | Is |
|---|---|
| `$name`, `$version`, `$release`, every helper | From the recipe |
| `$PKG` | The staging tree, `$SRC_ROOT/pkg`. Install here, never into `/` |
| `$SRC` | The unpacked source and the working directory, `$SRC_ROOT/<name>-<version>` |
| `$SRC_ROOT` | `$WORK_DIR/<name>`, where a later tarball lands |
| `$PORT_SRC` | The port's directory, with its patches and vendor bundle |
| `$PKGNAME` | `<name>-<version>-<release>.tar.xz` |
| `$SOURCE_DIR`, `$WORK_DIR`, `$PACKAGE_DIR`, `$PORT_REPO`, `$PKGDB_DIR` | From `/etc/kpkg.conf`, or the environment |

These are shell variables, not exported, so `make` does not see them unless you export them. The
phase exports the rest: `CC=gcc` and `CXX=g++` from `30_foundation` on, the
[release flags](#the-release-flags), the job count, and the reproducibility settings
(`SOURCE_DATE_EPOCH`, `TZ=UTC`, `LC_ALL`). They come from `script/env/chroot.env` and
`script/env/common.env`.

**The job count is `$KDOS_JOBS`.** It is also exported as `MAKEFLAGS=-j$KDOS_JOBS`,
`CMAKE_BUILD_PARALLEL_LEVEL` and `CARGO_BUILD_JOBS`, and `script/bin/ninja` adds it to a `ninja` call
that names none. Pass it only to a build system of its own, and never use `nproc`, which ignores the
limit of one job per 2 GiB of memory. Two cases need more:

- A recipe that lowers `KDOS_JOBS` unsets `KDOS_JOBSERVER`, `GNUMAKEFLAGS` and `CARGO_MAKEFLAGS` on
  the same line, or those tools keep taking jobs from the whole build's count.
- A recipe that clears `MAKEFLAGS` to run one `make` serially clears `GNUMAKEFLAGS` with it.

### What kpkg does around build.sh

A recipe does none of this itself. `kpkg`:

1. sets the umask to `022`, checks the hashes and unpacks the sources;
2. replaces every `config.guess` and `config.sub` older than automake's, so `configure` sees a musl
   machine;
3. runs `build.sh`;
4. adds `postinstall.sh` to the package;
5. deletes libtool `.la` files and the [shared indexes](#shared-indexes) `usr/share/info/dir`,
   `mimeinfo.cache` and `fonts.dir`;
6. copies the files at the top of `$SRC` named `LICENSE*`, `LICENCE*`, `COPYING*`, `COPYRIGHT*` or
   `NOTICE*`, and a `LICENSES/` directory, to `/usr/share/licenses/<name>/`, without replacing what
   `build.sh` put there;
7. applies the [size and language policy](#size-and-language-policy);
8. compiles the Python bytecode;
9. runs the [package lint](#what-the-package-lint-refuses);
10. packs `$PKG` so that two builds of one tree give the same bytes.

A `license =` of KDOS's own work that names `MIT`, in a recipe with no `source`, gets a link to
`/usr/share/licenses/kdos/LICENSE`. A port under `MIT AND` another licence installs the other text
itself.

#### Debug information

No package ships DWARF debug information, and `kpkg` does not strip it for you. Turn it off by flag:

- Use the build system's release mode: `--buildtype=release`, `-DCMAKE_BUILD_TYPE=Release`, Go's
  `-ldflags "-s -w"`.
- Put `-g0` at the end of `CFLAGS` when the build adds `-g` ahead of them.
- Add `-Wl,--strip-debug` to `LDFLAGS` when a makefile adds `-g` after them, as frotz's does.
- Run `strip --strip-debug` on the installed file when a compiler writes DWARF with no switch.

Keep the symbol table. `make debuginfo` lists what a built tree still carries, and fails above 1 MiB.

## Canonical build shapes

Start from the shape for the project's build system and change only what it needs. Every shape builds
a release: optimised, without debug information, and with upstream's SIMD code on.

### The release flags

From `20_selfhost` on, `script/env/chroot.env` exports these, so a recipe does not:

| Variable | Value |
|---|---|
| `CFLAGS` | `-O2 -pipe -std=gnu11 -fPIC -fno-semantic-interposition -fstack-clash-protection -D_FORTIFY_SOURCE=2 -isystem /usr/include/fortify -ffile-prefix-map=/var/cache/kpkg/work=/build` |
| `CXXFLAGS` | The same without `-std=gnu11`, with `-D_GLIBCXX_ASSERTIONS` |
| `FFLAGS`, `FCFLAGS` | The same without the C-only options |
| `LDFLAGS` | `-Wl,-O1,--sort-common,--as-needed,-z,now,-z,pack-relative-relocs -Wl,--build-id=sha1` |
| `CMAKE_BUILD_TYPE` | `Release` |
| `CARGO_PROFILE_RELEASE_DEBUG` | `0` |
| `GOFLAGS` | `-trimpath -buildvcs=false -buildmode=pie` |
| `CGO_CFLAGS`, `CGO_CXXFLAGS`, `CGO_LDFLAGS` | Copies of the C, C++ and linker flags |

GCC adds PIE and the stack protector by default.

Extend these flags, never replace them: `export CFLAGS="$CFLAGS -Wno-error"`. A bare assignment
drops the hardening and the reproducibility flags, and the package still builds. A change to the
flags themselves rebuilds nothing until each port is rebuilt.

Some flags break some sources. Each of these has an entry in Build troubleshooting:

- `-std=gnu11` breaks [C23 code](build-troubleshooting.md#a-source-written-for-c23) and builds that
  hand [`CFLAGS` to the C++ compiler](build-troubleshooting.md#c-flags-handed-to-the-c-compiler).
- `--as-needed` can [drop a library](build-troubleshooting.md#a-library-dropped-by---as-needed).
- `-z,now` breaks [plugins that need lazy binding](build-troubleshooting.md#a-plugin-that-needs-lazy-binding).

**Fortification.** The `fortify-headers` port wraps `memcpy`, `snprintf` and the rest, and a call
that would overflow an object of known size stops the program with `SIGILL`. Its headers cannot be
included inside a function body, so a configure test that does so fails and turns its feature off
without an error. Code that takes the address of a wrapped function links, and that one call is
unchecked. The headers also drop a macro that a source defines under a wrapped name, such as
`#define sprintf sprintf`.

**What the hardening does not reach.** Go and Rust code has no stack protector. GHC's programs are
not PIE unless linked `-dynamic`. yices2, wine, valgrind, LuaJIT and mednafen add
`-fno-stack-protector` themselves, and mednafen is not PIE. `00_cross` and `10_bootstrap` build
before the fortify headers exist. There is no `-fcf-protection`, because musl enables no user shadow
stack.

### What the package lint refuses

The lint reads `$PKG` before it is packed and refuses the package on any of these. Fix the recipe;
the allowlists, for a file that is right as it is, are in
[Packaging](../03-architecture/packaging.md#the-package-lint).

Files go under `usr`, `etc`, `var` or `boot`. These places are refused:

| Refused | Fix |
|---|---|
| `usr/etc`, `usr/var`, `usr/com` | `--sysconfdir=/etc`, `--localstatedir=/var`, `--sharedstatedir=/var/lib` |
| `usr/doc` | `--docdir=/usr/share/doc/$name` |
| `usr/lib64`, `lib64` | `-DCMAKE_INSTALL_LIBDIR=lib`, `--libdir=/usr/lib` |
| `usr/lib/systemd`, `lib/systemd` | The switch that skips units, or `rm -rf` after the install |
| `etc/X11`, `etc/grub.d` | The same two ways |
| `etc/bash_completion.d` | Move each file to `usr/share/bash-completion/completions`, named after its command, or to `usr/share/bash-completion/startup/<name>.bash` if it must load with the shell |
| `run`, `var/run` | `rm -rf`: both are empty at boot |
| `usr/local` | `--prefix=/usr`; only a `kdos-*` program may use it |

It also refuses:

- **A program or library that names `/usr/etc` or `/usr/var`.** It was configured without
  `--sysconfdir=/etc`. Where the path means something else, as the `/usr/etc` inside a Flatpak's
  sandbox does, the file is named in `ALLOW_USR_ETC` in `src/system/kdos-kpkg/lint.c`.
- **A wrong mode:** a file users cannot read, a program in `usr/bin` or `usr/sbin` with no `x` bit,
  or a world-writable path without the sticky bit.
- **A `.orig` file** left by `patch`. Use `patch -p1 --no-backup-if-mismatch`, or refresh the patch.
- **A bad `.pc` file:** one with no `Version`, one that names `/usr/local` or a work directory, one
  that carries the tree's `LDFLAGS`, or one whose `Requires` do not resolve. Each module it requires
  is a port in `depends`.
- **An executable stack.** For an assembly file, add `-Wl,-z,noexecstack` to `LDFLAGS`. For a nested
  function in C or Fortran, add `-ftrampoline-impl=heap` to the compile flags instead: the linker
  flag alone would leave a program that crashes.
- **A text relocation.** Build the object with `-fPIC`.
- **A build directory or a relative entry in `RPATH`.** Use `CMAKE_INSTALL_RPATH`,
  `-DCMAKE_SKIP_INSTALL_RPATH=ON` or `-DCMAKE_SKIP_BUILD_RPATH=ON`, and for libtool run
  `make install` and do not copy the program out of the build tree. `$ORIGIN` entries pass.

It warns about a group-writable path, an `RPATH` of `/usr/lib` or with an empty part, and an object
linked without `-z now`, which means the build ignored `$LDFLAGS`. Hand the flags to the variable
its link line reads.

### Every port

Check each of these, whatever the build system. It helps to compare with how Alpine
(`https://gitlab.alpinelinux.org/alpine/aports/-/raw/master/<repo>/<pkg>/APKBUILD`) and T2 SDE
(`https://svn.exactcode.de/t2/trunk/package/<category>/<pkg>/`) build the same project.

**No debug build.** No `-O0`, no added `-g`, no `--enable-debug`, no CMake `Debug`,
`RelWithDebInfo` or empty build type, no meson `debug`, `debugoptimized` or `plain`, no
`cargo build` without `--release`.

**Every compile and link line has the exported flags.** Read them in the build log, not in the
recipe. Hand them over through the build system's own variable where it reads none from the
environment. Upstream's own level or maths options after them may stand, even `-Ofast`.

**No code for the build machine.** Never `-march=`, `-mtune=`, `-mcpu=native`, `-Dcpu=native`,
`target-cpu`, `GOAMD64` above v1, or a project's "optimise for this machine" switch. The baseline is
x86-64 v1, and [`kdos march`](../04-programs/kdos-command.md#kdos-march) raises it per machine.
Instead:

- Turn on upstream's run-time selection, such as gmp's `--enable-fat`.
- Watch for a default above v1: numpy needs `-Dcpu-baseline=none`, duckdb
  `DUCKDB_OPTIMIZATION_PROFILE=NONE`, and OpenBLAS a `TARGET`.
- Keep a floor upstream cannot go below, and name it in
  [Known gaps](../06-reference/known-gaps.md#blender-needs-a-processor-with-sse42).

**A large thread stack where the program needs one.** musl gives a thread 128 KiB. If a program crashes
in deep recursion on a thread, add `-Wl,-z,stack-size=8388608` to the link of the program itself, as
`hotspot` and `gmic` do.

**SIMD and assembly on,** with the assembler (usually `nasm`) in `depends`, and options above SSE2
off unless they are chosen at run time.

**`-O3` only for a hot port** whose own default it is, as for zstd, lz4, openssl and sqlite:

```bash
export CFLAGS="${CFLAGS/-O2/-O3}" CXXFLAGS="${CXXFLAGS/-O2/-O3}"
```

**LTO only for these:** python3, Pillow's imaging modules, cmake, ffmpeg, x264, x265, dav1d, libvpx,
zstd, lz4, flac, opus, pipewire, pixman, cairo and harfbuzz. Use the project's own switch, or
`-flto=auto` in both `CFLAGS` and `LDFLAGS`. Then:

- Add `-frandom-seed=<port>`, or two builds differ, and check that they do not.
- Add `-ffat-lto-objects` when the port ships a `.a`.
- Export `AR=gcc-ar NM=gcc-nm RANLIB=gcc-ranlib` when programs link internal archives. Without them
  a program fails to link, and a Python extension fails only at import, with `symbol not found`.

### autotools

```bash
./configure --prefix=/usr --sysconfdir=/etc --libdir=/usr/lib --disable-static
make
make DESTDIR=$PKG install
```

Name the directories even though `script/env/config.site` sets `/etc`, `/var` and `/var/lib`: a
recipe built outside the chroot phases does not read that file. Read `./configure --help` for
`--disable-debug`, `--disable-assert` and the `--enable-asm` family.

A configure that uses `AM_GLIB_GNU_GETTEXT` installs its catalogs under `/usr/lib/locale` on musl.
Pass `DATADIRNAME=share` on both `make` lines.

### meson

```bash
meson setup build --prefix=/usr --sysconfdir=/etc --libdir=lib \
      --buildtype=release -Dtests=disabled -Ddocs=disabled
meson compile -C build
DESTDIR=$PKG meson install --no-rebuild -C build
```

- **`--libdir=lib`** keeps the package out of `lib64` wherever it is built.
- **`--buildtype=release`** is required: meson's default is `debug`, and preflight fails a setup that
  names no buildtype.
- **The level is `-O2`**, because the exported `CFLAGS` come after meson's `-O3`. Raise it as in
  [Every port](#every-port).
- **Option names** come from the tarball's `meson_options.txt` or `meson.options`. meson stops on an
  unknown one. Preflight checks every `-D`, once the source is fetched.
- **Keep the manual pages.** `-Ddocs=disabled` is for the HTML; leave an option such as `-Dman=true`
  on.
- **Keep the assertions.** Only gtk4, openh264 and mesa pass `b_ndebug`, because their checks sit in
  a hot path.

`script/bin/meson` adds `--wrap-mode=nodownload`, so a missing subproject fails by name. Pass
`--wrap-mode=nofallback` to insist on the system library.

### cmake

```bash
mkdir build && cd build
cmake .. -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_INSTALL_LIBDIR=lib \
      -DBUILD_SHARED_LIBS=ON -DBUILD_TESTING=OFF
make
make DESTDIR=$PKG install
```

`-G Ninja` works as well. `CMAKE_POLICY_VERSION_MINIMUM=3.5` lets the tree's CMake 4 configure a
project that declares an older minimum.

Release adds `-O3 -DNDEBUG` after the exported flags, so assertions are off. Keep `-DNDEBUG` if you
set `CMAKE_C_FLAGS_RELEASE` yourself, and look for an `*_ENABLE_ASSERTIONS` option that turns them
back on. Turn on the project's SIMD options, and leave `CMAKE_INTERPROCEDURAL_OPTIMIZATION` off
outside the LTO list.

A misspelt option is only a warning. Read the log for unused variables.

### rust

```bash
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export CARGO_HOME="$SRC_ROOT/.cargo"
export RUSTFLAGS="-C target-feature=-crt-static"
export LIBCLANG_PATH=/usr/lib
export CARGO_NET_OFFLINE=true
cargo build --release --frozen --offline
install -Dm755 target/release/<program> $PKG/usr/bin/<program>
```

The crates come from a [vendor bundle](#vendoring).

**`-crt-static` is required**, and preflight fails a recipe without it. The musl target otherwise
links statically, and a crate that binds a system library fails to link or carries a private copy. A
meson project with Rust code takes it as `RUSTC="rustc -C target-feature=-crt-static"`; see
[Rust with a binding generator](build-troubleshooting.md#rust-with-a-binding-generator).

**Link the system library, not a crate's copy.** From `40_lang` on the environment exports
`LIBGIT2_NO_VENDOR=1`, `RUSTONIG_SYSTEM_LIBONIG=1`, `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` and
`ZSTD_SYS_USE_PKG_CONFIG=1`. `LIBSSH2_SYS_USE_PKG_CONFIG=1` you set yourself. Put the library's port
in `depends`, and let `build.sh` check the result, since a crate can fall back to its own copy
without a message:

```bash
readelf -d target/release/<program> | grep -q 'NEEDED.*\[<library>\]'
```

Where a crate keeps its copy through a cargo feature, drop the feature with a patch, as `caligula`
does.

**TLS.** Build with the crate's `native-tls` feature, with `openssl` and `pkgconf` in `depends`. A
program that has only rustls carries AWS-LC and gets a row in
`src/system/kdos-tools/secdb/bundled.txt`; see
[Bundled copies](../03-architecture/packaging.md#bundled-copies).

Leave the release profile at cargo's defaults. For a hot program only, set
`CARGO_PROFILE_RELEASE_LTO=true` and `CARGO_PROFILE_RELEASE_CODEGEN_UNITS=1`.

### go

```bash
tar xf $PORT_SRC/${name}-vendor-${version}.tar.xz
export CGO_ENABLED=0
go build -mod=vendor -ldflags "-s -w" -o <program> ./cmd/<program>
install -Dm755 <program> $PKG/usr/bin/<program>
```

- **`-s -w` on every link**, or the binary carries debug information. Preflight checks it. Put a
  version stamp in the same string, `-ldflags "-s -w -X main.version=$version"`: a second
  `-ldflags` replaces the first.
- **Extend `GOFLAGS`**, as in `GOFLAGS="$GOFLAGS -mod=vendor"`, or you lose the exported ones.
- **Set `CGO_ENABLED=1`** only for a program that binds a C library.
- **A makefile's `go build` lines** are yours to read: preflight does not see them. podman's takes
  `EXTRA_LDFLAGS="-s -w"`, and aerc's `GO_EXTRA_LDFLAGS="-s -w"`.
- **The output name** must not be a directory in the source, or the binary lands inside it.

### zig

```bash
zig build -Doptimize=ReleaseSafe -Dcpu=baseline --prefix "$PKG/usr"
```

Always pass `-Dcpu=baseline`: zig compiles for the build machine's CPU otherwise, and the package
crashes on an older one. Run `unset PKG_CONFIG_PATH` first when the project uses pkg-config, or zig
can stop with `error: ReadFailure`.

### qmake

```bash
qmake6 CONFIG+=release QMAKE_CFLAGS_RELEASE="$CFLAGS" QMAKE_CXXFLAGS_RELEASE="$CXXFLAGS" \
       QMAKE_LFLAGS_RELEASE="$LDFLAGS" PREFIX=/usr
make
make INSTALL_ROOT=$PKG install
```

qmake reads no flags from the environment, so these variables carry them. A PyQt binding takes the
same three as `--qmake-setting "QMAKE_CXXFLAGS_RELEASE = $CXXFLAGS"`.

### SCons, waf and other build tools

SCons ignores the environment unless the project's `SConstruct` imports it. Pass its release switch
(`mode=release`, `debug=no`), its flag variables and `-j"$KDOS_JOBS"`. waf reads `CFLAGS` from the
environment; check that nothing passes `--debug`.

### Python, Perl, Haskell, Node and OCaml modules

- **Python.** Install with `pip install` as shown under
  [Installing from a Python bundle](#installing-from-a-python-bundle). Check that the compiled
  extension is built, and make it required where a failed compile falls back to pure Python
  (`CIBUILDWHEEL=1` for MarkupSafe, `PYYAML_FORCE_LIBYAML=1` for PyYAML). Delete an installed
  `tests` directory unless other modules import it.
- **Perl.** A `perl-*` recipe adds no flags: modules take the settings the `perl` port recorded.
  perl is threaded, and a change to that rebuilds every `perl-*` port with C in it.
- **Haskell.** Keep the default `-O1`.
- **Node.** node-gyp builds a release by default; pass no `--debug`.
- **OCaml.** Build the native `ocamlopt` targets where upstream has them.

### java

No Ant, Maven or Gradle is a port. Compile with `javac` and pack with `jar`, with each dependency's
sources (its `-sources.jar` from Maven Central, or its repository's tarball) as a `source`:

```bash
mkdir -p build/depsrc build/classes
for j in <dep>-<ver>; do
	unzip -q -o "$j-sources.jar" -d build/depsrc
done
rm -rf build/depsrc/META-INF
find src/main/java -name '*.java' | LC_ALL=C sort > build/sources.list
javac -encoding UTF-8 -nowarn -proc:none -implicit:class -d build/classes \
	-sourcepath "build/depsrc:src/main/java" @build/sources.list
cp -r src/main/resources/. build/classes/
( cd build/classes && find . -type f | LC_ALL=C sort | sed 's/.*/"&"/' > ../classes.list )
( cd build/classes && jar --create --file ../<program>.jar --manifest ../manifest.txt \
	--date="$(date -u -d "@$SOURCE_DATE_EPOCH" '+%Y-%m-%dT%H:%M:%SZ')" @../classes.list )
install -Dm644 build/<program>.jar $PKG/usr/share/<program>/<program>.jar
```

`-sourcepath` compiles only the dependency classes the program reaches. `--date` and the sorted list
make two builds equal. Add a launcher in `/usr/bin` that runs `java -jar`, and name `openjdk` in
`depends`. `digital`, `josm` and `logisim-evolution` are the examples.

### make-only

```bash
export CFLAGS="$CFLAGS -Wno-error"
make PREFIX=/usr
make DESTDIR=$PKG PREFIX=/usr install
```

Export the flags; do not pass them as arguments. A variable on the make command line beats the
makefile's own assignment, so `-fPIC` and the feature defines it appends would be lost.

The exception is a makefile that assigns `CFLAGS` outright, such as `CFLAGS = -g -O0`, and so ignores
the environment. Once you have read that the line holds nothing but flags, pass
`make CFLAGS="$CFLAGS"`.

### A graphical application

Use the shape of its build system. The toolkits are ports: `gtk3`, `gtk4`, `libadwaita`,
`webkitgtk`, `webkitgtk6`, `qt5-qtbase`, `qt6-qtbase` and their modules, the KDE Frameworks,
`wxwidgets`, `fltk` and `tk`. Of KDOS's own code, only `src/desktop` may link one; see
[the toolkit rule](writing-desktop-software.md#the-toolkit-rule).

The desktop runs on Wayland. A program with only an X11 path runs under
[Xwayland](../06-reference/glossary.md#xwayland) with no change to its recipe, and every Tk program
does. The session chooses the backend in `fs/etc/profile.d/10-wayland.sh`:

| Variable | Value |
|---|---|
| `QT_QPA_PLATFORM` | `wayland;xcb` |
| `SDL_VIDEODRIVER`, `CLUTTER_BACKEND` | `wayland` |
| `GDK_BACKEND` | Unset: GDK tries Wayland first by itself |
| `GTK_USE_PORTAL` | `1`: GTK 3 opens the desktop's file chooser |
| `QT_QPA_PLATFORMTHEME` | `kde` |

Where a program's Wayland path is broken, start it on X11 from its own desktop entry
(`Exec=env QT_QPA_PLATFORM=xcb …` or `env GDK_BACKEND=x11`) and say why in `kfs.md`.

**Name every optional dependency.** An option left on auto depends on what else is installed. Set
each meson feature explicitly. In CMake, pass `CMAKE_REQUIRE_FIND_PACKAGE_<Name>=ON` for what you
want and `CMAKE_DISABLE_FIND_PACKAGE_<Name>=ON` for what you do not. Three traps:

- Requiring curl also needs `-DCURL_NO_CURL_CMAKE=ON`.
- Some find modules [misread the requirement](build-troubleshooting.md#a-requirement-a-find-module-misreads).
  Leave that package unrequired and check the generated build for it.
- A project that finds GLEW needs
  `-DCMAKE_IGNORE_PATH='/usr/lib/cmake/glew;/usr/lib64/cmake/glew;/lib/cmake/glew;/lib64/cmake/glew'`,
  because CMake reads the path of a shared GLEW wrongly from GLEW's own package.

**Ship a desktop entry and an icon.** Without [an entry](#desktop-entries-belong-to-the-port) the
application launcher cannot start the program. Install an SVG icon as SVG.

#### How Qt 6 is built

Every `qt6-*` module but `qt6-qtwebengine` is at one release, and the set is bumped and rebuilt
together, because the modules use `qt6-qtbase`'s private headers. The modules also take their
install paths from `qt6-qtbase`, so none passes an `INSTALL_*` path.

What `qt6-qtbase` decides for every Qt program:

- The tools are in `/usr/lib/qt6/bin`, with the user-facing ones linked as `/usr/bin/qmake6` and so
  on.
- Wayland is the default platform and `xcb` the other. There is no EGLFS, LinuxFB or VNC backend, so
  a Qt program outside the session says it found no platform.
- No `RPATH` is written, by Qt or by `qmake6`.
- The database drivers are SQLite and PostgreSQL.

Two ports have versions of their own. **`qt6-qtwebengine`** is numbered by its Chromium: the 6.140
line is the one made for Qt 6.12. Its `series` key holds it to that line, and `_chromium` names the
commit of Qt's Chromium branch it builds, which carries security fixes newer than the release tag.
**`python3-pyside6`** stays at the set's minor version and may lag its patch release.

Preflight refuses a tree that breaks these rules. A new Qt WebEngine line also needs a row in the
`webline` table of `qt_set()` in `testing/preflight.sh`.

### KDE Frameworks, Plasma and Gear

KDE releases its software as three sets: the Frameworks (libraries), Plasma (the session) and Gear
(applications). The tree keeps each set at one version. Sources come from
`download.kde.org/stable/`, under `frameworks/<major.minor>/`, `plasma/<version>/` or
`release-service/<version>/src/`. This is `kcoreaddons`:

```bash
cmake -S . -B build -G Ninja \
	-D CMAKE_INSTALL_PREFIX=/usr \
	-D KDE_INSTALL_LIBDIR=lib \
	-D CMAKE_BUILD_TYPE=Release \
	-D BUILD_TESTING=OFF \
	-D KDE_INSTALL_USE_QT_SYS_PATHS=ON \
	-D KF_SKIP_PO_PROCESSING=ON \
	-D BUILD_PYTHON_BINDINGS=OFF \
	-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON \
	-Wno-dev
cmake --build build
DESTDIR=$PKG cmake --install build
```

- **`KDE_INSTALL_LIBDIR=lib`**: KDE's shared CMake code (ECM) picks `lib64` by itself.
- **`KDE_INSTALL_USE_QT_SYS_PATHS=ON`** puts plugins and QML modules where Qt looks for them.
- **`KF_SKIP_PO_PROCESSING=ON`** skips the translations, which the
  [language policy](#size-and-language-policy) removes anyway. If a module then stops the configure
  because it depends on the translations target, patch it to check that the target exists.
- **`CMAKE_REQUIRE_FIND_PACKAGE_<Name>=ON`** for every optional dependency: ECM otherwise drops a
  missing one and carries on.

Delete the systemd user units a module installs, with `rm -rf "$PKG/usr/lib/systemd"`. The session
starts those services through autostart and D-Bus.

**Bump a set whole.** Preflight refuses two releases of one set. A port belongs to a set by its
download directory, by the `kf6` shelf, or by `group = plasma` or `group = gear`. A respin such as
`6.8.2.1` counts as the release it fixes. After a Plasma bump, also test the
[KDOS pieces tied to a Plasma release](writing-desktop-software.md#pieces-tied-to-a-plasma-release)
and rebase the patches on Plasma modules.

**Where a KDE port goes.** A Framework goes on the `kf6` shelf. Platform parts (KWin, the shell, KIO
workers) go on `kde`. An application goes on the shelf of what it does.
[Which phase lists a port](#which-phase-lists-a-port) says the rest.

**A patch to a KDE module** is offered upstream as well. One line of its description, after the
`Subject:`, says where it stands, and `kfscheck` refuses a patch with none of these or more than one:

```text
Offered upstream: https://invent.kde.org/plasma/kwin/-/merge_requests/1234
To offer upstream: plasma/kwin
KDOS-only: it lists boot entries through kdos-bootctl, KDOS's boot-entry tool
```

The first form also takes the upstream commit a patch came from (`/-/commit/<sha>`).

## Worked example: frotz

frotz plays interactive fiction in a terminal. Its `kpkgbuild` is the one under
[kpkgbuild](#kpkgbuild). Its `build.sh` begins with the make-only shape:

```bash
export CFLAGS="$CFLAGS -Wno-error"
export LDFLAGS="$LDFLAGS -Wl,--strip-debug"
make curses PREFIX=/usr SOUND_TYPE=none
make install PREFIX=/usr SOUND_TYPE=none DESTDIR=$PKG
```

`make curses` builds the terminal interface and not the SDL one. `SOUND_TYPE=none` keeps an audio
stack out. `-Wl,--strip-debug` is there because the makefile adds `-O3 -g` after `CFLAGS`.

The script then writes two files. One is a desktop entry with `Exec=frotz %f`, `Terminal=true` and
`NoDisplay=true`: you open a story from the file manager, and a launcher row with no story would only
print a usage line. The other defines the two file types the entry claims, which
`shared-mime-info` does not have:

```bash
install -Dm644 /dev/stdin \
	"$PKG/usr/share/mime/packages/kdos-zmachine.xml" <<'MIMEXML'
…
MIMEXML
```

Installing the package rebuilds the MIME database; see [Shared indexes](#shared-indexes).

## Adding a port, end to end

1. **Find upstream's own URL and the latest stable version**, and list the archive's contents.
2. **Choose the [shelf](#choosing-a-shelf)**, and check that no other port has the name.
3. **Write `kpkgbuild`** in `ports/core/<shelf>/<port>/`, without `sha256 =` lines for now.
4. **Fetch the source and record its hash.**

   ```sh
   ports/fetch <port>
   sha256sum ports/core/<shelf>/<port>/<name>-<version>.tar.*
   ```

   Check the hash against upstream's own where it publishes one, and add the line
   `sha256 = <hash>  <file>`. With `vendoring =` set, the same run makes the vendor bundle: record
   its hash too.
5. **Write `build.sh`** from the [shape](#canonical-build-shapes) of its build system, and the reasons
   for its flags and patches in [`kfs.md`](#the-ports-note-kfsmd).
6. **Wire it in.** Name the port in the list of
   [the phase that installs it](#which-phase-lists-a-port), and in the `depends` of any port that needs
   it. Give it a row in [the ports catalogue](../06-reference/ports-catalogue.md), then run
   `python3 testing/bookcounts.py` and correct each count it reports.
7. **Check the wiring.** This takes two to three minutes:

   ```sh
   testing/preflight.sh
   ```
8. **Build it**, with the port's own phase in place of `41_system`. Leave out `70_image` if you do
   not need an ISO:

   ```sh
   make build BUILD_ARGS="--phases 41_system,70_image --rebuild <port>"
   ```

   On a `release/*` branch, add `KDOS_MAKE_BINHOST=1` after `make build`, or the build
   [does not start](build-troubleshooting.md#a-release-build-without-its-binhost).
9. **Read the log** under `build/logs/<phase>/`. If the build failed, look the message up in
   [Build troubleshooting](build-troubleshooting.md).
10. **Publish the source**, refresh the book's data and commit:

    ```sh
    ports/publish <port>
    make book-data
    git commit ports/core/<shelf>/<port> ports/sources.idx script/phases/41_system/packages.d/<shelf>.txt docs/kdos docs/kfs/data
    ```

    Name the list file you edited, and any recipe whose `depends` changed. Without a built tree, run
    `make book-stamp` in place of `make book-data`.

    Publishing needs a maintainer's token. Without one, run `ports/publish --check <port>` and name
    the ports it lists in your pull request.

### Choosing a shelf

`ports/shelves` lists every shelf with a line on what belongs there. The first rule that matches
decides:

1. **A `group =` family stays on one shelf**, that of its lead port. The KDE release sets are the
   exception.
2. **A name prefix decides.**

   | Prefix | Shelf |
   |---|---|
   | `python3-*` | A `python*` shelf, rule 7 |
   | `perl`, `perl-*` | `perl-cpan` |
   | `qt6-*`, `qt5-*` | `qt6`, `qt5` |
   | `libretro-*`, `retroarch*` | `libretro` |
   | `sdl*-*` | `game-libs` |
   | `font-*`, `noto-*`, `ttf-*`, `terminus-*` | `fonts` |
   | `libX*`, `xcb-*`, `xorgproto` | `x11` |
   | `gst-*`, `gstreamer` | `media-frameworks` |
   | `soapy*`, `gr-*` | `sdr-hw`, `sdr` |
   | `kicad*`, `fcitx5*`, `lua54-*`, `texlive*` | `eda`, `input`, `lang`, `doctools` |
3. **A KDE Framework goes to `kf6`.** Another KDE-hosted library goes to `qt-extra`.
4. **Data goes by its kind:** fonts to `fonts`, themes to `themes`, firmware for the host to `boot`.
   Firmware for a device goes to the device's shelf, and data or a plug-in for one program goes to
   that program's.
5. **An application goes by what it does**, never by its toolkit or desktop.
6. **A library goes to its domain's shelf.** One that is part of a toolkit goes to `gtk`,
   `qt-extra`, `kde`, `wl` or `x11`, one with no domain to `devlibs`, and a low-level one the base
   links to `base-libs`.
7. **Python:** `python` (interpreter, build, packaging), `python-libs`, `python-net`, `python-sci`,
   `python-gui`, `python-dev` or `python-hw`. A module without the prefix, and a Python application,
   go by what they do.
8. **Another language** goes to `lang` with its modules. One that reaches about ten module ports gets
   a shelf of its own.
9. **Tie-breakers:** a program that ships a daemon for other machines to `servers`, a terminal
   emulator to `shells`, a file manager to `files`, partitioning and encryption to `disk`, FUSE and
   filesystem tools to `filesystem`, sandboxes to `containers`, remote desktops to `virt`, code
   generators to `toolchain`.
10. **Still unsure:** the shelf of its only main consumer, or the one a reader would open first.

To add a shelf, add a line `<id> - <description>` to `ports/shelves` and make the directory with at
least one port in it. Then run `make publish-plan`, which replaces the `-` with a source-archive
volume. An id is lowercase letters, digits and `-`, and never `libs`, `core` or a port's name.

### Which phase lists a port

Each [phase](../06-reference/glossary.md#phase) has a list of the ports it installs. A port goes in
the earliest phase that its dependencies and its kind allow:

| Phase | A port belongs here when |
|---|---|
| `30_foundation` | Later phases build with it: a build system, an interpreter, a base library |
| `31_compilers` | Its dependencies reach LLVM, Rust, Go, GHC, Zig, Node or Ruby |
| `40_lang` | It is a language, a language module or a build, documentation, debugging or version-control tool, and needs nothing past `31_compilers` |
| `41_system` | Neither the graphics stack nor a toolkit is among its dependencies |
| `42_graphics` | They reach the graphics stack (Wayland, libX11, Mesa, libdrm, cairo, pango, GStreamer, FFmpeg, PipeWire) but no toolkit |
| `43_toolkits` | They reach a toolkit (GTK, Qt, wxWidgets, FLTK, Motif), and it is a library or an application another port depends on |
| `44_apps` | Nothing depends on it, and its dependencies reach a toolkit, or reach the graphics stack and it is on an application shelf |
| `50_desktop` | It is part of the Plasma session, KDOS's Plasma code or root daemons, or a meta port |
| `60_kernel` | It is the kernel, or the kernel build needs it |

`20_selfhost` rebuilds the toolchain and takes no other port.

The application shelves are `3d`, `browsers`, `cad`, `chat`, `editors`, `emulators`, `files`,
`games-action`, `games-board`, `games-rpg`, `games-shooter`, `games-strategy`, `graphics`,
`libretro`, `mail`, `mobile`, `music-players`, `pim`, `studio`, `video-players` and `video-tools`.

"Nothing depends on it" counts ports installed up to `44_apps`, so a meta port in `50_desktop` does
not count. No port from `41_system` to `44_apps` may depend on a `50_desktop` port.

From `30_foundation` on, a list names every port its phase installs, dependencies included, and
nothing else. `python3 testing/phaseclosure.py` checks this in under a second and says which phase a
misplaced port belongs to.

**The file.** `40_lang` to `44_apps` keep one file per shelf,
`script/phases/<phase>/packages.d/<shelf>.txt`, and `src-<area>.txt` for KDOS's own ports. Create the
file with the same header as its siblings when the phase has none for the shelf. The other phases keep
one `packages.txt`, where a port goes under its shelf's `# <shelf> — <description>` banner.

**The order run.** `41_system/packages.d/00-order.txt`, and the names before the first banner of a
`packages.txt`, are built one at a time and first. Pin two ports there only when their order matters
for a reason `depends` cannot say, such as a port that takes paths from another with `replaces`. Only
there may a list name a port an earlier phase installs.

A recipe no phase builds is named in `ports/unbuilt`; any other recipe missing from the lists fails
`testing/bookcounts.py`.

## Rules a recipe must keep

| Rule | Why |
|---|---|
| No comments in `kpkgbuild` or `build.sh` beyond the banner | Reasons go in [`kfs.md`](#the-ports-note-kfsmd), which *KDOS from Scratch* prints beside the commands |
| No source edits with `sed -i`, `perl -i` and the like | Use a flag, or a [patch](#patches) where there is none. Preflight refuses them in every `build.sh` but `gnutls`'s |
| Every optional feature set explicitly | A build system that misses a library drops the feature without an error. `python3 testing/optdeps.py` lists features switched off although a port provides them |
| Every library the port links, and every tool and header it uses from its own phase, in `depends` | The build order comes from `depends` alone. `kpkg` prints `<port> links <owner> without declaring it` after an install, and [`testing/depdrift.py`](testing.md#undeclared-link-dependencies) checks a built tree |
| The first `source` spells the version as `$version` | A literal version fetches the old file after a bump |
| The recipe named in one phase list and given one row in [the ports catalogue](../06-reference/ports-catalogue.md), with the same `description` | `testing/bookcounts.py` and preflight compare them |
| The exported flags extended, never replaced | See [The release flags](#the-release-flags) |
| No instruction set above x86-64 v1 | See [Every port](#every-port) |
| Nothing reaches the network | The build has none; see [A build that reaches the network](build-troubleshooting.md#a-build-that-reaches-the-network) |
| No port ships `xrdb` | Plasma would use it to set the X server's resources, and Tk and FLTK programs would stop reading the accent from `~/.Xdefaults` |
| A command named in a message is in single quotes | Backticks inside double quotes run it |
| Shipped configuration uses only glyphs the console font has | A Nerd Font icon is a blank cell on the Linux console. Turn icons off (`eza --icons=never`), or list the program in [Known gaps](../06-reference/known-gaps.md) |

## Patches

Use a patch only when no flag does the job. Keep it beside the recipe as `<topic>.patch`, with paths
one directory deep, as `git diff` writes them. `kpkg` does not apply patches; `build.sh` does, before
it configures:

```bash
patch -p1 -i "$PORT_SRC/lua-root-usr.patch"
```

Every new or changed patch opens with a mail header whose `Subject:` line says what it changes. What
follows, up to the diff, may say why:

```text
Subject: look for plugins under /usr/lib, not /usr/local/lib

The search path is compiled in, and nothing on KDOS installs under /usr/local.

--- a/src/config.h
+++ b/src/config.h
```

Preflight and the [pre-push hook](#the-pre-push-hook) refuse a new or changed patch without it, and a
bare `[PATCH]` tag does not count. Moving a patch unchanged is not a change. A patch on a KDE module
needs [one line more](#kde-frameworks-plasma-and-gear).

A numbered series that upstream publishes, as for `bash` and `readline`, is a source: one
`source =` and `sha256 =` per patch, applied in a loop with `patch -p0`.

## The port's note: kfs.md

`kfs.md`, beside the recipe, says why the port is built the way it is. *KDOS from Scratch* prints it
on the port's page. It has at most these four sections:

```markdown
## About
What this port is, and what in KDOS needs it.

## Flags
- `--without-udev` — eudev depends on this port, so udev is not there yet.

## Patches
- `0001-foo.patch` — what it changes, for a patch with no Subject: header

## Notes
Traps, ordering constraints, and what breaks if the build changes.
```

The [voice rules](developing.md#writing-for-the-books) of the books hold here too.

| Section | Write | At most |
|---|---|---|
| About | What the port is, and what in KDOS needs it. Define no common word | 60 words |
| Flags | Only a switch that is not upstream's default and is not in the [flag glossary](../../kfs/17-appendices/flag-glossary.md) | One sentence, 30 words |
| Patches | What the patch changes | One line, 40 words |
| Notes | Only traps: what breaks, and when | 150 words |

**Which ports need one.** A port that carries a patch, vendors its dependencies, has a `build.sh` of
more than 30 lines, or is a dependency of 20 or more ports. Once such a port is new or changed, it
must have a `kfs.md` with an About or a Notes section, and the pre-push hook refuses it otherwise.

**How long it may be.** `testing/kfscheck.py` counts the whole file: 250 words for a port that needs
one, 100 for any other, 600 under `src/`. A longer note has a line in `testing/bookbudget.tsv` that
holds it to its present size; see [bookbudget.py](testing.md#bookbudgetpy).

**What else is checked.**

- A heading other than these four, a section written twice, or a bullet of Flags or Patches that does
  not open with backquotes is refused.
- `build.sh` must still pass each flag the note names. `--with-foo` matches the flag with any value;
  `--with-foo=1` only that one.
- A Patches bullet is for a patch with no `Subject:` of its own. Any other is refused.

Write links relative to `kfs.md`, so they work on GitHub, or as `#port-<name>` for another port's
page.

Editing a note rebuilds no port but `kdos-kfs`, the book itself. It makes the book's stamp stale: run
`make book-stamp`.

## What is built from source

Everything the host runs on its own processor is compiled here. Do not install a program, library or
module the recipe did not compile. When a source archive carries one, use the flag that rebuilds it,
or delete it from `$PKG`, as `go` does with its race detector's runtime.

Five kinds of file are exempt. Each is still a `source =` with a `sha256`.

| Class | May be taken prebuilt |
|---|---|
| Code for another processor | Firmware for a device, GPU kernels, flasher stubs, code an emulated or guest machine runs |
| Compiled font data | A face whose upstream build needs tools that are not ports. One whose build runs on ports is compiled |
| Bootstrap seeds | The earlier copy a compiler needs to build itself. A seed never reaches `$PKG` |
| Data with no other source form | Trained weights, tables, maps, recorded sound, game content |
| Built JavaScript | A web client or bundle whose rebuild needs its whole npm tree |

`wl`, Broadcom's Wi-Fi driver in the `linux` package, is the one exception that runs on the host: it is
compiled around a binary object whose source Broadcom does not publish.

[What is not built from source](../01-philosophy/why-kdos.md#what-is-not-built-from-source) lists every
port in each class. A new exemption names its class and gets its row there in the same change. A Java
library is not exempt: compile it from its `-sources.jar` (see [java](#java)).

## Desktop entries belong to the port

Write the `.desktop` file of a program that ships none in `build.sh`, into
`$PKG/usr/share/applications/`. The package then owns it, and removing the port removes the launcher
row. This is `calcurse`'s:

```bash
install -d "$PKG/usr/share/applications"
cat > "$PKG/usr/share/applications/calcurse.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Calendar (calcurse)
GenericName=Calendar and Todo
Comment=Appointments, todos and reminders
Exec=calcurse
Icon=x-office-calendar
Terminal=true
Categories=Office;Calendar;
Keywords=calendar;appointment;todo;reminder;calcurse;
EOF
chmod 644 "$PKG/usr/share/applications/calcurse.desktop"
```

- **`Terminal=true` and a bare `Exec`** for a terminal program. The desktop wraps it in Konsole. An
  emulator named in `Exec` breaks the entry on a bare console.
- **The file name is the window's Wayland app id.** KWin and the task manager match a window to its
  entry by that name; otherwise the window has a generic icon and a second task button. Measure it
  with `kdos appid`. Set `StartupWMClass=` to the instance name of an X11 window. If a program sets
  another name than upstream's entry has, or none, patch the program.
- **An `Icon=` the image has:** a name that a theme or `/usr/share/pixmaps` carries as SVG or PNG, or
  a path that exists. Do not render an SVG to PNG: preflight refuses `rsvg-convert` outside its
  `RSVG_OK` list.
- **A `Name=` no other visible entry has.** The program that fills a role has the plain name, and an
  alternative is qualified: `Files (yazi)`.
- **`NoDisplay=true`** when a person does not start the program from a launcher: a server, a tray
  helper, a diagnostic, a session picker, or a terminal program that exits at once without an
  argument. In an entry upstream installs, set it with
  `desktop-file-edit --set-key=NoDisplay --set-value=true`, and put `desktop-file-utils` in
  `depends`. A server that is itself what a person opens stays visible, with its file name in
  `testing/visible-entries.allow`.
- **`MimeType=` only for a type that exists and that no other entry claims.** Defaults are set in
  `/usr/share/kdos/xdg/kde-mimeapps.list`. For a new type, install its XML as
  [frotz](#worked-example-frotz) does.
- **`Keywords=`** with the words a person would search for.
- **Never `X-KDOS-TUI=true`.** That key marks a file `kdos app tui` wrote and may delete.

With a built tree, preflight checks the icon, the command, the names and the hidden kinds.

Only four entries live under `fs/usr/share/applications/`, all hidden: `kdos-openarchive`, `kdos-doc`,
and `kdos-nomail` and `kdos-nooffice`, which open a note when no mail or office program is installed.
An office type added to the types `mimeapps.list` removes from Ark also goes in `kdos-nooffice`'s
`MimeType=` and gets a LibreOffice default; `testing/selftest.sh` checks both.

## Size and language policy

`kpkg` trims every package after `build.sh`, so a recipe deletes none of this itself.

| What | The rule |
|---|---|
| Languages | English only. Message catalogs (`.mo`, `.gmo`, `.qm`), KDE handbooks and manual pages of every other language are removed |
| Manuals | HTML and PDF files under `usr/share/doc` and `usr/share/texmf-dist/doc` are removed, except for a program that opens them itself |
| Manual pages | Kept, with the info pages, but for the pages of systemd units (`*.service.8` and the like) |
| Symbol tables | Removed from programs and shared libraries over 32 MiB; kept in everything smaller |
| Static archives | Every `.a` a build installs is kept |
| Licences | `usr/share/licenses` is never pruned |

Fonts, keyboard layouts, input-method dictionaries and other data that is not a catalog stay in every
language. If your program opens its HTML manual from a Help menu, add the path to `DOC_KEEP` in
`src/system/kdos-kpkg/prune.c`. Turn off an upstream option that strips on install
(`--disable-strip`, `--disable-install-strip`).

You may still pass `--disable-nls` where that saves build time and changes nothing else. What the
policy costs a reader of another language is in
[Known gaps](../06-reference/known-gaps.md#every-program-speaks-english).

## Manual pages

A port installs every manual page upstream ships or can generate, in
`$PKG/usr/share/man/man<section>/`.

| Upstream | The recipe |
|---|---|
| Installs its pages | Nothing, unless a flag turned them off |
| Puts them behind an option | Turn on that option alone (`--enable-man`, `-Dman=true`, `-DENABLE_MAN=ON`), not full documentation |
| Ships pages its installer skips | `install -Dm644 doc/foo.1 -t "$PKG/usr/share/man/man1"` |
| Has the program write its page | Run the built program into `$PKG/usr/share/man/man1` |
| Generates them with a tool | Put the tool in `depends` |

These generators are ports: `scdoc`, `help2man`, `asciidoc`, `asciidoctor`, `xmlto`, `libxslt` with
`docbook-xsl`, `python3-docutils` (`rst2man`), `perl` (`pod2man`), `texinfo`, `go-md2man`, `lowdown`,
`xmltoman` and `python3-sphinx`. A page that needs another one is not generated. Always name
`asciidoctor`: some builds use it whenever they find it.

**Markdown.** Pages that upstream feeds to `$(GOMD2MAN)` use `go-md2man` through upstream's own
targets. For pages written for pandoc, use `lowdown -s -Tman -o <page> <page>.md`, since `pandoc` is
too heavy a dependency for a page. `-M title=YQ -M section=1` stands in for a missing title block, and
`--out-no-smarty` keeps `--` in long options from becoming a dash. Check a new page with
`mandoc -Tlint`.

**Sphinx.** Build only the man output, `sphinx-build -b man`. Sphinx lives in `/usr/lib/python3-sphinx`
and runs only through its commands, so a build that tests `import sphinx` does not find it. Turn off
warnings as errors, since no intersphinx inventory can load offline. Drop an extension the tree lacks
with `-D extensions=<the list without it>`.

A [second version](#a-second-version-beside-the-first) installs no page that the first one has.

## Shipping a script the port carries

Write a small script of ours into `build.sh`, in a quoted heredoc whose delimiter is `KDOS_SH`:

```bash
install -d "$PKG/usr/libexec/aerc/filters"
cat > "$PKG/usr/libexec/aerc/filters/kdos-part" <<'KDOS_SH'
#!/bin/sh
...
KDOS_SH
chmod 755 "$PKG/usr/libexec/aerc/filters/kdos-part"
```

Preflight looks for that delimiter. It checks the script's syntax with `bash -n` and, with a built
tree, that the programs it runs exist. A script in a file of its own rebuilds the port too, but nothing
checks it. Without the quotes, `$1` would expand while the recipe runs.

## postinstall.sh

`postinstall.sh` runs on the target after every install of the package. Use it only for a job that must
happen there with the target's own programs, such as creating the account a daemon runs as. It is bash,
and it can read `$name`, `$version` and the recipe's helpers.

### Writing a hook

- **Work on `PKG_ROOT`, never on `/`.** A package is often installed into another root: an A/B update
  fills the inactive slot. Prefix every path with `"${PKG_ROOT:-/}"` and pass it to the tool:
  `groupadd -R`, `useradd -R`, `depmod -b`.
- **Give `chown` numbers**, read from `$PKG_ROOT/etc/passwd`. It looks names up in the running system.
- **Check before acting**, because the hook runs again on every reinstall. `PKG_OLD_VERSION` holds the
  `<version>-<release>` being replaced, and is empty on a first install.
- **Give a new account its `user` and `group` lines in `ports/accounts`**, with the next free number
  from 70 up. Otherwise the image build stops; see [Account numbers](build-system.md#account-numbers).
- **Set modes as well as owners**, since `kpkgadd` creates every directory 0755.
- **Keep per-machine state out.** What a hook writes while the image is made is the same on every
  machine. An init script generates such state at first boot.

The hook of `linux` is the one that writes outside the root: it puts the kernel on the
[ESP](../06-reference/glossary.md#esp) with `kdos-bootctl deploy /`, and only when `PKG_ROOT` is the
running system and `/boot/efi` is mounted.

Do not rebuild a cache that other packages also feed. `kpkg` does that.

## Shared indexes

When a package adds or removes a file under one of these directories, `kpkg` rebuilds the index. A
port installs the file and does nothing else:

| A file under | Rebuilds | Name |
|---|---|---|
| `/usr/share/glib-2.0/schemas/` | The GSettings schemas | `schemas` |
| `/usr/lib/gio/modules/` | The GIO modules | `gio` |
| `/usr/lib/gdk-pixbuf-2.0/` | The image loaders | `pixbuf` |
| `/usr/share/mime/packages/` | The MIME database | `mime` |
| `/usr/share/fonts/`, `/etc/fonts/` | The font cache in `/usr/lib/fontconfig/cache` | `fonts` |
| `/usr/share/fonts/` | `fonts.dir`, for the bitmap fonts Xwayland reads | `xfonts` |
| `/usr/share/info/` | The info `dir` | `info` |
| `/etc/udev/hwdb.d/`, `/usr/lib/udev/hwdb.d/` | `/etc/udev/hwdb.bin` | `hwdb` |
| `/usr/share/man/` | `mandoc.db`, for `apropos` and `whatis` | `man` |
| `/usr/share/texmf-dist/`, `/usr/share/texmf-local/` | TeX's `ls-R` files | `texmf` |
| `/usr/share/applications/` | `mimeinfo.cache` and `intent.cache` | `desktop` |
| `/usr/share/icons/<theme>/` | `icon-theme.cache` | `icons` |
| `/usr/lib/vlc/plugins/` | VLC's `plugins.dat` | `vlc` |

Never ship one of these index files. Turn off an install step that writes one, such as meson's
`-Dupdate-icon-cache=false`: two packages that own the same index conflict.

`KPKG_SKIP_INDEX` holds the names of indexes to leave alone, separated by spaces. The build sets it to
`man` and writes that index once, in `70_image`. A missing tool is skipped, and the index is written
when the tool's own package arrives. A tool that fails is a warning, not a failed install. Under
`--root`, the `pixbuf` and `vlc` tools run inside that root, which needs root.

## Vendoring

A build has no network, so Rust crates, Go modules, and Python, Hackage and npm packages come in a
*vendor bundle*, `<name>-vendor-<version>.tar.xz`, beside the source. Set `vendoring =` and run:

```sh
ports/fetch <port>
```

It takes the bundle from the port directory, the cache or the source archive, and makes one only when
none has it. Record its `sha256 =` like any source. A bundle that comes out different from its
recorded hash is refused.

| `vendoring` | The bundle holds | Build with |
|---|---|---|
| `rust` | `vendor/`, `.cargo/config.toml`, `Cargo.lock` | `cargo build --frozen --offline` |
| `go` | The module `vendor/` tree | `go build -mod=vendor` |
| `python` | Source distributions, build requirements included | `pip3 install` from that directory |
| `haskell` | Hackage tarballs and their `.cabal` files | `cabal v2-install` from that directory |
| `node` | `node_modules/` and `package-lock.json` | `npm` with `--offline` and the same `npmflags` |

Making a bundle needs the toolchains at the versions the recipes name, so it runs in a container: the
KDOS SDK when its toolchains match, and `kdos-fetch` (`ports/Containerfile.fetch`) otherwise.
`KDOS_FETCH_HOST=1` uses your machine's own toolchains. See
[Fetching sources in a container](build-system.md#fetching-sources-in-a-container).

### Where the bundle goes

**Unpack it in the directory the tool runs from**, not beside the manifest. Cargo looks for its
configuration from the current directory upwards, and reports every crate as missing when it does not
find it.

**`vendordir`** names the directory `ports/fetch` runs the tool in, when the manifest is not at the top
of the source (`src/rust` for `python3-cryptography`). In a KDE port whose Rust part is built by
Corrosion, such as `akonadi-search`, unpack the bundle into that directory and export
`CARGO_NET_OFFLINE=true` before the configure.

**`vendorsync`** names every further Cargo manifest the build runs, such as an `xtask` crate that
writes a manual page. Without it the offline build fails on that crate's first dependency. `oxipng` is
the example.

**A Python bundle** goes in `$SRC_ROOT/vendor` when the package keeps its code at the top of the source
and lists no packages, or setuptools takes `vendor/` for a second package. `python3-keyring` is the
example.

### The three Python keys

By default a Python bundle holds everything `requirements.txt` and the package's metadata name, with
their build requirements.

- **`pyrequirements = no`** ignores `requirements.txt`, which many projects use for optional packages.
- **`pyruntime = no`** leaves out the run-time dependencies, because they are ports already. It has no
  effect beside `pypackages`.
- **`pypackages`** lists exactly what to fetch, each name optionally pinned
  (`pypackages = svgelements:1.9.6 shxparser:0.0.2`). Nothing else is resolved. It makes a bundle even
  without `vendoring`.

#### Installing from a Python bundle

```bash
pip3 install --ignore-installed --no-deps --no-index --no-build-isolation --root=$PKG --prefix=/usr .
```

`--ignore-installed` is required, and preflight checks it. Without it, pip removes an installed copy
from the system the build runs on. `--no-deps` keeps pip from packaging whatever that system lacks. Add
`--find-links=vendor` to install from the bundle.

A module that two programs import is a `python3-*` port of its own, in both `depends` lines. Two
packages that carry the same module conflict.

Read the package's build-system requirements before you choose a version: a newer backend can cost
several more ports. A build-time package that is not a port goes into a directory of the build's own:

```bash
_back="$SRC_ROOT/backends"
pip3 install --no-deps --no-index --find-links=vendor --no-build-isolation \
	--target "$_back" expandvars hatch-fancy-pypi-readme
export PYTHONPATH="$_back${PYTHONPATH:+:$PYTHONPATH}"
```

### The Haskell bundle

The dependency set comes from the first of these a port has:

1. `hsplan`, a bootstrap plan inside the source. `ghc` and `cabal-install` use one.
2. `cabal.project.freeze` beside the recipe, written by hand. `pandoc` has one because the solver
   otherwise turns off its Lua support, its server and its embedded templates. Write it with
   `cabal freeze --constraint="<pkg> +<flag>"`, pass the same flags to `cabal v2-install`, and rewrite
   it before you fetch a new version.
3. `cabal freeze`, which `ports/fetch` runs itself.

`build.sh` puts the freeze back and points cabal at the bundle alone:

```bash
tar xf "$PORT_SRC/$name-vendor-$version.tar.xz" -C "$SRC_ROOT"
cd "${vendordir:-.}"
cp "$SRC_ROOT/vendor/cabal.project.freeze" .
export CABAL_DIR="$SRC_ROOT/cabal"
mkdir -p "$CABAL_DIR"
printf 'repository hackage.haskell.org\n  url: file+noindex://%s\n' "$SRC_ROOT/vendor" \
    > "$CABAL_DIR/config"
cabal v2-install --installdir="$PKG/usr/bin" --install-method=copy exe:<program>
```

Keep the repository's name, which the freeze asks for. Do not pass `--offline`: cabal then refuses every
package of the bundle.

### A bundle no tool writes

`ports/fetch` cannot make these. Rebuild one by hand when you bump its port, pack it with these `tar`
flags, record its hash and run `ports/publish <port>`: no other checkout can make it. This is `bat`'s,
the submodules its syntax sets are compiled from:

```sh
git clone --depth 1 --branch v<version> https://github.com/sharkdp/bat
cd bat && git submodule update --init --depth 1
find $(git submodule status | awk '{print $2}') -name .git -prune -o -type f \
    \( -name '*.sublime-syntax' -o -name '*.tmTheme' -o -iname 'license*' \
       -o -iname 'notice*' -o -iname 'copying*' \) -print | sort > list
tar --sort=name --mtime=@1735689600 --owner=0 --group=0 --numeric-owner --mode=go-w \
    --format=gnu --use-compress-program='xz -9 -T1' -cf bat-assets-<version>.tar.xz -T list
```

`delta` and `presenterm` embed `bat`'s compiled sets. When you bump `bat` or `presenterm`, check that
both `Cargo.lock` files name the same `syntect`. `delta` builds only when the `bat` in its bundle is the
version installed.

| Port | What its bundle holds |
|---|---|
| `pdfium` | `//build`, `third_party/abseil-cpp` and `generate_shim_headers.py`, laid out under `vendor/` at the revisions the branch's `DEPS` names. The recipe's `_build_rev` and `_abseil_rev` name them too, and `build.sh` refuses a mismatch |
| `texlive` | `tlpkg/texlive.tlpdb` at the `texlive-<year>.0` svn tag. tug.org answers 406 without the header `Accept-Encoding: zstd` |
| `koreader` | Every `base/thirdparty/*/build/downloads` after `make TARGET= KODEBUG= download-all` in the `kdos-fetch` container, with stand-ins for `meson` and `nasm` on `PATH`; without `thirdparty/fonts`, `eng.traineddata` and the `*.lock` files |
| `surfer` | `cargo vendor` over the source with its `f128` and `instruction-decoder` submodules unpacked in place |
| `libreoffice` | Every file `download.lst` names, from `dev-www.libreoffice.org/src` or `/extern`, in `externals/` |
| `librepcb` | `cargo vendor --sync libs/slint/Cargo.toml`, run in `libs/librepcb/rust-core` |
| `fwupd-snapshot` | Firmware metadata from the LVFS, made by `ports/fwupd-snapshot` when a release is cut. The tool checks the LVFS signature and writes the recipe's `version` and `sha256` |

Run cargo for these in the fetch container.

### Archives preflight accepts

Preflight accepts an archive in a port directory when a `source =` line, a `sha256 =` line or the vendor
bundle accounts for it. It fails on any other that git tracks, and on a file that is empty or not an
archive, such as an error page saved under a tarball's name. It lists an untracked leftover.

`make fetch` deletes a leftover from an older version by itself when `ports/.srccache` has the same file,
because the leftover would change the recipe hash. `make fetch-check` only lists them.

### A Rust port's version is pinned by this tree's compiler

Cargo refuses a crate that asks for a newer Rust than the `rust` port, 1.100.1. Pin the port to the newest
release that builds. A release can also fail without saying so in its metadata, so build it. Bumping
`rust` itself means making every Rust bundle again.

## A second version beside the first

Some software needs an older version than the tree's. Such a port is called a slot: `llvm21`, `clang21`,
`lld21`, `lua54` and `openssl3`. A slot may write no path the main version writes. There are three ways:

- **Versioned names.** `lua54` renames everything: `lua5.4`, `include/lua5.4`, `liblua5.4`, `lua5.4.pc`.
- **The run-time library only.** `openssl3` installs `libssl.so.3` and `libcrypto.so.3`, for programs
  built elsewhere and for Qt 5. It has no headers and no `openssl` command.
- **A private prefix.** The LLVM 21 ports live in `/usr/lib/llvm21`, and a consumer asks for them:
  `zig` passes `CMAKE_PREFIX_PATH=/usr/lib/llvm21` and names the slot in `depends`.

**Qt 5 and OpenSSL.** No Qt 5 program may load OpenSSL 4 beside the slot: musl has one symbol namespace,
and each library would call into the other. A Qt 5 port that links OpenSSL pins the 3.5 release in
`_openssl`, as `qt5-qtbase` does, and passes the slot's two `.so.3` files as `OPENSSL_SSL_LIBRARY` and
`OPENSSL_CRYPTO_LIBRARY` with `OPENSSL_INCLUDE_DIR`. Keep a library that links OpenSSL 4, such as
`libldap`, out of its `depends`.

**LLVM.** The ports of the current series each carry the whole `llvm-project` tarball and configure one
directory of it. `libunwind`, `openmp` and `compiler-rt` configure `runtimes` and name themselves in
`LLVM_ENABLE_RUNTIMES`. LLVM's `libunwind` is in `/usr/lib/llvm-libunwind`, because `libunwind-nongnu` owns
the usual names. `FileCheck`, `not`, `count` and the other test tools are in `/usr/lib/llvm/utils`.

## A second build of the same source

When a package's full build needs something that depends on the package, split it in two. The first port
builds without the feature. The second builds the same source later and packages only the files the
feature adds.

| First | Second | The second adds |
|---|---|---|
| `glib` | `glib-introspection` | The GIR and typelib files |
| `python3` | `python3-tkinter` | `_tkinter`, `tkinter`, `turtle`, `turtledemo`, `idlelib` |
| `util-linux` | `util-linux-login` | `login`, built with PAM |
| `tlp` | `tlp-pd` | The power-profiles daemon |
| `gcc-arm-none-eabi`, `gcc-riscv64-unknown-elf` | `libstdcxx-arm-none-eabi`, `libstdcxx-riscv64-unknown-elf` | libstdc++ against picolibc |
| `limesuite`, `nmap`, `v4l-utils`, `stlink` | `limesuite-gui`, `zenmap`, `qv4l2`, `stlink-gui` | The graphical front end, in `44_apps` |

The second port:

- saves the source under the first port's file name, `glib-$version.tar.xz::<url>`, with the same hash;
- has the first port's `version`, and both carry one `group =`, so they are bumped together;
- passes the first port's options, except the one it turns on;
- installs into a directory of its own and copies only the added files into `$PKG`.

A port that builds introspection data from a glib library names both `gobject-introspection` and
`glib-introspection` in `depends`. `stlink` has no switch for its GUI, so its recipe deletes those files.

`perf` builds from `linux`'s tarball, and preflight fails when their versions differ. `linux` also builds
two modules from other sources: v4l2loopback, whose `_v4l2loopback` helper must match
`v4l2loopback-utils`, and `wl`, whose `wl-linux-7.patch` may need a change when the kernel is bumped (see
[linux's note](../../../ports/core/boot/linux/kfs.md)).

## Checking a recipe change

Write the changed recipe as `kpkgbuild.new` beside the current one, and a changed script as
`build.sh.new`. Then, on a KDOS system or in the build chroot:

```sh
kpkg verify <port>            # build with both, and compare the contents of the two packages
kpkg verify --repro <port>    # build the same recipe twice, and require identical bytes
```

It builds in a directory under `/tmp` and leaves the ports tree alone.

## Checking for new versions

`ports/update` asks upstream for releases newer than each recipe's version, and can apply the bump. It
needs the network, `curl` and `git`. It commits nothing.

```sh
ports/update zlib openssl                      # check these, then review each bump
ports/update --check curl                      # report only
make updates                                   # the whole tree
make updates PORTUP_ARGS=--cve                 # also ask which versions are vulnerable
```

| Option | Does |
|---|---|
| `--check` | Report only. Exit 1 when there is an update |
| `--json` | Print the results as JSON |
| `--no-fetch` | On accepting, rewrite only the `version =` line |
| `--refresh` | Ignore the results cached for a day in `ports/.update-cache.json` |
| `--cve` | Ask repology, which tracks versions across distributions, about each version |
| `--jobs <n>` | Checks at once, 1 to 32; the default is 8 |
| `--revdeps` | Report only, with the installed packages that link each library; `--root <path>` names the root |
| `--revert` | Put a port back to a released recipe, with `--reason <text>` and `--from <ref>` |
| `--selftest`, `--fixture <dir>` | Test the checker offline from recorded answers |

In the review, `y` accepts a bump, `n` skips it, `d` shows the URL and the diff, `a` accepts all the rest
and `q` stops.

Accepting rewrites `version =`, fetches the new source and rewrites each `sha256 =` line, the vendor
bundle's included. If the fetch fails, the old version comes back. **A group is accepted whole, and its
`sha256 =` lines are not rewritten:** record them by hand, as after `--no-fetch`. Then
[publish](#publishing-sources).

The exit status is 0 when everything is current or applied, 1 when `--check` or `--revdeps` found an
update, and 2 when a fetch failed and the old version could not be put back. Edit that recipe by hand
before you build.

### Installed consumers of a bump

A library bump that changes a soname has to rebuild every package that links it. See how many there are
before you accept one:

```sh
ports/update --revdeps --root build/fs zlib mesa tokei
```

It counts shared libraries only, not Python or QML modules. `not installed here` means the root does not
hold the port, not that nothing uses it.

Raise `release` in every consumer whose own version stays. A machine with one slot updates a package only
when its version or release moved, so a consumer left alone keeps linking a library that is gone and does
not start. Every Qt bump, patch releases included, does the same to consumers of Qt's private API.
`testing/updatecompat.sh` fails a release candidate on either.

### Reverting a bump

```sh
ports/update --revert goxel --reason "fails against ICU 79"
ports/update --revert --from <commit> --reason "..." kdenlive
```

This restores the port's directory from the git ref (`v0.2` without `--from`), writes
`<port> <version> <reason>` to `ports/holds-v0.3` and fetches the old source. It refuses a port the ref
does not have, and one whose directory holds a file git does not know. Rebuild the port afterwards, with
`KDOS_MAKE_BINHOST=1`. The exit status is 0 when every named port was put back, and 1 when one was
refused.

The hold does not stop the checker from offering the bump; only a `series` key does. When you bump a held
port later, delete its line in the same change, or `testing/updatecompat.sh` fails.

### Steering the checker from a recipe

Most ports need nothing. When the answer is wrong, set one of these:

| Key | Use it when |
|---|---|
| `watch` | Upstream lists its releases where nothing reached from the source URL leads |
| `series` | The port stays on one version line |
| `devseries` | Upstream marks development releases by number |
| `group` | Ports must be bumped together and the checker does not join them by itself |

### How the checker decides

Each port is *newer*, *current* or *unknown*. *Unknown* means the checker could not tell, and it gives
the reason. It never means current.

Ports are grouped by KDE release set first, then by `group =`, and otherwise by the forge organisation
together with the current version.

A candidate is offered only after the recipe, with the new version in it, names a file that answers a
request. When upstream has the file somewhere else, the answer names the place, and the recipe's `source`
is what you change.

#### Discovery

The checker asks the first of these that applies to the first `source` URL:

1. the `watch` key's forge or page;
2. a registry: PyPI, crates.io or CPAN;
3. a forge's tags, through git;
4. SourceForge's file feed;
5. the directory the file is in, or its parent when the directory is named for the version;
6. the homepage and its download pages;
7. repology, whose answer is marked low-confidence.

`watch` takes a forge repository, a page, a JSON index or a manifest that names the release files.
`chromium`, `fontconfig`, `netcdf-c`, `openvpn`, `rust` and `udunits` set it.

A source pinned to a commit is current while the commit is the tip of a release branch, and unknown
otherwise. A GitHub tag with no release is marked low-confidence in a project that publishes releases.

#### Filtering

These are dropped:

- a version numbered another way than the recipe's;
- a pre-release (`rc`, `alpha`, `beta`, `dev` and the like), unless the recipe is on one;
- a pretest: 90 to 99 in the third place or later;
- a development series, by `devseries`. `odd-minor` means an odd second number is one, as in GLib.
  `preview-minor` means a second number of 90 or more is;
- a release outside `series`.

`series` is matched on whole components: `21` holds `21.1.8` and not `210.1`. The answer still names what
is past it, as in `held to series 21; newest upstream 23.1.6`. Use it for a slot, for a port held to an
upstream major line, and where a consumer needs one version, as Wine does `wine-mono`.

## Publishing sources

Sources are not in git. They are files attached to releases of the `kunaldawn/kdos` repository on GitHub,
in numbered volumes `sources-1`, `sources-2` and on. `ports/sources.idx`, which is in git, says where each
hash is. A new or changed source has to be uploaded, and its index line committed, before you push the
recipe. Otherwise nobody else can rely on building it.

A version bump, end to end:

```sh
ports/update <port>                 # accept the bump
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
ports/publish <port>                # upload, and write the line in ports/sources.idx
python3 testing/bookcounts.py --write   # the version in the ports catalogue
make book-data                      # or make book-stamp without a built tree
git commit ports/core/<shelf>/<port> ports/sources.idx docs/kdos docs/kfs/data
git push                            # the pre-push hook checks it all
```

Uploading needs a maintainer's token with write access to the repository. It is read from
`$KDOS_SOURCES_TOKEN` or `~/.config/kdos/sources-token`, which is refused when others can read it.
Without one, run `ports/publish --check <port>` and name the ports it lists in your pull request.

A file git tracks is never archived. A source that is still in git's index is not fetched either: take it
out with `git rm --cached <file>`.

### `ports/publish`

```text
ports/publish [--dry-run | --check] [--history] [--all | port…]
ports/publish --plan [--dry-run]
ports/publish --describe [--dry-run]
ports/publish --rehome [--dry-run] [port…]
ports/publish --retire [--dry-run]
ports/publish --orphans [--prune=yes-delete]
ports/publish --freeze <kdos-tag> [--dry-run | --check]
ports/publish --release <kdos-tag> …
ports/publish --audit <kdos-tag>
ports/publish --withdraw <kdos-tag> [--dry-run]
```

With port names it uploads what their recipes name and the archive lacks. With none it takes every hash
that the upstream branch or the index does not have yet, and with `--all` every recipe. It hashes each
file again before it uploads it. Run it again after an interruption: it sends only what is missing.

| Mode or flag | Does |
|---|---|
| `--check` | List what is missing, and exit 1 if anything is |
| `--dry-run` | Show what would happen, with no upload |
| `--history` | Also take the Git LFS files that old commits name |
| `--plan` | Give each new shelf in `ports/shelves` a volume; also `make publish-plan`. Needs no network |
| `--describe` | Rewrite the titles and notes of the archive's releases |
| `--rehome` | Move files to the volume of the shelf that owns them now. Run it, commit and push the index, and run it again: **the second run deletes the old copies** |
| `--retire` | **Delete** every empty `src-<shelf>` release of the older layout, and its tag |
| `--orphans` | List index lines no recipe names. `--prune=yes-delete` **deletes** those files, except any a `v*` tag or a `build/freeze/` list names |
| `--freeze`, `--release` | Make a system release; see [Cutting a release](developing.md#cutting-a-release) |
| `--audit` | Check a published one; see [Auditing a published release](developing.md#auditing-a-published-release) |
| `--withdraw` | **Delete** a system release; see [Withdrawing a release](developing.md#withdrawing-a-release) |

It exits 0 when everything wanted is archived, 1 when something is missing or failed, and 2 when a name or
an asset holds other bytes. Only a 404 counts as missing. Any other answer stops the run with
`archive unreachable`, because an outage proves nothing. Only one run may write the index at a time.

A file over 1900 MiB is uploaded in parts. A volume holds at most 1,000 files, and a file with no room in
its own goes to another: the index says which.

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SOURCES_TOKEN` | `~/.config/kdos/sources-token` | The upload token |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | The index |
| `KDOS_PUBLISH_DELAY` | `8` | Seconds between calls that create, change or delete, to stay under GitHub's limits |
| `KDOS_LINK_WAIT` | `5` | Seconds added before each retry of a read |
| `KDOS_PUBLISH_JOBS` | `16` | Checks run at once |
| `KDOS_RELEASE_CAP` | `1000` | Files per release, which is GitHub's limit |
| `KDOS_VOLUME_FILL` | `650` | Files per volume that `--plan` aims for |
| `KDOS_PART_SIZE` | `1992294400` | The size above which a file is split |
| `KDOS_LFS_STORE` | `<git dir>/lfs/objects` | Where `--history` finds files |
| `KDOS_REPO` | `kunaldawn/kdos` | The repository `--freeze` and `--release` write to |
| `KDOS_RELEASE_PKGDB` | `build/fs/var/lib/kpkg/db` | The package database `--release` checks the binhost against |

`KDOS_SOURCES_REPO` and `KDOS_SOURCES_BASE` are `ports/fetch`'s; see
[Fetch cannot reach the archive](build-troubleshooting.md#fetch-cannot-reach-the-archive). Publishing
refuses an empty or local `KDOS_SOURCES_BASE`.

### The pre-push hook

Turn it on once in each clone. It replaces `.git/hooks`, git-lfs's own hooks included:

```sh
git config core.hooksPath script/hooks
```

Before a push leaves your machine, it checks, in order:

| Check | Refuses | Skip with |
|---|---|---|
| Layout | A recipe outside `ports/core/<shelf>/<name>/`, an unlisted or misnamed shelf, a port name used twice | `KDOS_SKIP_LAYOUT_CHECK=1` |
| Patches | A new or changed `.patch` or `.diff` with no `Subject:` line | `KDOS_SKIP_PATCH_CHECK=1` |
| Books | `README.md`, a page or the book's stamp that does not match the tree | `KDOS_SKIP_BOOK_CHECK=1` |
| SDK | A line of `ports/sdk.idx` whose file its release does not have | `KDOS_SKIP_PUBLISH_CHECK=1` |
| Archive | A new hash that `ports/sources.idx` or the archive does not have | `KDOS_SKIP_PUBLISH_CHECK=1` |

Put the variable before the command, `KDOS_SKIP_BOOK_CHECK=1 git push`, and it skips that check for one
push. The books check reads your working copy and the others read the pushed commit, so push from a
checkout of what you push. The last two also refuse when GitHub cannot be reached, since they cannot tell
what is missing.

[Build troubleshooting](build-troubleshooting.md#sources-fetching-and-publishing) has the fix for each
message.

## See also

- [Build troubleshooting](build-troubleshooting.md): failures, by message
- [Developing](developing.md): the rebuild loops, and where sources come from
- [The build system](build-system.md): how phases install what you wrote
- [Packaging](../03-architecture/packaging.md): what a package is and how it is verified
- [Testing](testing.md): what preflight checks
- [Decisions](../01-philosophy/decisions.md#the-build-shell-lives-beside-the-recipe): why a recipe is two
  files
- [KDOS from Scratch](../../kfs/README.md): every recipe as a page

<!-- book-nav -->
---

*Part V — Building and developing, chapter 33.* Previous: [32. The build system](build-system.md) · [Contents](../README.md) · Next: [34. Build troubleshooting](build-troubleshooting.md)
