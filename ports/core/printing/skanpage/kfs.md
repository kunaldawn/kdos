## About

Skanpage is a program for scanning documents. It takes a document from paper to a saved file:

- it drives a scanner through SANE, the scanner access layer, by way of
  [ksanecore](#port-ksanecore);
- it collects the pages, and lets them be reordered, rotated and cropped with
  [kquickimageeditor](#port-kquickimageeditor);
- it recognises their text with [tesseract](#port-tesseract) over [leptonica](#port-leptonica);
- it saves them as images or as a multi-page PDF with a text layer, which can be shared through
  [purpose](#port-purpose).

It is a Kirigami application; Kirigami is KDE Frameworks' QtQuick toolkit for applications.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Skanpage shows the saved PDF with Qt PDF. Qt PDF is part of
[qt6-qtwebengine](#port-qt6-qtwebengine) and upstream requires it, which is why that port is in
`depends`.

The configure step works out the release branch Skanpage belongs to, 26.07 for any 26.08
release, and requires [ksanecore](#port-ksanecore) at that version or newer. So the two ports
move together.

Text recognition runs in the languages whose tessdata files, tesseract's trained language data,
are installed. In this tree that is English alone ([tessdata-eng](#port-tessdata-eng)).
