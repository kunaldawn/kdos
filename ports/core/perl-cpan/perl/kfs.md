## About

Perl 5: the interpreter, its core modules and its documentation tools. automake, OpenSSL's
`Configure` and `pod2man` run on it, so `30_foundation` installs it among its
[first ports](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run). Where modules go is in
[Python, Perl, Haskell, Node and OCaml modules](../../../../docs/kdos/05-developer/writing-ports.md#python-perl-haskell-node-and-ocaml-modules).

## Flags

- `BUILD_ZLIB` — with `BUILD_BZIP2`, link the system's libraries and not the bundled copies.
- `-Dman3ext=3pm` — keep module pages apart from C library pages.
- `-Doptimize="$CFLAGS"` — `Configure` ignores the environment's flags; every C module built later
  reuses these.
- `-Duseshrplib` — a shared `libperl.so`, for programs that embed Perl.
- `-Dloclibpth=' '` — with the two after it, keep `/usr/local` and `/opt` out of the recorded flags.
- `-Ui_db` — `DB_File` is the [perl-db-file](#port-perl-db-file) port.

## Patches

- `liblist-default-dirs.patch` — Keeps `/lib` and `/usr/lib` out of the run path that MakeMaker gives each compiled module, which the package lint warns about.

## Notes

- Changing `-Dusethreads` changes the ABI: rebuild every `perl-*` port with C code.
- `config.over` fixes the host name, kernel version and time that `Configure` records. Without it,
  two builds differ.
- [gdbm](#port-gdbm) must stay in `depends`. Without its headers the GDBM, NDBM and ODBM modules are
  left out silently.
- Every `perl-*` recipe deletes `perllocal.pod`. Each package would carry it at the same path, and
  kpkg refuses a file that two packages own.
