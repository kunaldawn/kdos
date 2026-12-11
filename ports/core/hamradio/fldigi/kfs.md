## About

fldigi is a sound-card modem for amateur radio's digital modes. It turns typed text into audio
for the radio and decodes what the radio receives. The modes it handles include PSK31 and its
relatives, RTTY, Olivia, Contestia, MFSK, Thor, Hellschreiber, CW and many more. It also has a
logbook and a macro editor, and it controls the radio through [hamlib](#port-hamlib) or
[flrig](#port-flrig).

The package also builds flarq, a companion program that transfers files and messages with ARQ,
a scheme in which the receiver asks for damaged data to be sent again. Both are built on FLTK, a
graphical toolkit.

## Flags

- `--disable-oss` — Leave out the OSS audio back end, an older Linux sound interface. Audio goes
  through [portaudio](#port-portaudio) and PulseAudio. PipeWire, the sound server KDOS runs,
  answers PulseAudio programs.
- `--enable-tls` — Require compiler thread-local storage (`__thread`), variables of which each
  thread has its own copy, rather than probe for it. This TLS is not transport security.
- `--with-sndfile` — Require each of these libraries instead of autodetecting it, so a missing
  one fails the configure: [libsndfile](#port-libsndfile) for audio files, `--with-pulseaudio`
  for [libpulse](#port-libpulse), `--with-hamlib` for rig control, and `--with-flxmlrpc` for
  the [flxmlrpc](#port-flxmlrpc) port instead of the XML-RPC copy in the source.
- `--without-libmbedtls` — Build the copy of mbed TLS, a library for encrypted network
  connections, that is bundled in `src/` instead of linking the [mbedtls](#port-mbedtls) port.
  The network code is written against the 2.x API, which has `mbedtls/net.h` and
  `mbedtls/certs.h`. The port is the 3.x line, which has neither.
- `--without-asciidoc` — Build no manual through asciidoc.

## Patches

- `nullptr-def.patch` — Gentoo's patch: delete the block in `src/logbook/table.cxx` that defines `nullptr` as a macro for `NULL`, a fallback for compilers older than GCC 4.6. With the block gone, `nullptr` is the compiler's own keyword.
- `x11-hints-on-x11-only.patch` — In flarq, make the Xlib window-hint calls that set the icon's transparency mask only when `fl_x11_display()` reports an open X11 display. FLTK chooses Wayland or X11 when the program starts, and under Wayland there is no X11 display: `fl_display` is NULL.

## Notes

Upstream's icons are XPM and its desktop entries carry no window class, the name the desktop
uses to match a window to its entry. `build.sh` therefore converts both icons to PNGs in the
hicolor icon theme and replaces both entries with its own.

FLTK takes the Wayland app id from the window's X class, and fldigi and flarq both set it to the
package name, `fldigi`. For that reason flarq's entry also says `StartupWMClass=fldigi`: an
entry naming any other class would never match its own window.
