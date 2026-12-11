## Notes
CFITSIO reads and writes FITS, the standard astronomical data format. Repology, a website that
tracks packages across distributions, matches two security advisories against 4.7.0, and both are
open in this build. Each is an out-of-bounds read on a crafted FITS file: the library reads memory
outside the data it was given.

- CVE-2026-111124 is in the dither unquantizing of `imcompress.c`. For a zero or negative
  `ZDITHER0` seed it reads before the random-number table. The CFITSIO project has no fix for it
  yet.
- CVE-2026-111125 is in the HCOMPRESS tile decoder, which reads past the compressed tile. The
  project fixed it after 4.7.0 by adding the input's size as a new argument to the exported
  `fits_hdecompress()` and `fits_hdecompress64()`. That changes the library's interface, the set
  of functions other programs call, so KDOS takes the fix with the release that carries it and
  not as a patch here.
