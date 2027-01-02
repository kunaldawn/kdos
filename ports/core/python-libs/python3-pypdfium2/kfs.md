## Notes

The ctypes bindings are generated from `/usr/include/pdfium` by pypdfium2's own ctypesgen fork,
which the sdist carries under `deps/ctypesgen`. Without `PDFIUM_HEADERS` setup falls back to
bindings for another pdfium release, and without `GIVEN_FULLVER` it lists Chromium's tags over the
network.
