## About
muon is Meson in C99, with Ninja built in. It builds from a C compiler alone, before any
`pkg-config` exists, so KDOS builds [pkgconf](#port-pkgconf) with it, and nothing else.

## Flags
- `-Dlibcurl=disabled`, `-Dlibarchive=disabled`, `-Dlibpkgconf=disabled`, `-Dmeson-docs=disabled` —
  What they need is built later. Under `auto`, a rebuild would differ.
- `-Dtracy=disabled` — Tracy is not a port.
- `-Dmeson-tests=disabled` — Skip the Meson project's test cases.

## Notes
[scdoc](#port-scdoc) is needed for `meson.build(5)`.
