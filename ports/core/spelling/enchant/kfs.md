## About

Enchant gives applications one interface to several spelling checkers. GTK and Qt programs, WebKitGTK and
fcitx5 use it, here with Hunspell and Aspell.

## Flags

- `--with-aspell`, `--with-hunspell` — named, so that a missing library is an error.
- `--without-nuspell`, `--without-hspell`, `--without-voikko` — none is a port.
- `nodist_doc_DATA=` — builds no HTML manual, which needs groff; give it to both `make` runs.

## Notes

The English dictionaries are in `depends`. Without them a new system has nothing to check with.
