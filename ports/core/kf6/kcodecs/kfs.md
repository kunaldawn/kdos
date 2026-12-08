## About

KCodecs is the KDE Frameworks library of string encodings. A program uses it to turn text or
data from one written form into another. It provides:

- base64, base45, quoted-printable, uuencode and RFC 2047 header encoding;
- an HTML entity table;
- e-mail address parsing (`KEmailAddress`);
- charset detection for text of unknown encoding.

In KDOS, [kcompletion](#port-kcompletion), [kconfigwidgets](#port-kconfigwidgets) and the mail
and contacts libraries link it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The Qt translation catalogues
  under `poqm/` hold the library's messages in other languages, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. The strings in the
  source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The entity table is a sorted array compiled into the library. The build therefore runs no
generator and needs nothing beyond Qt Core.
