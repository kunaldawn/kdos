## About
[YACReader]{.idx} reads comics: CBZ, CBR, CB7 and CBT files, PDFs and folders of pictures.
YACReaderLibrary keeps a collection, and can serve it to a browser or a tablet.
`YACReaderLibraryServer` is that server without a window.

## Flags
- `-D DECOMPRESSION_BACKEND=libarchive` — The 7zip back end downloads its source while configuring.
- `-D PDF_BACKEND=pdfium` — Draws PDF pages with [pdfium](#port-pdfium), not [poppler](#port-poppler).

## Notes
- **Keep `server-off.patch`.** The web server has no password and listens on every network interface.
  It must stay off until someone switches it on in the library's settings.
- **Rebuild it with Qt.** It uses Qt's private headers, which change between releases.
- **`7zip` is in `runtime`** because the library runs `7z` to pack and unpack exported covers.
