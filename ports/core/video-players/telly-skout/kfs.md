## About

Telly Skout is a TV guide. Its built-in source has German channels only; for others, give it an
XMLTV file or address.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Crash=ON` — Without [kcrash](#port-kcrash) the crash handler is
  left out, and configure does not stop.

## Notes

configure does not stop for [kirigami](#port-kirigami) and
[qqc2-desktop-style](#port-qqc2-desktop-style), but the window needs both, so keep them in
`depends`.
