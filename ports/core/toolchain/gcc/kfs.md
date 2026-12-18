## About

GCC, the GNU Compiler Collection, turns source code into programs. It is KDOS's compiler for C,
C++ and Fortran, and it comes with the runtime libraries that programs in those languages link:
`libgcc_s`, `libstdc++`, `libgfortran`, `libgomp`, `libatomic` and the sanitizer runtimes. This
package compiles the C, C++ and Fortran of every later port, apart from the few recipes that
choose clang, and `cc` is a link to it.

It is the last port `20_selfhost` builds. It comes after [gmp](#port-gmp), [mpfr](#port-mpfr),
[mpc](#port-mpc) and [zlib](#port-zlib), which it links, and with [binutils](#port-binutils)
already rebuilt.

It is the second native GCC of the tree, a native compiler being one that runs on the same kind
of system it compiles for. [Part III](#03-bootstrap-100-gcc) built one with the cross compiler,
and this one is that compiler compiling itself inside the
[chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot). Its target is the chroot's own
`x86_64-pc-linux-musl`, not the bootstrap's `x86_64-kdos-linux-musl`. Its install hook,
`postinstall.sh`, clears away what the bootstrap left under the old name.
[What the gcc hook removes](../../../../docs/kfs/05-selfhost/intro.md#what-the-gcc-hook-removes)
lists it, and the reasons are in
[The toolchain rebuilt as packages](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost).

`30_foundation` names gcc again, so a changed recipe is rebuilt before anything else in that
phase compiles.

The source is configured and built in a `build` directory of its own inside the tree. GCC's
installation manual does not support building in the source directory itself. It recommends a
build directory outside the tree and says a subdirectory of it, as here, should work as well.

## Flags

- `--libexecdir=/usr/lib` — install the compiler's internal programs (`cc1`, `cc1plus`, `f951`,
  `collect2`, `lto1`, `lto-wrapper`) under `/usr/lib/gcc/<triple>/<version>/` instead of
  `/usr/libexec`. These are the programs the `gcc` command runs to do the work. Part III's GCC is
  configured with the same switch.
- `--enable-languages=c,c++,fortran,lto` — build the front ends, the parts of the compiler that
  read each language, for C, C++ and Fortran. It also builds the LTO front end, `lto1`, which
  `-flto` needs at link time; LTO is link-time optimisation, where the compiler optimises a
  program as a whole when it is linked. `gfortran` is the Fortran compiler of the numerical
  ports, [openblas](#port-openblas), [R](#port-R), [scipy](#port-scipy) and the rest.
- `--disable-bootstrap` — build the compiler once. A native GCC build otherwise compiles itself
  three times and compares the last two stages. The compiler building it here is the bootstrap's
  GCC of the same version.
- `--with-system-zlib` — use the installed zlib instead of the copy in GCC's source tree. GCC
  compresses LTO bytecode, the form of the code it saves for link-time optimisation, with it.
- `--without-zstd` — do not use zstd for LTO bytecode, and use zlib instead. [zstd](#port-zstd)
  does not exist in `20_selfhost`. With the switch, the compiler is the same whichever phase
  rebuilds it, as [binutils](#port-binutils)' is.
- `--without-isl` — build without the isl library, so the Graphite loop optimisations
  (`-floop-nest-optimize` and the rest) are not available. isl is not a port.
- `--enable-linker-build-id` — pass `--build-id` to the linker on every final link. Every
  executable and shared library GCC links then carries a build ID, even when a build's own link
  line leaves out the tree's `LDFLAGS`.
- `--disable-multilib` — build the 64-bit runtime libraries only, with no 32-bit (`-m32`) copies
  beside them.
- `--enable-threads=posix` — use POSIX threads for the C++ and Fortran runtimes' thread support.
  This is the default on Linux; the switch states it.
- `--enable-__cxa_atexit` — register C++ static destructors with `__cxa_atexit`, which musl
  provides. GCC already defaults to this on Linux targets; the switch states it.
- `--enable-default-pie` — compile and link every program as a position-independent executable
  unless told otherwise, so it is loaded at a random address.
- `--enable-default-ssp` — turn on `-fstack-protector-strong` for every compile. With
  `--enable-default-pie`, this is the part of the tree's hardening the compiler supplies by
  itself (see [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)).
- `--enable-host-pie` — build GCC's own programs as position-independent executables.
- `--enable-host-bind-now` — link GCC's own programs with `-z now`, so every symbol is resolved at
  start and the GOT can be read-only. The GOT, the global offset table, is where a program keeps
  the addresses of the symbols it uses from shared libraries.
- `-with-pkgversion="KDOS"` — print `KDOS` where `gcc --version` prints `GCC`: `gcc (KDOS)`. It
  is spelled with one dash, which autoconf's option parser accepts as it does two.
- `CFLAGS_FOR_TARGET` — the C flags for the libraries GCC builds for its target (`libgcc`,
  `libgfortran`, `libgomp`, the sanitizers). When it is unset, configure takes the build's
  `CFLAGS` and puts `-g` in front of them, so the packages would carry DWARF, the debug
  information format. The tree's `CFLAGS` are passed with their `-std=` option cut out, so these
  libraries compile under the C standard their own makefiles or GCC's default give them.
- `CXXFLAGS_FOR_TARGET` — the same for the C++ libraries, `libstdc++` above all: the tree's
  `CXXFLAGS`, with no `-g` added.
- `LDFLAGS_FOR_TARGET` — the tree's `LDFLAGS` for the shared runtime libraries, so `libstdc++.so`
  and the rest are linked with `-z now` and the other release link flags.

## Patches

- `t-linux64-lib.patch` — changes one line of `gcc/config/i386/t-linux64`: the operating-system directory of the 64-bit multilib becomes `../lib` instead of `../lib64`. GCC then installs its runtime libraries in `/usr/lib` and searches there, and nothing it links records a `/usr/lib/../lib64` `RPATH`, a library search path stored inside a program. KDOS has one library directory, `/usr/lib`; `/usr/lib64` is a link to it (see [Syncing fs/](../../../../docs/kdos/05-developer/build-system.md#syncing-fs)).

## Notes

The recipe's `facet_dev =` line moves the compiler into the package's development
[facet](../../../../docs/kdos/03-architecture/packaging.md#facets). That facet holds:

- the drivers under `/usr/bin`;
- everything under `/usr/lib/gcc/` (`cc1`, `cc1plus`, `f951`, `lto1`, the `crt` files, `libgcc.a`
  and the plugin headers);
- the `.o` and `.spec` files in `/usr/lib`;
- `libcc1` and the sanitizer runtimes;
- `/usr/share/gcc-<version>` and the manual pages.

What is left is the run-time libraries: `libstdc++`, `libgcc_s`, `libgfortran`, `libgomp`,
`libquadmath`, `libatomic` and `libitm`. Most of the base links them, so gcc stays in the base,
and a machine with `FACETS=run` carries about 10 MB of it instead of 339 MB. A build here restores
the facet first (`kdos update install --dev gcc`, which a source install runs itself). The line is
part of the recipe hash, so a change to it rebuilds gcc and every port keyed on it.

After `make install`, `build.sh` does five more things:

- It copies the manual pages of `gcc`, `g++` and `gfortran` and the info manuals of `gcc`,
  `gccint`, `cpp`, `cppinternals` and `gfortran` from the source, where the release carries them
  already built. GCC's build regenerates those three manual pages with `pod2man`, from
  [perl](#port-perl), and makes info manuals only when configure finds `makeinfo`, from
  [texinfo](#port-texinfo). Both ports are built in `30_foundation`, after this one. Without
  them, `make install` writes a placeholder file for each of the three pages and installs none of
  those info manuals.
- It deletes `gccinstall.info` from the package. `make install` writes that manual only when
  `makeinfo` exists, so without the deletion the package's contents would depend on whether
  [texinfo](#port-texinfo) was already in the tree. The install hook removes the bootstrap
  compiler's copy of the same path. A package that owned that path would have its own file
  deleted by its own hook and fail `kpkg check`.
- It links `/usr/bin/cc` to `/usr/bin/gcc`, the name make's built-in rules and many makefiles call.
- It moves libstdc++'s pretty-printer hook, `libstdc++.so.6.*-gdb.py`, to
  `/usr/share/gdb/auto-load/usr/lib/`. This script teaches the gdb debugger to show C++ standard
  containers readably. gdb runs such a script only from its safe auto-load path, so beside the
  library it would be declined and every standard container would print as its internals.
- It runs `strip --strip-debug --enable-deterministic-archives` on every ELF file and static
  archive under `/usr/bin` and `/usr/lib`, found by its first four bytes. libgcc's makefile puts
  `LIBGCC2_DEBUG_CFLAGS`, `-g` by default, after every flag it is given, and GCC's top-level
  makefile passes no variable from its command line down to the libraries it builds
  (`MAKEOVERRIDES=`), so no flag reaches it: `libgcc.a`, `libgcc_eh.a` and `libgcc_s.so.1` are
  compiled with DWARF. Every program that links a piece of `libgcc.a` (the CPU feature probe,
  the soft-float and unwinder routines) carries that DWARF into its own package, and GCC's own
  programs carry the libgcc of the compiler that built them. The strip keeps the symbol tables
  and the unwind tables, and the archive members keep their zero timestamps, so the package stays
  reproducible.

The one advisory repology matches against 16.2.0, CVE-2023-4039, does not apply to this build. It
is a weakness of `-fstack-protector` on AArch64 alone, where dynamically sized locals were laid
out past the guard, and KDOS builds for x86-64. Its range in repology is a date, not a version.
