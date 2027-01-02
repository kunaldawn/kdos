## About
GNU awk, the only `awk` on KDOS. Configure scripts call it without naming it, and the GCC build of
`20_selfhost` needs it, so that phase already builds it as a package.

## Flags
- `--with-mpfr`, `--with-readline` — For `gawk -M` and for line editing in `gawk -D`. Both are the
  default, and configure skips a missing library without stopping, so keep both in `depends`.

## Notes
The build runs in `20_selfhost` and again in `30_foundation`. Switch off or name each optional
library, or the two packages differ.
