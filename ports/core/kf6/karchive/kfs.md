## About

KArchive is the KDE Frameworks library for reading and writing archives and compressed files. An
archive is one file that holds many others. The library handles tar, zip, 7z and ar archives, and
gzip, bzip2, xz and zstd streams, through one `QIODevice` interface, Qt's common way of reading
and writing data.

In KDOS, [kiconthemes](#port-kiconthemes), [kdoctools](#port-kdoctools),
[knewstuff](#port-knewstuff), [kio](#port-kio) and the archive-handling applications link it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the Qt translation catalogues under `poqm/`.
  Without the switch, `ecm_install_po_files_as_qm()` would compile them into `.qm` files, the
  format Qt loads translations from. The strings in the source are English, and the package-wide
  English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

Upstream's own options `WITH_BZIP2`, `WITH_LIBLZMA`, `WITH_OPENSSL` and `WITH_LIBZSTD` are on by
default. They make [bzip2](#port-bzip2), [xz](#port-xz), [openssl](#port-openssl) (for encrypted
7z archives) and [zstd](#port-zstd) requirements of the configure step. [zlib](#port-zlib) is
required with no option. A missing one stops the configure step rather than leaving its format
out.
