## About
[GN]{.idx} writes ninja files from `BUILD.gn`. [chromium](#port-chromium) and [pdfium](#port-pdfium)
configure with it.

## Notes
GN has no release tarballs. The source is a snapshot of `gn.googlesource.com/gn` at `_commit`,
packed as `gn/`, and the version is the count that `git describe` gives there.

Take `_commit` from `gn_version` in Chromium's `DEPS`: an older GN refuses its `.gn`.

`gn --version` prints `0 (UNKNOWN)`, because the build has no git.
