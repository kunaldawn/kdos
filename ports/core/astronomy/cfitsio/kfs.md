## Notes
Two advisories repology matches against 4.7.0 are open in this build, both out-of-bounds reads
on a crafted FITS file. CVE-2026-111124 is in the dither unquantizing of `imcompress.c`, which
reads before the random-number table for a zero or negative `ZDITHER0` seed; upstream has no fix
for it yet. CVE-2026-111125 is in the HCOMPRESS tile decoder, which reads past the compressed
tile; upstream fixed it after 4.7.0 by adding the input's size as a new argument to the exported
`fits_hdecompress()` and `fits_hdecompress64()`, which changes the library's interface, so it is
taken with the release that carries it and not as a patch here.
