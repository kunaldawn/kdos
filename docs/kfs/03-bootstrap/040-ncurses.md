# Ncurses

ncurses is the library that programs use to draw on a text terminal. Terminals differ in how they
move the cursor, clear the screen or show colour, and ncurses looks up the right instructions for
each kind in a collection of terminal descriptions called the terminfo database.
[Readline](070-readline.md) and [Bash](080-bash.md) link ncurses later in the bootstrap, and so
does every full-screen program after them.

This step builds ncurses twice from one source. The first build makes a single helper program,
`tic`, that can run in the container, which is the build environment the steps run in. The second
build makes the library for KDOS. This page shows the commands of
`script/phases/10_bootstrap/040_ncurses.sh` and explains both halves.

**Source:** the archive of the [ncurses](#port-ncurses) port\
**Installs into:** `build/fs/usr`, and one program into `build/cross/bin`\
**Approximate build time:** 1.0 [SBU](../17-appendices/glossary.md#sbu)

## A tic for the container

<!-- kfs:include script/phases/10_bootstrap/040_ncurses.sh lines=24-32 pin=c0b98a87c643 -->

`tic` is the program that compiles terminal descriptions into the terminfo database. When the KDOS
build below is installed, it runs `tic` to write that database into `build/fs`. Two things stand in
the way:

- The `tic` that the KDOS build compiles is made for KDOS, so it cannot run in the container.
- A `tic` from another ncurses might write a database format that this ncurses does not read.

The first configure solves both. Configure is the script in the source that checks the system and
sets up the build. Here it is given no `--host`, so it builds for the container. Only two parts are
built: the generated headers (`make -C include`) and `tic` itself (`make -C progs tic`). There is
no library to install.

`tic` is then copied into `build/cross/bin`, the directory that `host.env` puts first on `PATH`.
The second build is a cross build: it is compiled in the container but its result runs on KDOS. A
cross build of ncurses looks for a `tic` it can run, and when the second configure does that, this
is the one it finds.

## Installation of ncurses

<!-- kfs:include script/phases/10_bootstrap/040_ncurses.sh lines=34-50 pin=81b17a06dbbe -->

The second configure sets up the build of the library for KDOS. `make DESTDIR=$SYSROOT install`
then compiles it and installs it into the KDOS tree in one command.

### The meaning of the configure options

`--host=$KDOS_TARGET`, `--build=$(../config.guess)`, `--prefix=/usr`
: Together these ask for a cross build for KDOS, installed under `/usr` (see
  [Part III](intro.md#the-shape-of-a-step)).

`--mandir=/usr/share/man`
: Put the manual pages in the same place as the rest of the system's pages.

`--with-manpage-format=normal`
: Install the manual pages uncompressed. Left to itself, configure guesses the format by looking at
  the pages the container already has.

`--with-shared`, `--without-normal`
: Build shared libraries, which programs load when they start, and no static ones, which would be
  copied into each program. Nothing in the bootstrap links ncurses statically.

`--with-cxx-shared`
: Build the C++ binding as a shared library too.

`--without-debug`
: Build no debugging variants of the libraries.

`--without-ada`
: Build no Ada binding, and do not look for an Ada compiler.

`--enable-widec`
: Build the wide-character library, which is the one that handles UTF-8 text. Its files carry a `w`
  in their names: `libncursesw.so`, `libformw.so`, `libmenuw.so`, `libpanelw.so`. This step makes
  no `libncurses.so` without the `w`, which is why readline is linked with `-lncursesw` in step
  070.

`--disable-stripping`
: Do not strip the programs during install. Stripping removes symbol and debugging information
  that a program does not need to run, which makes it smaller. Here the install would run the
  container's `strip` on programs compiled for KDOS.

## Contents of ncurses

**Installed programs:** [`clear`]{.idx}, [`infocmp`]{.idx}, [`tabs`]{.idx}, [`tic`]{.idx}, [`toe`]{.idx}, [`tput`]{.idx}, [`tset`]{.idx}, and the links
[`captoinfo`]{.idx}, [`infotocap`]{.idx} and [`reset`]{.idx}; [`ncursesw6-config`]{.idx}.

**Installed libraries:** [`libncursesw.so`]{.idx}, [`libformw.so`]{.idx}, [`libmenuw.so`]{.idx}, [`libpanelw.so`]{.idx} and
[`libncurses++w.so`]{.idx}.

**Installed directories:** the headers in `/usr/include`, and the terminfo database in
`/usr/share/terminfo`, with `/usr/lib/terminfo` a link to it.

The [ncurses](#port-ncurses) port's page describes each program.

## Built again later

The [ncurses](#port-ncurses) port is built in `20_selfhost`. That phase's list does not name it,
but it is pulled in as a dependency: `gawk` there depends on `readline`, which depends on
`ncurses`.

That later build is native, meaning it is compiled on the same system it will run on. So it needs
no `tic` of its own first. It also differs in these switches:

- It adds `--enable-pc-files` and `--with-pkg-config-libdir=/usr/lib/pkgconfig`, so the libraries
  come with `pkg-config` files. These are small files that tell another build how to compile and
  link against a library. It also adds `--disable-pkg-ldflags`, so those files carry no build-time
  linker flags.
- It leaves out `--without-normal`, so the static libraries are built too.
- It leaves out `--with-manpage-format=normal` and `--disable-stripping`. Those two guard against
  the container's pages and the container's `strip`.
- It leaves out `--without-ada`, which changes nothing where there is no Ada compiler: KDOS's GCC
  builds none.
- After the install it links the names without the `w` to the wide libraries: `libncurses.so`,
  `libform.so`, `libpanel.so`, `libmenu.so` and their `.pc` files. It also links `libcurses.so` to
  `libncurses.so`. A build that asks for `-lncurses` or `-lcurses` then gets the wide library.

## See also

- [Part III](intro.md): the bootstrap phase this step belongs to
- [Readline](070-readline.md): the first library built against this one
- [Bash](080-bash.md): the shell that links it

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 12.* Previous: [11. libstdc++](030-libstdcxx.md) · [Contents](../README.md) · Next: [13. Xz](050-xz.md)
