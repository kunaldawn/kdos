## About

DCMTK reads, writes, converts and sends DICOM, the format of medical images. The port installs its
command-line tools, and the libraries for other programs.

## Flags

- `-DDCMTK_ENABLE_LFS=lfs` — Use the plain `off_t` calls. Left to itself, DCMTK takes the `*64`
  names, which musl has only as aliases.
- `-DDCMTK_ENABLE_CHARSET_CONVERSION=oficonv`, `-DDCMTK_WITH_ICONV=OFF` — Convert character sets
  with the built-in module, as upstream advises.
- `-DDCMTK_ENABLE_PRIVATE_TAGS=ON` — Include the vendors' private tags.
- `-DDCMTK_WITH_WRAP=OFF` — libwrap is not a port.

## Notes

A `-DDCMTK_WITH_*=ON` only asks. When the library is missing, DCMTK prints a warning and builds
without the feature, so each must be in `depends`.
