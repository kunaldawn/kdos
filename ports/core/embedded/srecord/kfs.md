## About

SRecord converts, compares and describes firmware images: Intel HEX, Motorola S-record, TI-TXT, raw
binary and dozens more.

## Flags

- `-DHAVE_LIBGCRYPT=ON`, `-DHAVE_GCRY_MD_HD_T=ON` — make a missing [libgcrypt](#port-libgcrypt) stop the build; upstream leaves the digest filters out without a word.

## Notes

- `build.sh` builds the programs by name. The `all` target also makes PDF manuals, with groff and
  ps2pdf, which are not in `depends`.
- configure asks for [doxygen](#port-doxygen) although nothing here runs it.
- Upstream's manual pages include others with `.so`. The `srec_man` function copies the text in, so
  each installed page stands alone.
