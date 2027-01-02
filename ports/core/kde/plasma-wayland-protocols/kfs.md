## About

Plasma Wayland Protocols holds the XML descriptions of the protocols KWin and Plasma's programs add to
Wayland.

## Notes

It has its own version and download directory and is not part of the Plasma release, but each KWin
release asks for a minimum version.

`BUILD_TESTING=OFF` is needed here: with the tests the configure requires Wayland's client library.

[qt6-qtbase](#port-qt6-qtbase) stays in `depends`, although nothing is compiled, because the configure
asks Qt for its directories.
