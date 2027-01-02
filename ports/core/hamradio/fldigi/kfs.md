## About
fldigi sends and receives typed text over amateur radio through the sound card, in PSK31, RTTY, Olivia,
CW and many other modes. It controls the radio through [hamlib](#port-hamlib) or
[flrig](#port-flrig). The package also has flarq, which transfers files.

## Flags
- `--disable-oss` — No OSS sound; PipeWire answers the PulseAudio half.
- `--enable-tls` — Requires thread-local storage in the compiler. It is not encryption.
- `--with-sndfile` — This and the three after it stop configure when the library is missing.
- `--without-libmbedtls` — Builds the source's own copy. The code is written for version 2, and the
  [mbedtls](#port-mbedtls) port is version 3.
- `--without-asciidoc` — No manual.

## Patches
- `nullptr-def.patch` — Removes a macro that defines `nullptr` for old compilers.
- `x11-hints-on-x11-only.patch` — flarq sets its icon's mask only on X11. Under Wayland there is no X11 display, and
  the call would crash.

## Notes
Both programs have the Wayland app id `fldigi`. So flarq's entry says `StartupWMClass=fldigi` too;
another name would never match its window.
