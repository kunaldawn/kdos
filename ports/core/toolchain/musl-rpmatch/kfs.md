## About

`rpmatch(3)` is a C function that decides whether a reply typed at a yes/no prompt means yes or
no. glibc has it. musl, the C library KDOS uses, does not.

This port is a small library, `librpmatch.so`, with the header `rpmatch.h`, that provides the one
function. It installs no pkg-config file and no manual page; the `rpmatch(3)` page comes from
`man-pages`.

`elfutils` is the only port that names it. Its recipe force-includes `rpmatch.h` into every
compile and adds `-lrpmatch` to the link. See that port's page for what that does with the
current elfutils source.

## Flags

- `autoreconf -fi` — generates the build system from `configure.ac` and `Makefile.am` before
  anything else runs. The source is GitHub's archive of a tag, which has no generated `configure`.
