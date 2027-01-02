## About

Recoll is a desktop full-text search tool. `recollindex` reads documents into a
[Xapian](#port-xapian-core) index, and `recoll` and `recollq` search it.

## Flags

- `-Dwebkit=false`, `-Dwebengine=false`, `-Dwebpreview=false` — show results and previews without a web engine.
- `-Dx11mon=false` — it would stop the indexer when an X session ends, and there is none.
- `-Drclgrep=true` — builds `rclgrep`, which searches files without an index.

## Notes

- poppler is in `depends` because PDFs are read with `pdftotext`. Without it `recollindex` reports
  success and indexes no PDF.
- `$QMAKE` names `qmake6`, or the first `qmake` on `PATH` builds the window.
