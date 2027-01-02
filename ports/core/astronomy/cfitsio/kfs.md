## About
CFITSIO reads and writes FITS, the picture and table format of astronomy.

## Notes
- **Two open advisories**, both reads past a buffer on a crafted file: CVE-2026-111124 has no fix, and
  the fix of CVE-2026-111125 changes the signature of `fits_hdecompress()`. Take both with an upstream
  release, never as a patch.
- **`-D_GNU_SOURCE`**: `drvrnet.c` calls `gethostbyname()`, which musl hides without it, even with
  `--disable-curl`.
- **`F77=gfortran`** makes a missing Fortran compiler stop configure. Without it the library loses its
  Fortran API.
