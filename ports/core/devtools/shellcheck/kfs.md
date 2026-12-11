## About

ShellCheck reads `sh` and `bash` scripts and reports what the shell would accept and then do
wrong. Examples:

- an unquoted expansion that splits on spaces;
- a `cd` whose failure nothing checks;
- a variable set in a subshell and lost;
- a construct a POSIX `sh` does not have.

Every `build.sh` in this tree is a bash script, and `testing/preflight.sh` checks its syntax with
`bash -n`. ShellCheck finds what parses and still goes wrong.

It is written in Haskell. The port builds it from Hackage's `ShellCheck` source (Hackage is the
Haskell package archive) with [ghc](#port-ghc), the Haskell compiler, and
[cabal-install](#port-cabal-install), its build tool, against a vendored set of Hackage packages.

## Flags

- `--enable-split-sections` — cabal builds each library with GHC's `-split-sections`, which puts
  every function in its own section of the object file. The Haskell libraries `shellcheck` links
  are linked statically into the one binary, and with split sections the linker can keep only the
  functions `shellcheck` uses from each of them. It makes the program smaller and the build a
  little slower; cabal's default is off.
- `--enable-executable-stripping` — cabal strips the program, removing symbols it does not need
  to run, as it copies it into `--installdir`. This is cabal's default as well; the recipe states
  it.
- `-Tman` — lowdown writes a man page instead of HTML, from upstream's `shellcheck.1.md`.
  Upstream's `manpage` script renders the page with pandoc; this port renders it with
  [lowdown](#port-lowdown).
- `--out-no-smarty` — Turns off lowdown's smart typography, which would turn the `--` in front of
  each long option into an en dash. Upstream's pandoc line turns the same typography off with
  `-f markdown-smart`.

## Notes

The vendor bundle is the archive of Hackage packages the build needs, downloaded ahead of time so
the build can run offline. Its contents come from `cabal freeze`, which `ports/fetch` runs in the
fetch container with the GHC and cabal versions this tree builds. The freeze is the file that
records the exact version of every package. It rides in the bundle, and `build.sh` puts it back
beside `ShellCheck.cabal` so the offline solve lands on exactly the packages that were
downloaded.

How the bundle is made and checked, and why the repository is configured under Hackage's name
with no `--offline`, is in
[The Haskell bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-haskell-bundle).
