## About
ShellCheck finds the mistakes in `sh` and `bash` scripts that the shell accepts: an unquoted expansion,
a `cd` whose failure nothing checks, a variable lost in a subshell.

## Flags
- `--enable-split-sections` — Lets the linker leave out the library functions the program does not use.
- `--out-no-smarty` — Otherwise [lowdown](#port-lowdown) turns the `--` of each option in the manual page into a
  dash.

## Notes
Make a new vendor bundle with each bump, and with a new [ghc](#port-ghc) or
[cabal-install](#port-cabal-install). It holds the package versions that cabal chose for them; see
[The Haskell bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-haskell-bundle).
