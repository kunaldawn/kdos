## About

SRecord converts and edits the files that carry firmware images. Firmware is the program stored
inside a device, and it travels in formats such as Intel HEX, Motorola S-record, TI-TXT and raw
binary. SRecord reads those and several dozen others.

The package installs three programs:

- `srec_cat` reads an image in any of the formats and writes it in any format. On the way it can
  crop the data, fill gaps, move data to another offset, and add CRCs, checksums and message
  digests, which are values computed from the data so that a reader can detect a change.
- `srec_cmp` compares two images.
- `srec_info` describes one image.

These are the steps between a linker's output and what a programmer or bootloader accepts. A linker
joins compiled code into one program. A programmer here is the device that writes firmware into a
chip, and a bootloader is the small program on the device that starts the firmware.

## Flags

- `-DBUILD_SHARED_LIBS=ON` — Asks CMake to build libraries as shared ones, which are separate files
  that programs load when they start. It has no effect on this build: the one library,
  `lib_srecord`, is declared `STATIC` by upstream, is linked into the three programs, and is not
  installed.
- `-DHAVE_LIBGCRYPT=ON`, `-DHAVE_GCRY_MD_HD_T=ON` — Tell the source that
  [libgcrypt](#port-libgcrypt), a library of cryptographic functions, is present. `srecord/config.h`
  needs both before it compiles any of the libgcrypt digest filters (MD5, RIPEMD-160, the SHA family
  and Whirlpool). Upstream turns these on, with the SHA-224 and Whirlpool ones beside them, only
  when it finds `gcrypt.h`, and it has no switch that requires libgcrypt. Set outright, the two
  flags turn a missing libgcrypt into a compile error instead of an `srec_cat` without those
  filters.
- `make srec_cat srec_cmp srec_info srecord` — Builds the three programs by name instead of the
  `all` target. The `doc` directory is part of every build, and `all` includes its targets. Those
  targets run groff and ps2pdf to make HTML pages and PDF manuals, and neither groff nor Ghostscript
  is in this port's `depends`. `all` also holds the library's `doxygen` target, which runs Doxygen
  over its headers. The last name, `srecord`, matches no target: make takes it for the build tree's
  `srecord` directory and does nothing for it.

## Notes

Upstream's configure step requires Doxygen even though `build.sh` builds no API documentation,
which is why [doxygen](#port-doxygen) is in `depends`. The patch removes only the requirement for
graphviz's `dot`.

`build.sh` installs the manual pages itself, from `doc/man1` and `doc/man5`, not through the `doc`
targets.

Upstream's pages pull shared sections in with `.so` requests, each of which names another file of
the source to include at that point. The `srec_man` function in `build.sh` follows each `.so` and
writes the included text in its place, so every installed page stands alone.
