## About
cabal-install is `cabal`, which builds Haskell packages. [pandoc](#port-pandoc) and
[shellcheck](#port-shellcheck) are built with it. There is no `cabal` to build the first one with, so
upstream's `bootstrap.py` does it with [ghc](#port-ghc) alone.

## Flags
- `--no-archive` — Leaves the program in `_build/bin`, where the recipe takes it.

## Notes
- **Bump `_ghc` with [ghc](#port-ghc).** It picks the plan, `bootstrap/linux-<ghc>.json`, which is made for
  one exact GHC. Where cabal's source has no plan for a GHC, this port does not build with it.
- **Make the vendor bundle again** whenever the plan changes. The script checks each file's hash, and a
  missing one stops the build; see
  [The Haskell bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-haskell-bundle).
