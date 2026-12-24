## About

flrig controls an amateur radio transceiver over its CAT interface, the radio's computer control
port. It sets frequency, mode, filters, power and PTT (the transmit switch) from a window built
on FLTK, a graphical toolkit. It also serves the rig over XML-RPC, a protocol that lets one
program call functions in another. That is how [fldigi](#port-fldigi) and the other W1HKJ
programs share one radio.

## Patches

- `no-error-h.patch` — Remove the `#include <error.h>` from `src/cmedia/cmedia.cxx` and `src/cmedia/tmate2.cxx`. The header is glibc's, and musl, the C library KDOS uses, has none. Neither file calls anything the header declares.

## Notes

Upstream's icon is an XPM, which the panel does not read, and its desktop entry carries no
window class. `build.sh` converts the XPM to a hicolor PNG at its own size with ImageMagick and
replaces the entry. FLTK takes the Wayland app id from the main window's X class, which for
flrig is `Flrig`, so that is the entry's `StartupWMClass`, the key the desktop uses to match a
window to its entry.
