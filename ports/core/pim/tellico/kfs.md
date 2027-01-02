## About

Tellico catalogues collections, such as books, films, music, coins and wine, and fills in entries from
online sources. Some sources need a key, entered in Tellico's settings.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Btparse=ON`, `-D CMAKE_DISABLE_FIND_PACKAGE_Csv=ON` — Keep to the
  copies in the source; neither library is a port.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Yaz=ON` — No search of library catalogues over Z39.50; YAZ is not a
  port.

## Notes

**Internet Search and the source settings still contact web sites when opened**, each source's own, for
its icon.
