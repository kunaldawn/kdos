## About

libkeduvocdocument is a library that reads and writes KDE's vocabulary documents. Its own format
is KVTML, and it imports other word-list formats, such as CSV, Pauker, Vokabeln and XDXF.
[parley](#port-parley) and [kwordquiz](#port-kwordquiz) keep their lessons in it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
