## About

ksanecore is a library that lets Qt 6 programs drive a scanner. It works through SANE, the scanner
access layer that [sane-backends](#port-sane-backends) provides. With it a program can list the
scanners, read and set their options and run scans. It has no user interface of its own.

In KDOS, [libksane](#port-libksane) builds its scanner widget on it, and Skanpage uses it
directly.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. KDOS passes
  it because the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
