## About
[VIGRA]{.idx} is a C++ library for image processing and analysis, most of it templates in headers:
filters, resampling, segmentation, morphology and colour conversion, with readers for common image
formats. [hugin](#port-hugin) and [enblend-enfuse](#port-enblend-enfuse) are built on it.

## Flags
- `-DWITH_HDF5=OFF` — Neither user of VIGRA reads HDF5 files with it.
- `-DWITH_VIGRANUMPY=OFF` — Leaves out the Python module, which no port imports.

## Notes
- **`BUILD_DOCS` stays on.** A packaging target depends on the documentation target, so configuring
  fails without it. Nothing is generated, because Doxygen is not looked for; `build.sh` deletes the
  finished copy the tarball carries.
