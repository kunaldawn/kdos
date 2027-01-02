## About
A terminal text editor with a desktop editor's keys: `Ctrl-S` saves, `Ctrl-C` and `Ctrl-V` copy and
paste, and the mouse selects.

## Flags
- `VERSION=$version`, `HASH=` — The makefile asks git for both, and without a checkout the program
  would say its version is `0.0.0-unknown`.

## Notes
The makefile passes `-s -w` itself. Go uses the bundle's `vendor/` without `-mod=vendor`.
