## About

KFind searches the filesystem for files. You can search by name with wildcards, by type, by
modification date, by size, by owner and by the text inside the files. The text search includes
the text inside archives and documents that KFileMetaData can read. Results open, move, copy and
delete like any file view. Dolphin's Tools menu starts KFind on the folder being shown.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream looks for it as optional. Once it is required, a missing one stops
  the configure instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

`find_package(Qt6Core5Compat REQUIRED)` in upstream's CMake makes
[qt6-qt5compat](#port-qt6-qt5compat) a requirement of the configure, so it is in `depends`. The
content search decodes text through its `QTextCodec`, the class that converts between text
encodings.
