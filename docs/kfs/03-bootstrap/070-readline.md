# Readline

Readline is the library that edits the command line and keeps its history. It is built here for
[bash](080-bash.md), which links this copy and not the one in its own source.

**Source:** the [readline](#port-readline) port, without its patches\
**Approximate build time:** 0.1 SBU

## Installation of readline

<!-- kfs:include script/phases/10_bootstrap/070_readline.sh lines=24-39 pin=e48860606062 -->

`extract_port_source` unpacks the main archive only. The upstream patches the port carries are not
applied here.

### The meaning of the options

`--disable-static`
: Install the shared libraries only.

`SHLIB_LIBS="-lncursesw"`
: Link `libreadline.so` against ncurses. Without it, every program that uses readline would have to
  link ncurses itself. It goes on the `make` line, where it overrides what configure chose.

The [other switches](intro.md#the-shape-of-a-step) are the ones every step shares.

### Removing the HTML manuals

kpkg removes HTML manuals from every package (see
[Size and language policy](../../kdos/05-developer/writing-ports.md#size-and-language-policy)). The
readline package would never take these copies over, so the script deletes them.

## Contents of readline

**Installed libraries:** [`libreadline.so`]{.idx} and [`libhistory.so`]{.idx}

**Installed directory:** `/usr/include/readline`

## Built again later

`20_selfhost` builds the [readline](#port-readline) port, because gawk needs it, and its package takes
over these files. The port applies the upstream patches. It also removes the run-time search path that
readline puts into its libraries by default, and fails if `libreadline.so` still has one.

## See also

- [Ncurses](040-ncurses.md): the library this one links

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 23.* Previous: [22. Sed](068-sed.md) · [Contents](../README.md) · Next: [24. Bash](080-bash.md)
