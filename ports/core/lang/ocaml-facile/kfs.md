## About
[FaCiLe]{.idx} is an OCaml library that finds values that satisfy a set of constraints.
[kalzium](#port-kalzium) balances chemical equations with it.

## Patches
- `ocaml5-stdlib.patch` — Uses `Stdlib` in place of `Pervasives`, which OCaml 5 does not have.

## Notes
- **Build with the makefile in `lib/`.** The release's `jbuild` files are for an old dune, which is not a
  port.
- **Install in `$(ocamlc -where)/facile`**, where kalzium looks for it.
