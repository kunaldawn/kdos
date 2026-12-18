## About

GNU FriBidi works out the order in which to display text that mixes right-to-left scripts, such as
Arabic and Hebrew, with left-to-right ones. The rules it follows are the Unicode Bidirectional
Algorithm. The port installs the library `libfribidi` and the `fribidi` command, which reorders
text given on its input.

In KDOS the software that lays out text links it:

- [pango](#port-pango), and through it GTK;
- [libass](#port-libass)'s subtitle rendering in [ffmpeg](#port-ffmpeg) and the media players;
- [libraqm](#port-libraqm) and the programs that name it directly.

The build is meson's canonical shape: set up, compile, install. `-Dtests=false` leaves out the
test suite. Upstream's `docs` option, on by default, installs a section 3 manual page for each
library function.
