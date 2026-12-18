## About

Kontrast checks whether a text colour and a background colour are far enough apart to read. It
shows the WCAG contrast ratio of a pair, suggests random accessible pairs, and keeps favourites.
WCAG is the Web Content Accessibility Guidelines, the W3C's standard for making web content
accessible.

It is a Kirigami application; Kirigami is KDE's toolkit for interfaces written in QML. The
favourites live in an SQLite database written through [futuresql](#port-futuresql), an
asynchronous layer over Qt SQL's SQLite driver, with [qcoro](#port-qcoro) for its coroutines. The
configure, the step that checks what is installed before anything is compiled, requires both.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The handbook is built through [kdoctools](#port-kdoctools), which upstream, the Kontrast project
itself, requires on every platform but Android.

The QML, the code the interface is written in, imports `org.kde.config`.
[kconfig](#port-kconfig) provides that module and the configure does not check for it, so it is
named in `depends`.
