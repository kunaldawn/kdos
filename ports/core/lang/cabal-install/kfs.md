## About
cabal-install provides `cabal`, the command that builds and installs packages written in the
Haskell programming language. Given a package, it solves which versions of its dependencies to
use, then builds and installs them. In KDOS it is the build tool of the Haskell ports that come
after it, [pandoc](#port-pandoc) and [shellcheck](#port-shellcheck). Their recipes run it as
`cabal v2-install` against a local repository made from their vendor bundles (see
[The Haskell bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-haskell-bundle)). A
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle) is an archive of a
port's language dependencies, made in advance so that the build needs no network.

cabal-install is itself a Haskell program, and it depends on packages from Hackage, the Haskell
package archive. Until it is built there is no `cabal` to build it with. The recipe therefore
uses upstream's `bootstrap/bootstrap.py`. That script builds each dependency, and then
cabal-install, with each package's `Setup.hs` and the installed [ghc](#port-ghc) alone.

The dependencies are this port's vendor bundle, the second `sha256 =` line of the recipe. The
recipe lays them out in `_build/tarballs`, where the script looks for a prefetched set:
`<pkg>-<ver>.tar.gz` and the revised `<pkg>.cabal` beside it. The script checks every file
against the plan's hashes before it builds anything, and downloads only a file that is not
there. The [chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot) the build runs in has
no network, so a missing file stops the build as an altered one does.

## Flags
- `-w` — The GHC that `bootstrap.py` compiles with. The recipe gives it the system's
  `/usr/bin/ghc`.
- `-d` — The bootstrap plan, a file that lists every package to build, in order, with its
  version, its revision and its hashes. The list is solved against one exact GHC release. The
  recipe passes `bootstrap/linux-<ghc>.json` from the cabal source, chosen by its `hsplan`
  helper.
- `--no-archive` — Leaves the built `cabal` in `_build/bin` instead of packing it into a
  distribution archive. The recipe installs it from there.

## Notes
The plan is solved against one exact GHC. Some packages in the plan are marked as coming with
GHC. `bootstrap.py` takes each of those from the installed compiler's package database, at
exactly the version the plan names, and stops when GHC has another version. The recipe's `_ghc`
helper, which picks the plan, therefore moves with the [ghc](#port-ghc) port. A GHC bump with no
matching `bootstrap/linux-<version>.json` in the cabal source cannot build this port. With a
bump, the vendor bundle is generated again from the new plan.

The manual page is not in the source. The built program generates it itself, with
`cabal man --raw`, during the install. The bash completion file comes from the source tree.
