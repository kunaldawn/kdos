## About
[GHC]{.idx} compiles Haskell. It builds [cabal-install](#port-cabal-install), [pandoc](#port-pandoc) and
[shellcheck](#port-shellcheck). It is written in Haskell, so the build starts from a
[bootstrap seed]{.idx}, upstream's own GHC, and ships only what its second stage made.

## Flags
- `--prefix="$SRC_ROOT/seed"` — Installs the seed in the work tree, never in the system.
- `--build=x86_64-unknown-linux` — The same name is in the directory that the later `cd` enters; change both.
- `--with-system-libffi` — The [libffi](#port-libffi) port.
- `--disable-ld-override` — Otherwise GHC links everything with `lld`, when that is installed.
- `--disable-numa` — Otherwise a rebuild finds numactl, and the package needs a library that it does not declare.
- `CONF_GCC_LINKER_OPTS_STAGE2="-Wl,-z,now"` — The tree's link flag, for GHC and for every program it builds later.
- `--flavour=release+no_profiled_libs` — No library here can be used for profiling.
- `--docs=no-haddocks` — With the two after it, only the manual page is built.

## Notes
- **The series follows cabal-install.** That port needs a plan for one exact GHC. Before a bump, look for
  `bootstrap/linux-<version>.json` in its source; without it no Haskell port builds.
- **A new seed needs its plan too**, `hadrian/bootstrap/plan-bootstrap-<seed>.json` in GHC's source, and a new
  vendor bundle.
- **Both `configure` runs need the same linker flags.** The second writes the `settings` file that is
  installed.
- **`rmdir` fails on purpose** when something was installed in `/usr/share/doc/ghc-<version>`.
