## About

GNU binutils is the set of tools that turn compiled code into programs and inspect the result.
It holds:

- the assembler, `as`, which turns assembly text into object files;
- the linker, `ld`, which joins object files into a program or a library;
- the tools that read and edit object files: `ar`, `nm`, `objcopy`, `objdump`, `readelf`,
  `strip` and the rest.

These sit over the shared libraries `libbfd`, `libopcodes`, `libctf` and `libsframe`.

GCC assembles and links every program it compiles through this package.
[kpkg](../../../../docs/kdos/06-reference/glossary.md#kpkg) itself runs `objcopy` on the largest
objects of a package (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

Two [phases](../../../../docs/kfs/17-appendices/glossary.md#phase) of the build name this port.
`20_selfhost` builds it after [zlib](#port-zlib) and [xxhash](#port-xxhash), which it builds
against, and before [gcc](#port-gcc). `30_foundation` names it again so that a changed recipe is
rebuilt before the rest of that phase.

This package replaces the binutils that [Part III](#03-bootstrap-090-binutils) built with the
cross compiler. The [chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot) is the system
being built, entered as `/`. This binutils is native to the chroot's own triple, the name that
identifies the machine and system a toolchain builds for, so it installs every tool under its
plain name. The reasons are in
[The toolchain rebuilt as packages](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost).

The source is configured and built in a `build` directory of its own inside the tree, as
`binutils/README` recommends.

## Flags

- `--disable-werror` — does not turn compiler warnings into errors. configure adds `-Werror`, the
  compiler flag that makes every warning an error, under GCC whenever `bfd/development.sh` sets
  `development=true`, and this release's tarball sets it. Without the switch, any warning a newer
  compiler raises in binutils' own code stops the build.
- `--enable-64-bit-bfd` — builds `libbfd` with 64-bit addresses. On an x86-64 host this is
  already the case; the switch states it.
- `--enable-deterministic-archives` — makes `ar` and `ranlib` behave by default as they do with
  `D`: zero owners, groups and timestamps, and one file mode, for every archive member and the
  index. An archive is the `.a` file that holds a static library. A static library a port builds
  is then the same bytes on every build, which
  [Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages)
  depends on.
- `--enable-ld=default` — builds the GNU linker and makes it the default `ld`. It is installed as
  `ld` and as `ld.bfd`. The choice matters only beside gold, a second linker. configure builds
  gold only when given `--enable-gold`, and the release tarball does not carry its source, so
  `ld.bfd` is the one linker the package installs.
- `--enable-lto` — builds link-time-optimisation (LTO) support into the tools. With LTO the
  compiler optimises a program as a whole when it is linked.
- `--enable-plugins` — lets `ld`, `ar`, `nm` and `ranlib` load plugins. `ld` loads GCC's LTO
  plugin through it whenever GCC links with `-flto`. `ar` and `nm` search `/usr/lib/bfd-plugins`,
  which holds only binutils' own `libdep.so`. A port that archives LTO objects therefore uses the
  `gcc-ar` wrappers (see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port), "LTO only for the
  hot libraries").
- `--enable-shared` — builds `libbfd`, `libopcodes`, `libctf` and `libsframe` as shared
  libraries, which the tools link. Without it a static copy would be linked into each program.
- `--with-system-zlib` — uses the installed zlib instead of the copy in binutils' source tree.
  The tools use zlib for reading and writing compressed debug sections.
- `--with-xxhash` — compiles xxHash, a hash function, into `ld` from `xxhash.h`, which adds the
  `--build-id=xx` style. Because the switch is given outright, configure stops if `xxhash.h` is
  missing rather than leaving the style out. The tree's own `LDFLAGS` ask for `--build-id=sha1`.
- `--without-zstd` — turns off zstd-compressed debug sections. [zstd](#port-zstd) does not exist
  in `20_selfhost`, where binutils is first built. The switch keeps it off in every phase, so
  `ld` is the same whichever phase last rebuilt it.
- `--without-debuginfod` — stops `readelf` and `objdump` fetching debug information from
  debuginfod servers. The library for it comes from elfutils, and the
  [elfutils](#port-elfutils) port is built without it.
- `--without-msgpack` — stops `readelf` decoding the msgpack-encoded metadata notes of AMD GPU
  objects. msgpack is not a port.
- `tooldir=/usr` — set on both `make` lines. It puts the tool directory, which holds a second
  copy of the main programs and the linker scripts, at `/usr` instead of `/usr/<triple>`. The
  programs then install once, in `/usr/bin`, and the linker scripts in `/usr/lib/ldscripts`,
  with no directory named after the target.

## Notes

The `install` line after the build adds manual pages to the package. It copies the pages of the
`binutils/` tools and of `as` from the source's `doc` directories, where the release carries
them already formatted, into the package's `man1`. The `rm` line then deletes the pages of
`dlltool`, `windres` and `windmc`, which document Windows-target tools this build does not
install.

`libbfd` and `libopcodes` carry the full version in their file name and in their soname, the
name a program records for a shared library it links. The form is `libbfd-<version>.so`, where
`<version>` is `2.47.20260726` for this tarball. A program linked against either library must
therefore be rebuilt whenever binutils changes version. `libctf` and `libsframe` have ordinary
numbered sonames.

repology matches 12 advisories against 2.47: CVE-2026-90801 to CVE-2026-90804, CVE-2026-90828 to
CVE-2026-90831 and CVE-2026-91779 to CVE-2026-91782. They are crashes and overflows in `ld` and
the BFD library on crafted object files, found by fuzzing. No release carries their fixes yet,
and none is carried here. A patch would change the toolchain's
[recipe hash](../../../../docs/kfs/17-appendices/glossary.md#recipe-hash) and with it every
package's build configuration, which stays fixed for the release. `ld` reads the objects of the
build it links, so the input that triggers them is not untrusted.
