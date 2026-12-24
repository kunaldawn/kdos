## About

KColorChooser is a stand-alone colour dialog, a small window for choosing a colour. It has a
palette, a hue and saturation field, numeric entry in RGB, HSV and HTML notation, an alpha
channel (transparency), and a picker that takes a colour from anywhere on the screen.

It starts with the colour on the clipboard when there is one, and takes a starting colour with
`--color`. With `--print` it writes the chosen colour to standard output, so a script can ask a
person for a colour.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The dialog is Qt's own `QColorDialog`. On Wayland its screen picker asks the desktop portal for
the colour under the pointer, with the `PickColor` call of `org.freedesktop.portal.Screenshot`.
A desktop portal is a session service that applications ask for things outside their own windows.
The picker therefore answers only in a session that runs xdg-desktop-portal-kde. The rest of the
dialog works without it.
