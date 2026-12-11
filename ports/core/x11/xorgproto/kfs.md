## About

xorgproto is the set of X Window System protocol headers: the C header files that describe the
core protocol and its extensions. It comes with a pkg-config file for each, which tells a build
where to find that header set. It installs no code.

Every X client library builds against it, [libxcb](#port-libxcb) and the `libX*` libraries among
them. So does [Xwayland](#port-xwayland), the one X server in KDOS (see
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)).

## Flags

- `--datadir=/usr/share` — Where the pkg-config files go. Upstream installs them under
  `datadir/pkgconfig`, as files that are the same on every architecture, so they land in
  `/usr/share/pkgconfig`, which pkgconf searches beside `/usr/lib/pkgconfig`. `/usr/share` is
  also meson's default for this prefix.

## Notes

meson's `legacy` option stays at its default, off. Upstream keeps the headers and pkg-config
files of the obsolete extensions only under that option, so they are not installed.
