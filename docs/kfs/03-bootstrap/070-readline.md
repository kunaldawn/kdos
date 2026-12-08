# Readline

GNU readline is the library that lets you edit a line at an interactive shell prompt. It handles
cursor movement, the history list and completion.

The [bootstrap]{.idx} builds readline for one consumer: the bash of the [next step](080-bash.md).
That bash links this copy instead of the one bundled in its own source.

`070_readline.sh` cross-compiles the shared libraries, which means it builds them on one system to
run on another, here KDOS. A shared library is one that programs load when they start, instead of
carrying their own copy. The step builds from the [readline](#port-readline) port's source tarball
and links against the ncurses that [`040_ncurses.sh`](040-ncurses.md) installed. ncurses is the
library programs use to control a text terminal.

**Source:** the archive of the [readline](#port-readline) port, without its patch series\
**Installs into:** `build/fs/usr`\
**Approximate build time:** 0.1 SBU

The build time is in [SBU](../17-appendices/glossary.md#sbu), the unit this book uses for every
build time.

## Installation of readline

The step unpacks the port's tarball and builds in a `build` directory inside it, so the source tree
itself is never written:

<!-- kfs:include script/phases/10_bootstrap/070_readline.sh lines=24-39 pin=e48860606062 -->

`extract_port_source` unpacks the tarball the recipe names first and nothing else. The port also
carries the official upstream patch series beside that tarball (`readline<ver>-NNN`, numbered from
001). Because the helper leaves those files alone, the patches are not applied here.

### The meaning of the configure options

`configure` is the script in the source that inspects the system and writes the makefile for the
build. The step passes it three options.

`--host=$KDOS_TARGET`
: Build for KDOS with the cross compiler. readline's configure is given no `--build`, so it works
  out the build machine with its own `config.guess`. It then concludes it is not cross-compiling
  (see [Part III](intro.md#the-shape-of-a-step)).

`--prefix=/usr`
: The libraries go to `/usr/lib`, the headers to `/usr/include/readline`.

`--disable-static`
: Install only `libreadline.so` and `libhistory.so`, with no `.a` archives beside them. A `.a`
  archive is the static form of a library, which is copied into a program when the program is
  built. Nothing in the bootstrap links readline statically.

### The meaning of the make variable

`SHLIB_LIBS="-lncursesw"`
: Link `libreadline.so` against ncurses' wide-character library, so the shared library itself
  records that it needs `libncursesw.so`. readline calls the terminal functions. Built without
  this variable, it leaves those functions for every program that links readline to supply. The
  variable is given on the `make` command line, where it overrides the value configure wrote into
  the makefile.

### Removing the HTML manuals

The `rm` deletes the HTML manuals the install writes under `/usr/share/doc/readline`.

The reason is what happens to these files later. kpkg, the KDOS package manager, prunes HTML
manuals from every package (see
[Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)), so
the readline port never installs these files again. A copy left here would be adopted by no
package and would outlive every install (see
[Part III](intro.md#what-the-bootstrap-leaves-behind)).

The step then removes the source and touches `build/mark/bootstrap/readline`. That file is the
step's mark, which its guard reads to skip a step that has already run (see
[Marks and KDOS_REPLAY](intro.md#marks-and-kdos_replay)).

## Built again later

This step installs the libraries by hand, outside any package. Later phases build readline again
from its port, and that build differs from this one.

`20_selfhost` installs the [readline](#port-readline) port as a dependency of gawk, and the package
adopts both libraries and the headers. `30_foundation` names it again so a changed recipe is rebuilt
there.

The port build differs from this step in four ways:

- It applies the upstream patch series in order before configuring.
- It reaches the same link to ncurses through configure instead of `make`, with `--with-curses`,
  `--with-shared-termcap-library` and `bash_cv_termcap_lib=libncursesw`.
- It overrides `SHLIB_XLDFLAGS` with the soname alone. The soname is the name a shared library
  records for itself, and programs linked against the library ask for it by that name when they
  start. readline's default for Linux, which the bootstrap build keeps, also passes
  `-Wl,-rpath,$(libdir)`, so the bootstrap libraries carry a run-time search path naming
  `/usr/lib`. A run-time search path is a directory list stored in a program or library, which
  the loader searches for the shared libraries that file needs. `RPATH` and `RUNPATH` are the two
  names under which a library can record such a path, and the port fails its build if `readelf`
  finds either in `libreadline.so`.
- It passes `--disable-install-examples`.

## See also

- [Sed](068-sed.md), the step before this one, and [Bash](080-bash.md), the step after it
- [The readline port](#port-readline): its version, source and contents
- [What a build verifies](../../kdos/03-architecture/packaging.md#what-a-build-verifies): the checks
  every package passes, which these hand-installed libraries never meet

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 23.* Previous: [22. Sed](068-sed.md) · [Contents](../README.md) · Next: [24. Bash](080-bash.md)
