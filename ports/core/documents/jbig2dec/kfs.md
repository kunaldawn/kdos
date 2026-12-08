## About
jbig2dec decodes JBIG2, the bilevel (two-colour) image codec that scanned pages use inside PDF
files. In KDOS its library is linked by [ghostscript](#port-ghostscript) and
[mupdf](#port-mupdf). The `jbig2dec` program decodes a stand-alone JBIG2 file.

## Patches
`cli-allocator-init.patch` is upstream's commit ee53a7e. Upstream made it after 0.20 and has not
released a version that contains it. The patch initialises the allocator of the `jbig2dec`
command-line program. Without it, the program uses the allocator uninitialised on one error path
and crashes in `jbig2_error()`. That crash is CVE-2023-46361, the one advisory repology matches
against 0.20. The library never takes that path.
