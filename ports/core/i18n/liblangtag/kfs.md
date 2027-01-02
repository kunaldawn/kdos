## About
liblangtag parses and checks language tags such as `zh-Hant-TW`. [libetonyek](#port-libetonyek) uses it
for iWork documents.

## Flags
- `--enable-introspection=yes` — makes a missing scanner an error; `auto` drops the GObject library in
  silence.
- `--disable-test` — the tests need `check`.

## Notes
The source is LibreOffice's mirror of the release. The archive that upstream's GitLab makes from the tag
has no `configure`.
