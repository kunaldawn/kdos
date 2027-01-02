## About
[kBuild]{.idx} is the makefile framework of VirtualBox: `kmk`, a changed GNU make 4.2.1, its helper
programs and the units in `/usr/share/kBuild`. Only
[virtualbox-guest-additions](#port-virtualbox-guest-additions) needs it, and the image does not
carry it.

## Flags
- `AUTORECONF=true` — Do not regenerate sed's `configure`, which would need gettext's `autopoint`.
  `build.sh` runs `autoreconf` for `kmk`, which ships none.
- `KASH_USE_PREGENERATED_CODE=1` — Use upstream's generated parser. bison 3.8 writes one that does
  not compile here.

## Notes
Upstream publishes no tarball. The source is Alpine Linux's export of the Subversion revision in
`_svnrev`, the last part of the version.

`build.sh` writes that revision to `SvnInfo.kmk`. Without the file `kmk` reports revision 0, and
VirtualBox stops with "You must update kBuild!".

`build.sh` unsets `GNUMAKEFLAGS`. `kmk` does not know a FIFO jobserver and stops with "invalid
--jobserver-auth string".

The empty `texinfo.tex` is for `autoreconf`, because [automake](#port-automake) installs none.

kBuild compiles with its own flags, `-O3 -g`, so `build.sh` strips the programs. The package lint
warns that they lack `-z now`.

`bld_signames` is a build tool, so it is removed.
