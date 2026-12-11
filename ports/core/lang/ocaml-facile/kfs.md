## About
[FaCiLe]{.idx} is a constraint programming library for the OCaml language. A program describes
a problem to it as finite-domain variables, constraints over them and search goals, and the
library searches for values that satisfy the constraints.

KDOS carries it for one consumer, [kalzium](#port-kalzium), whose chemical equation balancer is
written in OCaml against it. kalzium's build requires it
(`CMAKE_REQUIRE_FIND_PACKAGE_Libfacile=ON`).

## Patches
- `ocaml5-stdlib.patch` — Replaces every use of the `Pervasives` module in five of the library's sources (`fcl_cstr.ml`, `fcl_fdArray.ml`, `fcl_misc.ml`, `fcl_nonlinear.ml`, `fcl_sorting.ml`) with `Stdlib`, the same module under the name OCaml 5 keeps. OCaml 5 has no `Pervasives`, so the library does not compile against the [ocaml](#port-ocaml) port without it.

## Notes
The release describes its build for dune, a build system for OCaml, in `jbuild` files. Current
dune does not read that format, and the tree has no dune port. The recipe builds the library with
the plain `Makefile` in `lib/` instead, which compiles the same modules.
`make -C lib facile.cma facile.cmxa` builds the bytecode and native libraries. It leaves out the
`facile` toplevel, an interactive OCaml interpreter with the library linked in, which that
makefile's default target also makes.

The files go where kalzium's `FindLibfacile.cmake` looks: `facile.a` and `facile.cmi` under
`$(ocamlc -where)/facile`, that is `/usr/lib/ocaml/facile`. `build.sh` also writes a `META` file
there, naming the bytecode and native archives. `META` is the file findlib, a library manager for
OCaml, reads to learn what a library provides.
