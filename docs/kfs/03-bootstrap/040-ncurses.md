# Ncurses

Ncurses is the library that programs draw on a text terminal with. [Readline](070-readline.md) and
[bash](080-bash.md) link it later in the bootstrap.

**Source:** the [ncurses](#port-ncurses) port\
**Installs into:** `build/fs/usr`, and `tic` into `build/cross/bin`\
**Approximate build time:** 1.0 SBU

## A tic for the container

Installing ncurses runs `tic`, which compiles the terminal descriptions. The `tic` built for KDOS is
not made to run in the container, and a `tic` of another version may write a different format. So first
build one for the container, from the same source:

<!-- kfs:include script/phases/10_bootstrap/040_ncurses.sh lines=24-32 pin=c0b98a87c643 -->

`build/cross/bin` is first on `PATH`, so the second build finds it.

## Installation of ncurses

<!-- kfs:include script/phases/10_bootstrap/040_ncurses.sh lines=34-50 pin=81b17a06dbbe -->

### The meaning of the configure options

`--with-manpage-format=normal`
: Install the manual pages uncompressed. Configure would otherwise do as the container's own pages do.

`--with-shared`, `--without-normal`, `--with-cxx-shared`
: Build shared libraries and no static ones.

`--without-debug`, `--without-ada`
: Build no debugging libraries and no Ada binding.

`--enable-widec`
: Build the library that handles UTF-8. Its files have a `w` in their names, and this step makes no
  `libncurses.so` without it.

`--disable-stripping`
: Do not run the container's `strip` on programs built for KDOS.

## Contents of ncurses

**Installed programs:** [`captoinfo`]{.idx}, [`clear`]{.idx}, [`infocmp`]{.idx},
[`infotocap`]{.idx}, [`ncursesw6-config`]{.idx}, [`reset`]{.idx}, [`tabs`]{.idx}, [`tic`]{.idx},
[`toe`]{.idx}, [`tput`]{.idx} and [`tset`]{.idx}

**Installed libraries:** [`libncursesw.so`]{.idx}, [`libformw.so`]{.idx}, [`libmenuw.so`]{.idx},
[`libpanelw.so`]{.idx} and [`libncurses++w.so`]{.idx}

**Installed directory:** `/usr/share/terminfo`, the terminal descriptions

## Built again later

The [ncurses](#port-ncurses) port is built in `20_selfhost`, where gawk needs it through readline. It
adds the static libraries and the `pkg-config` files. It also links the names without the `w`, such
as `libncurses.so` and `libcurses.so`, to the wide libraries, so that `-lncurses` works.

## See also

- [Part III](intro.md#the-shape-of-a-step): the switches every step shares

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 12.* Previous: [11. libstdc++](030-libstdcxx.md) · [Contents](../README.md) · Next: [13. Xz](050-xz.md)
