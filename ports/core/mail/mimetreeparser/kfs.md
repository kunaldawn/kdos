## About

mimetreeparser is a library for reading mail. It parses a message into its tree of MIME parts,
the nested pieces (text, attachments) a mail is made of. It decrypts and verifies the OpenPGP and
S/MIME parts through [libkleo](#port-libkleo) and [gpgmepp](#port-gpgmepp), and renders the
result.

It builds three libraries:

- the core parser;
- a widgets viewer, which [kleopatra](#port-kleopatra) shows mail files in;
- the QML module `org.kde.pim.mimetreeparser`, the mail view of Merkuro Mail.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. The image
  is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D USE_UNITY_CMAKE_SUPPORT=OFF` — Compiles each source file on its own instead of in CMake
  unity batches, where several source files are compiled together as one. This is upstream's
  default; the recipe names it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Quick=ON` — Makes Qt Quick, from
  [qt6-qtdeclarative](#port-qt6-qtdeclarative), a requirement, because the QML module needs it.
  Upstream builds the module only when Qt Quick is found. With it, [kio](#port-kio) and
  [kservice](#port-kservice) are required too.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Widgets=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6WidgetsAddons=ON`
  — Make Qt Widgets and [kwidgetsaddons](#port-kwidgetsaddons) requirements, because the widgets
  viewer needs them. Upstream builds that viewer only when both are found, and Kleopatra requires
  it.

## Notes

The QML module's itinerary view loads [kirigami](#port-kirigami) and
[kirigami-addons](#port-kirigami-addons) when it runs. The configure step only lists them and
does not stop without them, which is why both are in `depends`.
