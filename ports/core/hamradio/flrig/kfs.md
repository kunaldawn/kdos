## About
flrig controls an amateur radio from the computer: frequency, mode, filters, power and the transmit
switch. [fldigi](#port-fldigi) and its companions share the radio through it.

## Patches
- `no-error-h.patch` — Drops `<error.h>`, which musl lacks and nothing in the files uses.

## Notes
Upstream's entry has no window class and an XPM icon, so the recipe writes its own. The Wayland app id is
`Flrig`, with a capital.
