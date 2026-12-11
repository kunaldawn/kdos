## About

KHealthCertificate is a library that decodes and verifies digital health certificates. It
handles the EU Digital COVID Certificate, SMART Health Cards, the Dutch CoronaCheck format,
India's DIVOC and ICAO visible digital seals.

The library reads the certificate out of its barcode payload and checks the issuer's signature
against the public keys it carries. It offers the result to C++ programs and, through the QML
module `org.kde.khealthcertificate`, to QML, Qt's language for describing user interfaces. KDE
Itinerary uses it to keep such certificates beside a trip's tickets.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Signatures are checked with [openssl](#port-openssl), and the EU certificate's payload is
inflated (decompressed) with [zlib](#port-zlib). The configure requires both.

Verification uses only the issuer keys built into the library, so it reaches no network.
