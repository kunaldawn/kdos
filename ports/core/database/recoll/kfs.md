## About

Recoll is a desktop full-text search tool. `recollindex` reads documents (PDF, ODT, EPUB, mail
folders, source files and more) through its filters and writes a [Xapian](#port-xapian-core)
index. The `recoll` window and the `recollq` command line search it. `rclgrep` runs the same
filters over files and greps their text without an index.

## Flags

- `-Dqtgui=true`, `-Dwebkit=false`, `-Dwebengine=false`, `-Dwebpreview=false` — Build the Qt 6
  search window and show its result list and previews as Qt rich text, with no web engine.
- `-Dx11mon=false` — Build no X11 session monitor. The indexer's real-time mode uses it to stop
  when the X session ends, and there is no X session.
- `-Dsystemd=false` — Install no systemd unit files.
- `-Dlibmagic=true` — Identify a file with no known extension by its contents, through
  [file](#port-file)'s `libmagic`.
- `-Drclgrep=true` — Build `rclgrep`.
