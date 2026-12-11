## About

[DSDcc]{.idx} decodes digital voice radio, where speech is sent as data. It is a C++ library and
a command-line decoder, `dsdccx`, for the digital voice modes D-STAR, DMR, dPMR, NXDN and YSF.

It is built with [mbelib](#port-mbelib) for the AMBE and IMBE voice codecs, the methods these
modes use to compress speech. It links [serialdv](#port-serialdv) to drive an AMBE hardware
dongle.

## Notes

The source's only licence file is `debian/copyright`. It states the GPL-3.0-or-later terms, but
points at a Debian path for the full text. So that the package carries a complete text,
`build.sh` installs two files. One is `debian/copyright`, as `copyright`. The other, as
`GPL-3.0`, is the full GPL version 3 that serialdv, a dependency under the same licence, installs
in `/usr/share/licenses/serialdv/LICENSE`.

`build.sh` ends by checking that `/usr/bin/dsdccx` is executable, that `libdsdcc.pc` is in the
package and that `dsdccx` links libserialdv.
