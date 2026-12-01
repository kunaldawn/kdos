## About
jbig2dec decodes JBIG2, the bilevel image codec scanned pages use inside PDF files. Its library
is linked by [ghostscript](#port-ghostscript) and [mupdf](#port-mupdf), and the `jbig2dec`
program decodes a stand-alone JBIG2 file.

## Patches
`cli-allocator-init.patch` is upstream's commit ee53a7e, made after 0.20, which upstream has not
released. It initialises the allocator of the `jbig2dec` command-line program, which used it
uninitialised on one error path and crashed in `jbig2_error()`: CVE-2023-46361, the one advisory
repology matches against 0.20. The library never took that path.
