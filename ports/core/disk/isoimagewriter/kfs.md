## About
ISO Image Writer writes an image to a USB stick, and checks the signature of a distribution it knows. It
opens disk images by default on KDOS.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_QGpgmeQt6=ON` — Without both, every
  image is written with no signature check and the build does not say so.

## Notes
- **`live-medium.patch` needs a udev rule.** It hides a drive that udisks marks as ignored, and
  `fs/etc/udev/rules.d/70-kdos-live-medium.rules` marks the stick the live session runs from. Without
  both, that stick is offered as a target.
- **A KDOS image is not one it knows**, so it says "Could not find the key to verify the ISO image".
  `kdos verify` checks one.
- **Writing needs polkit's consent.** `fs/etc/polkit-1/rules.d/50-kdos.rules` grants
  `org.freedesktop.udisks2.open-device` to `wheel`; others give an administrator's password.
