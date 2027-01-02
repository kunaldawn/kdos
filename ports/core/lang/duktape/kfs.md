## About
Duktape is a small JavaScript engine. [polkit](#port-polkit) runs its rules in it, so the rules that
decide who may do what on KDOS are Duktape programs. `duk` runs a script from the terminal.

## Flags
- `-Wl,-soname,libduktape.so.207` — Upstream's own numbering: the major version times 100, plus the minor.

## Notes
- **Change the soname by hand with the version.** 2.8 would be `libduktape.so.208`, and polkit must be
  rebuilt with it.
- **`duk` is for the tests.** `testing/selftest.sh` checks the shipped polkit rules with it.
