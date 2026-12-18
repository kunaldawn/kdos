## About

An [obstack]{.idx} is glibc's stack-shaped memory pool. A program allocates objects by growing the
top of the stack, and frees them by unwinding the stack to an earlier point, all at once. musl,
the C library KDOS uses, does not provide it.

musl-obstack fills that gap. It is a copy of the obstack functions and macros from GCC's
`libiberty`, built as `libobstack.so`. It comes with the header `obstack.h` and a
`musl-obstack.pc` file for pkg-config, the tool a build asks where a library is.

In KDOS it is there for `elfutils`, whose `eu-ar`, `eu-ranlib` and `eu-nm` link
`libobstack.so.1`. `dwarves` names it too.

## Flags

- `./bootstrap.sh` — generates the `configure` script. The source is GitHub's archive of a tag,
  which has no generated `configure`; upstream's script generates it with the autotools.
