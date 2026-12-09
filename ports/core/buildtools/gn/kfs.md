## About
[GN]{.idx} is Chromium's meta-build system: it reads `BUILD.gn` files and writes the ninja
files that [ninja](#port-ninja) runs. [chromium](#port-chromium) and [pdfium](#port-pdfium)
configure with it.

## Notes
GN publishes no release tarballs. The source is a snapshot of `gn.googlesource.com/gn` at
`_commit`, packed as `gn/`, and the version is that commit's position, the count `git describe`
gives. `--no-last-commit-position` builds without git, so `gn --version` prints `0 (UNKNOWN)`. `_commit` is the `gn_version` revision in [chromium](#port-chromium)'s `DEPS`:
Chromium's `.gn` uses the GN features of that revision and an older GN refuses it.
