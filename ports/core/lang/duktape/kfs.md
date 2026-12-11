## About

Duktape is a small JavaScript engine, a library that runs JavaScript code, meant to be compiled
into another program. KDOS builds it for [polkit](#port-polkit). polkitd runs every `.rules`
file under `/etc/polkit-1/rules.d` and `/usr/share/polkit-1/rules.d` in it, so the rules that
decide who may ask a KDOS daemon for what are Duktape programs.

The port installs two things:

- the shared library `libduktape`, with its headers and a `duktape.pc`, the file that tells
  pkg-config how to compile and link against it;
- `duk`, Duktape's own command-line interpreter, which runs a script file the way polkitd's
  engine does.

Upstream ships no build system for either. The tarball is the amalgamated source, which is the
whole engine in one file, `src/duktape.c`, and an example makefile for the interpreter. The
recipe compiles the library with one `cc` command.

## Flags

- `-Wl,-soname,libduktape.so.207` — Sets the library's soname, the name a program records for a
  shared library when it is linked and looks for when it starts. The value is the one Duktape's
  own `Makefile.sharedlibrary` gives version 2.7.0: a hundred times the major version plus the
  minor, `207`. `libpolkit` records it, and a different spelling would be a library polkitd
  cannot find.
- `make -f Makefile.cmdline` — Builds `duk` with upstream's makefile for it. That makefile
  compiles `duktape.c` into the program rather than linking `libduktape`, and adds `print()`
  and `alert()`, the `console` object, `Duktape.Logger` and Duktape 1 module loading. `CFLAGS`
  and `LDFLAGS` are passed in and come first on its compile line, so its own `-Os` and warning
  options win where the two disagree.

## Notes

`duk` is the engine of the polkit block in `testing/selftest.sh`. That block evaluates the
shipped `50-kdos.rules` between a stub of polkit's object and the table of answers the security
model gives. Run with `node` instead, the block proves the answers, but it does not prove that
Duktape's ES5 parser accepts the file, and that is the parser polkitd uses. The development image
carries this package for that reason; see
[Testing](../../../../docs/kdos/05-developer/testing.md#the-machine-where-nothing-is-skipped).

The soname is written by hand, so it has to follow a version bump: 2.8 would be
`libduktape.so.208`, and [polkit](#port-polkit) would have to be rebuilt against it.
